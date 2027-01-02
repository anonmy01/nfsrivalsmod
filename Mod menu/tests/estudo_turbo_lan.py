"""Teste opcional com cópia local confiável de TurboRivals e12fb73. Somente simulação."""
import argparse
import contextlib
import hashlib
import io
from pathlib import Path
import sys
import unittest

PIN = {'tests/test_matchmaking.py': '50fcc5460dd3afe87b29949e9d8f5a36b61a77fd64839f359f1ab3cd6a1bc38b',
       'proto-lab/lobby.py': '5a14e0a65922723ac916bc9f8115f7fb41c57528e674b19a1b86cb119633c7bd',
       'proto-lab/tls_terminator.py': '5ea6cbff681f1df2dcf12cb3d90529eea0e363ab08cbb6085cbf9ef15fd633a1',
       'proto-lab/blaze.py': '0781ee1dc69a6059a5a001680e8ab89ea72b127a40d2fd552493fda348306664'}

def load_fixture(root):
    for name, expected in PIN.items():
        data = (root / name).read_bytes().replace(b"\r\n", b"\n")
        if hashlib.sha256(data).hexdigest() != expected:
            raise SystemExit(f"Revisar versão antes do teste: {name}")
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(root / "tests"))
    import test_matchmaking
    return test_matchmaking


class NativeRoomStudy(unittest.TestCase):
    def setUp(self):
        self.enterContext(contextlib.redirect_stdout(io.StringIO()))
        self.helpers = turbo.MatchmakingTests()
        self.rooms = turbo.lobby.Lobby(local_id=10001)
        self.request = dict(turbo.REQUEST, PMAX=6)
        self.host = self.helpers.session(self.rooms, "127.0.0.1")
        self.game = self.rooms.create_game(self.host, turbo.tls_terminator._mm_game_params(self.request), 4)
        self.rooms.set_state(self.game.gid, turbo.blaze.GAME_STATE["IN_GAME"])

    def search(self, n):
        guest = self.helpers.session(self.rooms, f"192.0.2.{n}")
        turbo.tls_terminator._resolve_matchmaking(self.rooms, turbo.ARGS, guest, n, self.request)
        return guest

    def depart(self):
        self.rooms.remove_player(self.game, self.host.uid, turbo.blaze.PLAYER_REMOVED_REASON["PLAYER_CONN_LOST"])

    def test_limit(self):
        guests = [self.search(n) for n in range(2, 7)]
        self.assertEqual(set(self.game.players), {self.host.uid, *(g.uid for g in guests)})
        self.assertEqual(len({p["slot"] for p in self.game.players.values()}), 6)
        extra = self.search(7)
        self.assertNotIn(extra.uid, self.game.players)
        self.assertEqual(len(self.rooms.games), 2)
        self.assertEqual(sum(extra.uid in g.players for g in self.rooms.games.values()), 1)

    def test_migration_and_duplicate_finish(self):
        peers = [self.search(n) for n in range(2, 7)]
        expected = min(peers, key=lambda p: self.game.players[p.uid]["slot"])
        self.depart()
        self.assertEqual(self.game.host_uid, expected.uid)
        self.assertEqual(self.game.state, turbo.blaze.GAME_STATE["MIGRATING"])
        self.assertTrue(self.rooms.finish_migration(self.game.gid))
        self.assertEqual(self.rooms.finish_migration(self.game.gid), [])
        self.assertEqual(set(self.game.players), {p.uid for p in peers})
        self.assertEqual(self.game.state, turbo.blaze.GAME_STATE["IN_GAME"])

    def test_migrated_game_not_selected_by_default(self):
        first, second = self.search(2), self.search(3)
        self.depart()
        self.rooms.finish_migration(self.game.gid)
        third = self.search(4)
        self.assertEqual(set(self.game.players), {first.uid, second.uid})
        self.assertNotIn(third.uid, self.game.players)
        self.assertEqual(len(self.rooms.games), 2)

    def test_nobody_joins_while_migrating(self):
        self.search(2)
        self.search(3)
        self.depart()
        self.assertNotIn(self.search(4).uid, self.game.players)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Diretório local do código, não do instalador")
    turbo = load_fixture(parser.parse_args().source.resolve(strict=True))
    unittest.main(argv=[sys.argv[0]], verbosity=2)
