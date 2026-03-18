
import unittest
import os
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.models.exceptions import ImpassableError
from treasure_runner.bindings import Direction

# Find assets relative to this file: tests/ -> python/ -> A2/ -> assets/
_ASSETS = os.path.join(os.path.dirname(__file__), "..", "..", "assets")
for _name in ["starter.ini"]:
    _cfg = os.path.abspath(os.path.join(_ASSETS, _name))
    if os.path.exists(_cfg):
        CONFIG = _cfg
        break

class TestGameEngineBasic(unittest.TestCase):
    def setUp(self):
        self.engine = GameEngine(CONFIG)
    def tearDown(self):
        self.engine.destroy()
    def test_create(self):
        self.assertIsNotNone(self.engine)
    def test_has_player(self):
        self.assertIsNotNone(self.engine.player)
    def test_get_room_count(self):
        self.assertGreater(self.engine.get_room_count(), 0)
    def test_get_room_dimensions(self):
        w, h = self.engine.get_room_dimensions()
        self.assertGreater(w, 0)
        self.assertGreater(h, 0)
    def test_get_room_ids(self):
        ids = self.engine.get_room_ids()
        self.assertIsInstance(ids, list)
        self.assertGreater(len(ids), 0)
    def test_render_returns_string(self):
        result = self.engine.render_current_room()
        self.assertIsInstance(result, str)
        self.assertGreater(len(result), 0)
    def test_render_has_newlines(self):
        self.assertIn("\n", self.engine.render_current_room())
    def test_reset(self):
        pos_before = self.engine.player.get_position()
        try:
            self.engine.move_player(Direction.SOUTH)
        except ImpassableError:
            pass
        self.engine.reset()
        self.assertEqual(pos_before, self.engine.player.get_position())
    def test_destroy_safe(self):
        e = GameEngine(CONFIG)
        e.destroy()
        e.destroy()

class TestPlayer(unittest.TestCase):
    def setUp(self):
        self.engine = GameEngine(CONFIG)
        self.player = self.engine.player
    def tearDown(self):
        self.engine.destroy()
    def test_get_room(self):
        self.assertIsInstance(self.player.get_room(), int)
    def test_get_position(self):
        x, y = self.player.get_position()
        self.assertIsInstance(x, int)
        self.assertIsInstance(y, int)
    def test_position_in_bounds(self):
        x, y = self.player.get_position()
        w, h = self.engine.get_room_dimensions()
        self.assertGreaterEqual(x, 0)
        self.assertGreaterEqual(y, 0)
        self.assertLess(x, w)
        self.assertLess(y, h)
    def test_collected_count_starts_zero(self):
        self.assertEqual(self.player.get_collected_count(), 0)
    def test_collected_treasures_empty(self):
        result = self.player.get_collected_treasures()
        self.assertIsInstance(result, list)
        self.assertEqual(len(result), 0)
    def test_has_not_collected_nonexistent(self):
        self.assertFalse(self.player.has_collected_treasure(99999))
    def test_move_all_directions(self):
        for d in [Direction.NORTH, Direction.SOUTH, Direction.EAST, Direction.WEST]:
            try:
                self.engine.move_player(d)
            except ImpassableError:
                pass
            self.engine.reset()

if __name__ == "__main__":
    unittest.main()


