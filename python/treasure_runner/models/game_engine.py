from __future__ import annotations
import ctypes
import treasure_runner.bindings.bindings as _bindings
from treasure_runner.models.player import Player
from treasure_runner.models.exceptions import status_to_exception


class GameEngine:


    def __init__(self, config_path: str):
        eng_ptr = ctypes.c_void_p(None)
        status = _bindings.lib.game_engine_create(
            config_path.encode(),
            ctypes.byref(eng_ptr)
        )
        if status != _bindings.Status.OK:
            raise status_to_exception(_bindings.Status(status))
        self._eng = eng_ptr.value  # store raw integer value

        player_ptr = _bindings.lib.game_engine_get_player(self._eng)
        if not player_ptr:
            raise RuntimeError("game_engine_get_player failed")
        self._player = Player(player_ptr)

    def destroy(self) -> None:
        if self._eng:
            _bindings.lib.game_engine_destroy(self._eng)
            self._eng = None

    @property
    def player(self) -> Player:
        return self._player

    # def destroy(self) -> None:
    #     if self._eng:
    #         _bindings.lib.game_engine_destroy(self._eng)
    #         self._eng = None

    def move_player(self, direction) -> None:
        status = _bindings.lib.game_engine_move_player(self._eng, int(direction))
        if status != _bindings.Status.OK:
            raise status_to_exception(_bindings.Status(status))

    def render_current_room(self) -> str:
        out = ctypes.c_char_p()
        status = _bindings.lib.game_engine_render_current_room(
            self._eng, ctypes.byref(out)
        )
        if status != _bindings.Status.OK:
            raise status_to_exception(_bindings.Status(status))
        result = out.value.decode("utf-8")
        _bindings.lib.game_engine_free_string(out)
        return result

    def get_room_count(self) -> int:
        count = ctypes.c_int()
        status = _bindings.lib.game_engine_get_room_count(
            self._eng, ctypes.byref(count)
        )
        if status != _bindings.Status.OK:
            raise status_to_exception(_bindings.Status(status))
        return count.value

    def get_room_dimensions(self) -> tuple[int, int]:
        width = ctypes.c_int()
        height = ctypes.c_int()
        _bindings.lib.game_engine_get_room_dimensions(
            self._eng, ctypes.byref(width), ctypes.byref(height)
        )
        return (width.value, height.value)

    def get_room_ids(self) -> list[int]:
        ids_ptr = ctypes.POINTER(ctypes.c_int)()
        count = ctypes.c_int()
        _bindings.lib.game_engine_get_room_ids(
            self._eng, ctypes.byref(ids_ptr), ctypes.byref(count)
        )
        result = [ids_ptr[i] for i in range(count.value)]
        _bindings.lib.game_engine_free_string(ids_ptr)
        return result

    def get_total_treasure_count(self) -> int:
        count = ctypes.c_int()
        status = _bindings.lib.game_engine_get_total_treasure_count(
            self._eng, ctypes.byref(count)
        )
        if status != _bindings.Status.OK:
            raise status_to_exception(_bindings.Status(status))
        return count.value


    def get_adjacency_matrix(self):
        """Returns (matrix, room_ids, size) where matrix is size×size flat list."""
        matrix_ptr = ctypes.POINTER(ctypes.c_int)()
        ids_ptr = ctypes.POINTER(ctypes.c_int)()
        size = ctypes.c_int()
        status = _bindings.lib.game_engine_get_adjacency_matrix(
            self._eng,
            ctypes.byref(matrix_ptr),
            ctypes.byref(ids_ptr),
            ctypes.byref(size)
        )
        if status != _bindings.Status.OK:
            raise status_to_exception(_bindings.Status(status))
            
        size = size.value
        matrix = [matrix_ptr[i] for i in range(size * size)]
        room_ids = [ids_ptr[i] for i in range(size)]
        _bindings.lib.game_engine_free_string(matrix_ptr)
        _bindings.lib.game_engine_free_string(ids_ptr)
        return matrix, room_ids, size

    def get_room_treasure_status(self, room_id: int) -> bool:
        has = ctypes.c_int()
        status = _bindings.lib.game_engine_get_room_treasure_status(
            self._eng, room_id, ctypes.byref(has)
        )
        if status != _bindings.Status.OK:
            return False
        return bool(has.value)

    def get_portal_directions(self):
        data_ptr = ctypes.POINTER(ctypes.c_int)()
        count = ctypes.c_int()
        status = _bindings.lib.game_engine_get_portal_directions(
            self._eng, ctypes.byref(data_ptr), ctypes.byref(count)
        )
        if status != _bindings.Status.OK:
            raise status_to_exception(_bindings.Status(status))
        count_val = count.value
        result = [(data_ptr[i*3], data_ptr[i*3+1], data_ptr[i*3+2]) for i in range(count_val)]
        _bindings.lib.game_engine_free_string(data_ptr)
        return result, count_val

    def reset(self) -> None:
        _bindings.lib.game_engine_reset(self._eng)
