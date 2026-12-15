"""Offline-only candidate transcription of the NFS Rivals 5A0530 builder.

Reads saved capture JSON or a 0x490-byte Q block. It never opens a process,
calls game code, or changes any game/ESP files. Results are candidates only.
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
import json
import math
from pathlib import Path
import struct
import sys
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_CAPTURE = ROOT / "docs" / "logs" / "research_20261211_221318.json"
Q_SIZE = 0x490
Q_CAPTURE_OFFSET = 0xE50
VIEW_MATRIX_OFFSET = 0x210
MODE_OFFSET = 0x60
FOV_OFFSET = 0x64
NEAR_OFFSET = 0x6C
FAR_OFFSET = 0x70
ASPECT_OFFSET = 0x74
SCALE_X_OFFSET = 0x78
SCALE_Y_OFFSET = 0x7C
EXTRA_X_OFFSET = 0x80
EXTRA_Y_OFFSET = 0x84
PAIR_OFFSET_OFFSET = 0x40
PAIR_EXTENT_OFFSET = 0x48
OBLIQUE_FLAG_OFFSET = 0x88
DEPTH_FLAG_OFFSET = 0x89
DIRTY_OFFSET = 0x90


class ProjectionError(ValueError):
    """The saved Q bytes cannot be evaluated safely by this candidate tool."""


class UnsupportedBranch(ProjectionError):
    """The selected native branch has not been ported."""


def _f32(value: float, label: str = "intermediate") -> float:
    if not math.isfinite(value):
        raise ProjectionError(f"{label} is not finite")
    try:
        result = struct.unpack("<f", struct.pack("<f", value))[0]
    except (OverflowError, struct.error) as exc:
        raise ProjectionError(f"{label} is outside float32 range") from exc
    if not math.isfinite(result):
        raise ProjectionError(f"{label} overflowed float32")
    return result


def _add(a: float, b: float, label: str) -> float:
    return _f32(_f32(a, label) + _f32(b, label), label)


def _sub(a: float, b: float, label: str) -> float:
    return _f32(_f32(a, label) - _f32(b, label), label)


def _mul(a: float, b: float, label: str) -> float:
    return _f32(_f32(a, label) * _f32(b, label), label)


def _div(a: float, b: float, label: str) -> float:
    a = _f32(a, label)
    b = _f32(b, label)
    if b == 0.0:
        raise ProjectionError(f"{label} divides by zero")
    return _f32(a / b, label)


def _xor_signbit(value: float) -> float:
    """Emulate XOR with the native -0.0 sign mask."""
    bits = struct.unpack("<I", struct.pack("<f", _f32(value)))[0]
    return struct.unpack("<f", struct.pack("<I", bits ^ 0x80000000))[0]


def _read_float(q: bytes, offset: int, name: str) -> float:
    value = struct.unpack_from("<f", q, offset)[0]
    if not math.isfinite(value):
        raise ProjectionError(f"Q+0x{offset:X} ({name}) is not finite")
    return value


def _matrix_finite(matrix: tuple[float, ...], name: str) -> None:
    if len(matrix) != 16 or any(not math.isfinite(x) for x in matrix):
        raise ProjectionError(f"{name} contains invalid float32 values")


def multiply_4x4(left: tuple[float, ...], right: tuple[float, ...]) -> tuple[float, ...]:
    """Multiply row-major matrices using the documented V*P convention."""
    _matrix_finite(left, "left matrix")
    _matrix_finite(right, "right matrix")
    result: list[float] = []
    for row in range(4):
        for col in range(4):
            value = 0.0
            for k in range(4):
                value = _add(value, _mul(left[4 * row + k], right[4 * k + col], "V*P"), "V*P")
            result.append(value)
    return tuple(result)


@dataclass(frozen=True)
class Candidate:
    branch: str
    mode: int
    dirty: int
    oblique_flag: int
    depth_flag: int
    projection: tuple[float, ...]
    view_projection: tuple[float, ...] | None
    warnings: tuple[str, ...]


def _perspective(q: bytes, oblique_flag: int, depth_flag: int) -> tuple[float, ...]:
    if oblique_flag != 0:
        raise UnsupportedBranch(
            "perspective Q+0x88 oblique-plane branch calls helper 0x13A820; it is not ported"
        )

    angle = _read_float(q, FOV_OFFSET, "angle")
    aspect = _read_float(q, ASPECT_OFFSET, "reference aspect")
    near = _read_float(q, NEAR_OFFSET, "near")
    far = _read_float(q, FAR_OFFSET, "far")
    ax = _read_float(q, PAIR_OFFSET_OFFSET, "pair offset X")
    ay = _read_float(q, PAIR_OFFSET_OFFSET + 4, "pair offset Y")
    bx = _read_float(q, PAIR_EXTENT_OFFSET, "pair extent X")
    by = _read_float(q, PAIR_EXTENT_OFFSET + 4, "pair extent Y")
    extra_x = _read_float(q, EXTRA_X_OFFSET, "extra X")
    extra_y = _read_float(q, EXTRA_Y_OFFSET, "extra Y")

    if near <= 0.0 or aspect <= 0.0:
        raise ProjectionError("perspective near and reference aspect must be positive")

    # 5A0530 calls cosf first and sinf second through the saved MSVCR110
    # thunks. Python libm is intentionally only float32-rounded, not claimed
    # bit-identical to those target functions.
    half_angle = _mul(angle, 0.5, "half angle")
    cosine = _f32(math.cos(half_angle), "cosf candidate")
    sine = _f32(math.sin(half_angle), "sinf candidate")
    twice_near = _mul(near, 2.0, "2*near")
    cot_over_2near = _div(_div(cosine, sine, "cos/sin"), twice_near, "cot/(2*near)")
    half_height = _div(0.5, cot_over_2near, "half-height")

    # Scalar instruction order from 5A0576..5A06A7 and 5A06FF..5A0730.
    half_width = _mul(half_height, aspect, "half-width")
    twice_height = _mul(half_height, 2.0, "2*half-height")

    x_base = _xor_signbit(half_width)
    x_step = _mul(x_base, -2.0, "horizontal step")
    x_right = _add(_mul(x_step, bx, "right extent"), x_base, "right extent")
    x_left = _add(x_base, _mul(x_step, ax, "left offset"), "left edge")
    x_right = _add(x_right, _mul(x_step, ax, "right offset"), "right edge")
    x_denominator = _sub(x_right, x_left, "horizontal denominator")
    inv_x = _div(1.0, x_denominator, "inverse horizontal denominator")

    y_base = half_height
    y_step = _mul(y_base, -2.0, "vertical step")
    y_top = _add(y_base, _mul(twice_height, ay, "top offset"), "top edge")
    y_bottom = _add(
        _add(y_base, _mul(y_step, by, "bottom extent"), "bottom base/extent"),
        _mul(twice_height, ay, "bottom offset"),
        "bottom edge",
    )
    y_denominator = _sub(y_top, y_bottom, "vertical denominator")
    inv_y = _div(1.0, y_denominator, "inverse vertical denominator")

    scale_x = _mul(twice_near, inv_x, "P00")
    scale_y = inv_y
    offset_x = _add(_mul(_add(x_right, x_left, "horizontal center"), inv_x, "P20"), extra_x, "P20")
    offset_y = _mul(_add(y_bottom, y_top, "vertical center"), inv_y, "P21")
    if depth_flag == 0:
        depth_ratio = _div(far, _sub(far, near, "depth denominator"), "depth ratio")
        depth_translation = _xor_signbit(_mul(depth_ratio, near, "depth translation"))
        depth_sign = 1.0
    else:
        depth_ratio = _div(far, _sub(near, far, "depth denominator"), "depth ratio")
        depth_translation = _mul(depth_ratio, near, "depth translation")
        depth_sign = -1.0
    extra_product = _mul(extra_x, extra_y, "P30")

    # Lanes follow the static builder transcription. Their final renderer
    # semantics and selection as the displayed camera remain unvalidated.
    matrix = (
        scale_x, 0.0, 0.0, 0.0,
        0.0, scale_y, 0.0, 0.0,
        offset_x, depth_ratio, offset_y, depth_sign,
        extra_product, 0.0, depth_translation, 0.0,
    )
    _matrix_finite(matrix, "perspective candidate P")
    return matrix


def _orthographic(q: bytes, depth_flag: int) -> tuple[float, ...]:
    near = _read_float(q, NEAR_OFFSET, "near")
    far = _read_float(q, FAR_OFFSET, "far")
    scale_x_arg = _read_float(q, SCALE_X_OFFSET, "orthographic scale X")
    scale_y_arg = _read_float(q, SCALE_Y_OFFSET, "orthographic scale Y")
    ax = _read_float(q, PAIR_OFFSET_OFFSET, "pair offset X")
    ay = _read_float(q, PAIR_OFFSET_OFFSET + 4, "pair offset Y")
    bx = _read_float(q, PAIR_EXTENT_OFFSET, "pair extent X")
    by = _read_float(q, PAIR_EXTENT_OFFSET + 4, "pair extent Y")

    scale_x = _div(_mul(bx, 2.0, "orthographic X numerator"), scale_x_arg, "orthographic P00")
    scale_y = _div(_mul(by, 2.0, "orthographic Y numerator"), scale_y_arg, "orthographic P11")
    offset_x = _xor_signbit(_mul(_mul(ax, bx, "orthographic X offset"), 2.0, "orthographic X offset"))
    offset_y = _xor_signbit(_mul(_mul(ay, by, "orthographic Y offset"), 2.0, "orthographic Y offset"))

    if depth_flag != 0:
        depth_denominator = _sub(near, far, "orthographic depth denominator")
        depth_reciprocal = _div(1.0, depth_denominator, "orthographic depth reciprocal")
        depth = _mul(depth_reciprocal, near, "orthographic depth")
    else:
        depth_denominator = _sub(far, near, "orthographic depth denominator")
        depth_reciprocal = _div(1.0, depth_denominator, "orthographic depth reciprocal")
        depth = _xor_signbit(_mul(depth_reciprocal, near, "orthographic depth"))

    # Native UNPCKLPS lane order: reciprocal depth belongs in P[2,2],
    # while the translated depth term is in P[3,2].
    matrix = (
        scale_x, 0.0, 0.0, 0.0,
        0.0, scale_y, 0.0, 0.0,
        0.0, 0.0, depth_reciprocal, 0.0,
        offset_x, offset_y, depth, 1.0,
    )
    _matrix_finite(matrix, "orthographic candidate P")
    return matrix


def calculate_candidate(q: bytes, include_vp: bool = True) -> Candidate:
    """Calculate candidate P and optionally V*P from an exact saved Q block."""
    if not isinstance(q, (bytes, bytearray, memoryview)) or len(q) < Q_SIZE:
        raise ProjectionError(f"Q must contain at least 0x{Q_SIZE:X} bytes")
    q = bytes(q[:Q_SIZE])
    mode = struct.unpack_from("<I", q, MODE_OFFSET)[0]
    dirty = struct.unpack_from("<I", q, DIRTY_OFFSET)[0]
    oblique_flag = q[OBLIQUE_FLAG_OFFSET]
    depth_flag = q[DEPTH_FLAG_OFFSET]

    if mode == 0:
        branch = "perspective"
        projection = _perspective(q, oblique_flag, depth_flag)
    else:
        branch = "nonzero-mode / orthographic path"
        projection = _orthographic(q, depth_flag)

    view_projection = None
    if include_vp:
        view = struct.unpack_from("<16f", q, VIEW_MATRIX_OFFSET)
        _matrix_finite(view, "captured Q+0x210 view")
        view_projection = multiply_4x4(view, projection)

    warnings = [
        "Candidate transcription only: no non-dirty captured P is available for comparison.",
        "Python libm float32-rounded sin/cos and arithmetic are not guaranteed bit-identical to MSVCR110/SSE.",
        "P lane semantics and selection as the final displayed camera remain unvalidated.",
    ]
    if dirty & 1:
        warnings.append("Q dirty bit 0 is set; captured Q+0x210 may be stale, so V*P is only a candidate.")
    return Candidate(branch, mode, dirty, oblique_flag, depth_flag, projection, view_projection, tuple(warnings))


def _as_int(value: Any, name: str) -> int:
    try:
        return int(value, 0) if isinstance(value, str) else int(value)
    except (TypeError, ValueError) as exc:
        raise ProjectionError(f"invalid {name} in capture metadata") from exc


def extract_q_from_capture(data: dict[str, Any], sample_index: int = 0, view_index: int = 0) -> tuple[bytes, dict[str, Any]]:
    """Extract Q from the observed research-capture JSON schema."""
    if not isinstance(data, dict) or not isinstance(data.get("samples"), list):
        raise ProjectionError("capture JSON must have a samples array")
    samples = data["samples"]
    if not 0 <= sample_index < len(samples):
        raise ProjectionError(f"sample index {sample_index} is out of range")
    sample = samples[sample_index]
    views = sample.get("views") if isinstance(sample, dict) else None
    if not isinstance(views, list) or not 0 <= view_index < len(views):
        raise ProjectionError(f"view index {view_index} is out of range")
    view = views[view_index]
    if not isinstance(view, dict) or not isinstance(view.get("raw"), str):
        raise ProjectionError("capture view must contain a hex string in raw")
    try:
        raw = bytes.fromhex(view["raw"])
    except ValueError as exc:
        raise ProjectionError("capture view raw is not valid hexadecimal") from exc

    config = data.get("config", {})
    if not isinstance(config, dict):
        raise ProjectionError("capture config must be an object")
    q_offset = _as_int(config.get("view_transform_candidate_offset", Q_CAPTURE_OFFSET), "Q capture offset")
    declared_size = config.get("view_capture_bytes")
    if declared_size is not None and _as_int(declared_size, "view capture size") != len(raw):
        raise ProjectionError("view raw length does not match config.view_capture_bytes")
    if q_offset < 0 or len(raw) < q_offset + Q_SIZE:
        raise ProjectionError("captured view raw does not contain a full 0x490-byte Q at the configured offset")
    return raw[q_offset:q_offset + Q_SIZE], {
        "utc": sample.get("utc"),
        "view_index": view_index,
        "view_address_historical": view.get("address"),
        "q_capture_offset": hex(q_offset),
        "captured_view_bytes": len(raw),
    }


def _rows(matrix: tuple[float, ...] | None) -> list[list[float]] | None:
    if matrix is None:
        return None
    return [list(matrix[i:i + 4]) for i in range(0, 16, 4)]


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", type=Path, default=DEFAULT_CAPTURE, help="saved research capture JSON")
    parser.add_argument("--sample", type=int, default=0)
    parser.add_argument("--view", type=int, default=0)
    parser.add_argument("--no-vp", action="store_true", help="do not multiply captured Q+0x210 by candidate P")
    args = parser.parse_args(argv)

    try:
        data = json.loads(args.json.read_text(encoding="utf-8"))
        q, provenance = extract_q_from_capture(data, args.sample, args.view)
        candidate = calculate_candidate(q, include_vp=not args.no_vp)
    except (OSError, json.JSONDecodeError, ProjectionError) as exc:
        parser.error(str(exc))

    result = {
        "status": "candidate_only",
        "source_json": str(args.json),
        "provenance": provenance,
        "branch": candidate.branch,
        "mode": candidate.mode,
        "dirty": hex(candidate.dirty),
        "oblique_flag": candidate.oblique_flag,
        "depth_flag": candidate.depth_flag,
        "projection_P_rows": _rows(candidate.projection),
        "view_projection_V_times_P_rows": _rows(candidate.view_projection),
        "warnings": list(candidate.warnings),
    }
    print(json.dumps(result, indent=2, allow_nan=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
