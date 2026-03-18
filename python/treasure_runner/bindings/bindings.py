
import ctypes
import os
from enum import IntEnum
from pathlib import Path


# ============================================================
# Library Loading
# ============================================================

# def _find_library():
#     here = Path(__file__).resolve()
#     repo_root = here.parent.parent.parent.parent

#     # Path to libbackend.so (built by make)
#     backend_candidates = [
#         repo_root / "c" / "lib" / "libbackend.so",
#     ]

#     # Path to libpuzzlegen.so (dependency)
#     puzzlegen_candidates = [
#         repo_root / "dist" / "libpuzzlegen.so",
#     ]

#     # Load puzzlegen first (dependency)
#     for path in puzzlegen_candidates:
#         if path.exists():
#             ctypes.CDLL(str(path))
#             break

#     # Find and return libbackend.so
#     for path in backend_candidates:
#         if path.exists():
#             return str(path)

#     raise RuntimeError("libbackend.so not found.")

def _find_library():
    here = Path(__file__).resolve()
    repo_root = here.parent.parent.parent.parent  # A2/

    env_path = os.getenv("TREASURE_RUNNER_DIST")
    candidates = []

    if env_path:
        candidates.append(Path(env_path))

    candidates.append(repo_root / "dist")

    # Find libbackend.so, loading libpuzzlegen.so first from same dir
    for search_dir in candidates:
        backend = search_dir / "libbackend.so"
        if not backend.exists():
            continue

        # Load puzzlegen first (dependency), try both naming conventions
        for puzzlegen_name in ["libpuzzlegen.so", "libpuzzlegen-linux-amd64.so"]:
            puzzlegen = search_dir / puzzlegen_name
            if puzzlegen.exists():
                ctypes.CDLL(str(puzzlegen), mode=ctypes.RTLD_GLOBAL)
                break

        return str(backend)

    raise RuntimeError("libbackend.so not found.")


_LIB_PATH = _find_library()
lib = ctypes.CDLL(_LIB_PATH)


# ============================================================
# Enums (must match C exactly)
# ============================================================

class Direction(IntEnum):
    NORTH = 0
    SOUTH = 1
    EAST = 2
    WEST = 3


class Status(IntEnum):
    OK = 0
    INVALID_ARGUMENT = 1
    NULL_POINTER = 2
    NO_MEMORY = 3
    BOUNDS_EXCEEDED = 4
    INTERNAL_ERROR = 5
    ROOM_IMPASSABLE = 6
    ROOM_NO_PORTAL = 7
    ROOM_NOT_FOUND = 8
    GE_NO_SUCH_ROOM = 9
    WL_ERR_CONFIG = 10
    WL_ERR_DATAGEN = 11


GameEngineStatus = Status


# ============================================================
# Structs
# ============================================================

class Treasure(ctypes.Structure):
    _fields_ = [
        ("id", ctypes.c_int),
        ("name", ctypes.c_char_p),
        ("starting_room_id", ctypes.c_int),
        ("initial_x", ctypes.c_int),
        ("initial_y", ctypes.c_int),
        ("x", ctypes.c_int),
        ("y", ctypes.c_int),
        ("collected", ctypes.c_bool),
    ]


# ============================================================
# Opaque Pointer Types
# ============================================================

GameEngine = ctypes.c_void_p
Player = ctypes.c_void_p
Room = ctypes.c_void_p


# ============================================================
# Game Engine Lifecycle
# ============================================================

lib.game_engine_create.argtypes = [
    ctypes.c_char_p,
    ctypes.POINTER(ctypes.c_void_p)
]
lib.game_engine_create.restype = ctypes.c_int

lib.game_engine_destroy.argtypes = [GameEngine]
lib.game_engine_destroy.restype = None


# ============================================================
# Game Engine Operations
# ============================================================

lib.game_engine_get_player.argtypes = [GameEngine]
lib.game_engine_get_player.restype = Player

lib.game_engine_move_player.argtypes = [
    GameEngine,
    ctypes.c_int
]
lib.game_engine_move_player.restype = ctypes.c_int

lib.game_engine_render_current_room.argtypes = [
    GameEngine,
    ctypes.POINTER(ctypes.c_char_p)
]
lib.game_engine_render_current_room.restype = ctypes.c_int

lib.game_engine_get_room_count.argtypes = [
    GameEngine,
    ctypes.POINTER(ctypes.c_int)
]
lib.game_engine_get_room_count.restype = ctypes.c_int

lib.game_engine_get_room_dimensions.argtypes = [
    GameEngine,
    ctypes.POINTER(ctypes.c_int),
    ctypes.POINTER(ctypes.c_int)
]
lib.game_engine_get_room_dimensions.restype = ctypes.c_int

lib.game_engine_get_room_ids.argtypes = [
    GameEngine,
    ctypes.POINTER(ctypes.POINTER(ctypes.c_int)),
    ctypes.POINTER(ctypes.c_int)
]
lib.game_engine_get_room_ids.restype = ctypes.c_int

# lib.game_engine_get_room_by_id.argtypes = [
#     GameEngine,
#     ctypes.c_int,
#     ctypes.POINTER(Room)
# ]
# lib.game_engine_get_room_by_id.restype = ctypes.c_int

lib.game_engine_reset.argtypes = [GameEngine]
lib.game_engine_reset.restype = ctypes.c_int


# ============================================================
# Player Operations
# ============================================================

lib.player_get_room.argtypes = [Player]
lib.player_get_room.restype = ctypes.c_int

lib.player_get_position.argtypes = [
    Player,
    ctypes.POINTER(ctypes.c_int),
    ctypes.POINTER(ctypes.c_int)
]
lib.player_get_position.restype = ctypes.c_int

lib.player_get_collected_count.argtypes = [Player]
lib.player_get_collected_count.restype = ctypes.c_int

lib.player_has_collected_treasure.argtypes = [
    Player,
    ctypes.c_int
]
lib.player_has_collected_treasure.restype = ctypes.c_bool

lib.player_get_collected_treasures.argtypes = [
    Player,
    ctypes.POINTER(ctypes.POINTER(Treasure)),
    ctypes.POINTER(ctypes.c_int)
]
lib.player_get_collected_treasures.restype = ctypes.c_int

# lib.player_reset_to_start.argtypes = [Player]

lib.player_reset_to_start.argtypes = [
    Player,
    ctypes.c_int,  # room_id
    ctypes.c_int,  # x
    ctypes.c_int   # y
]
lib.player_reset_to_start.restype = ctypes.c_int


lib.game_engine_free_string.argtypes = [ctypes.c_void_p]
lib.game_engine_free_string.restype = None

lib.destroy_treasure.argtypes = [ctypes.POINTER(Treasure)]
lib.destroy_treasure.restype = None
