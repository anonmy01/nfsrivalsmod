import json
import math
from pathlib import Path
import struct
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from camera_projection_rebuild import (  # noqa: E402
    ProjectionError,
    UnsupportedBranch,
    calculate_candidate,
    extract_q_from_capture,
    multiply_4x4,
)


def make_q(*, mode=0, angle=0.8, near=0.1, far=100.0, aspect=1.5,
           offset=(0.0, 0.0), extent=(1.0, 1.0), scales=(1.0, 1.0),
           extra=(0.0, 0.0), oblique=0, depth=0, dirty=0):
    q = bytearray(0x490)
    struct.pack_into("<I", q, 0x60, mode)
    for offset_bytes, value in (
        (0x64, angle), (0x6C, near), (0x70, far), (0x74, aspect),
        (0x78, scales[0]), (0x7C, scales[1]),
        (0x80, extra[0]), (0x84, extra[1]),
        (0x40, offset[0]), (0x44, offset[1]),
        (0x48, extent[0]), (0x4C, extent[1]),
    ):
        struct.pack_into("<f", q, offset_bytes, value)
    q[0x88] = oblique
    q[0x89] = depth
    struct.pack_into("<I", q, 0x90, dirty)
    for i in range(4):
        struct.pack_into("<f", q, 0x210 + 4 * (4 * i + i), 1.0)
    return bytes(q)


def assert_close(test, actual, expected, places=5):
    test.assertTrue(math.isclose(actual, expected, rel_tol=2e-5, abs_tol=2e-6),
                    f"{actual!r} != {expected!r}")


class CameraProjectionRebuildTests(unittest.TestCase):
    def test_perspective_default_branch_and_vp_product(self):
        q = make_q()
        result = calculate_candidate(q)
        p = result.projection
        tangent = math.tan(0.8 / 2.0)
        assert_close(self, p[0], 1.0 / (tangent * 1.5))
        assert_close(self, p[5], 1.0 / (2.0 * 0.1 * tangent))
        assert_close(self, p[9], 100.0 / (100.0 - 0.1))
        assert_close(self, p[10], 0.0)
        assert_close(self, p[11], 1.0)
        assert_close(self, p[14], -(100.0 * 0.1) / (100.0 - 0.1))
        self.assertEqual(result.branch, "perspective")
        self.assertEqual(result.view_projection, p)  # synthetic Q+0x210 is identity

    def test_perspective_offset_extent_and_extra_fields(self):
        q = make_q(offset=(0.1, -0.2), extent=(0.8, 0.6), extra=(0.125, 2.0))
        result = calculate_candidate(q, include_vp=False)
        p = result.projection
        half_h = 0.1 * math.tan(0.8 / 2.0)
        half_w = half_h * 1.5
        left = -half_w + 2.0 * half_w * 0.1
        right = left + 2.0 * half_w * 0.8
        top = half_h + 2.0 * half_h * -0.2
        bottom = half_h - 2.0 * half_h * 0.6 + 2.0 * half_h * -0.2
        assert_close(self, p[5], 1.0 / (top - bottom))
        assert_close(self, p[8], (right + left) / (right - left) + 0.125)
        assert_close(self, p[9], 100.0 / (100.0 - 0.1))
        assert_close(self, p[10], (bottom + top) / (top - bottom))
        assert_close(self, p[12], 0.25)
        self.assertIsNone(result.view_projection)

    def test_perspective_depth_flag_controls_clip_w_sign(self):
        positive = calculate_candidate(make_q(depth=0), include_vp=False).projection
        negative = calculate_candidate(make_q(depth=7), include_vp=False).projection
        self.assertEqual(positive[11], 1.0)
        self.assertEqual(negative[11], -1.0)
        assert_close(self, positive[9], 100.0 / (100.0 - 0.1))
        assert_close(self, negative[9], 100.0 / (0.1 - 100.0))
        assert_close(self, positive[14], -(100.0 / (100.0 - 0.1)) * 0.1)
        assert_close(self, negative[14], (100.0 / (0.1 - 100.0)) * 0.1)

    def test_nonzero_mode_orthographic_scale_offset_and_depth(self):
        q = make_q(mode=3, offset=(0.1, -0.2), extent=(0.5, 0.25),
                   scales=(2.0, 4.0), angle=float("nan"))
        result = calculate_candidate(q, include_vp=False)
        p = result.projection
        self.assertEqual(result.branch, "nonzero-mode / orthographic path")
        assert_close(self, p[0], 0.5)
        assert_close(self, p[5], 0.125)
        assert_close(self, p[9], 0.0)
        assert_close(self, p[10], 1.0 / (100.0 - 0.1))
        assert_close(self, p[12], -0.1)
        assert_close(self, p[13], 0.1)
        assert_close(self, p[14], 0.1 / (0.1 - 100.0))

    def test_orthographic_depth_flag_branches(self):
        normal = calculate_candidate(make_q(mode=1, depth=0), include_vp=False).projection
        alternate = calculate_candidate(make_q(mode=1, depth=1), include_vp=False).projection
        assert_close(self, normal[10], 1.0 / (100.0 - 0.1))
        assert_close(self, alternate[10], 1.0 / (0.1 - 100.0))
        assert_close(self, normal[14], alternate[14])

    def test_oblique_perspective_is_explicitly_unsupported(self):
        with self.assertRaises(UnsupportedBranch):
            calculate_candidate(make_q(oblique=1))

    def test_rejects_short_q_nonfinite_and_zero_denominators(self):
        with self.assertRaises(ProjectionError):
            calculate_candidate(b"short")
        with self.assertRaises(ProjectionError):
            calculate_candidate(make_q(angle=float("nan")))
        with self.assertRaises(ProjectionError):
            calculate_candidate(make_q(extent=(0.0, 1.0)))
        with self.assertRaises(ProjectionError):
            calculate_candidate(make_q(mode=1, scales=(0.0, 1.0)), include_vp=False)

    def test_capture_json_schema_extraction_and_bounds(self):
        q = make_q()
        raw = bytes(0xE50) + q + bytes(0x1300 - 0xE50 - len(q))
        document = {
            "config": {"view_capture_bytes": 0x1300, "view_transform_candidate_offset": "0xE50"},
            "samples": [{"utc": "synthetic", "views": [{"address": "0x1234", "raw": raw.hex()}]},
                        {"views": []}],
        }
        extracted, provenance = extract_q_from_capture(document)
        self.assertEqual(extracted, q)
        self.assertEqual(provenance["utc"], "synthetic")
        with self.assertRaises(ProjectionError):
            extract_q_from_capture(document, sample_index=2)
        with self.assertRaises(ProjectionError):
            extract_q_from_capture({"samples": [{"views": [{"raw": "00"}]}]})

    def test_matrix_multiply_row_major(self):
        a = tuple(float(i) for i in range(16))
        identity = tuple(1.0 if i % 5 == 0 else 0.0 for i in range(16))
        self.assertEqual(multiply_4x4(a, identity), a)


if __name__ == "__main__":
    unittest.main()
