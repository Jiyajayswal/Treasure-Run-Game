# python3 python/run_game.py --config assets/example_integration_run.ini --profile assets/test.json
import curses
from collections import deque
from dataclasses import dataclass
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.bindings.bindings import Direction


@dataclass
class MinimapLayout:
    """Holds all computed minimap geometry."""
    pos: dict
    node_screen: dict
    node_cells: set
    map_start_row: int
    map_start_col: int
    max_row: int


@dataclass
class EdgeGeometry:
    """Screen coordinates for one edge between two nodes."""
    screen_row1: int
    screen_col1: int
    screen_row2: int
    screen_col2: int
    grid_row1: int
    grid_col1: int
    grid_row2: int
    grid_col2: int


@dataclass
class BFSState:
    """Mutable state passed through BFS steps."""
    room_ids: list
    matrix: list
    num_rooms: int
    visited: set
    queue: deque
    row_usage: dict
    pos: dict


class GameUI:
    def __init__(self, config_path, profile_path):
        self.config_path = config_path
        self.profile_path = profile_path
        self.engine = GameEngine(config_path)
        self.message = "Welcome to Treasure Runner!"
        self.running = True
        self.steps = 0
        self.rooms_visited = set()
        self.rooms_visited.add(self.engine.player.get_room())
        self.victory = False

    def run(self):
        curses.wrapper(self.main)

    def main(self, stdscr):
        curses.curs_set(0)
        stdscr.keypad(True)
        curses.start_color()
        curses.use_default_colors()
        curses.init_pair(1, curses.COLOR_YELLOW,  -1)  # current room / player
        curses.init_pair(2, curses.COLOR_GREEN,   -1)  # visited rooms
        curses.init_pair(3, curses.COLOR_WHITE,   -1)  # unvisited rooms
        curses.init_pair(4, curses.COLOR_CYAN,    -1)  # treasure
        curses.init_pair(5, curses.COLOR_RED,     -1)  # walls
        curses.init_pair(6, curses.COLOR_MAGENTA, -1)  # portals / pushables

        while self.running:
            stdscr.clear()
            self.draw(stdscr)
            stdscr.refresh()
            key = stdscr.getch()
            self.handle_input(key)

    def draw(self, stdscr):
        height, width = stdscr.getmaxyx()  
        self.draw_message_bar(stdscr, width)
        self.draw_room_info(stdscr)
        self.draw_game_centered(stdscr)
        self.draw_game_elements(stdscr)
        self.draw_minimap(stdscr, width)
        self.draw_controls(stdscr, height)
        self.draw_status_bar(stdscr, height, width)

    def draw_message_bar(self, stdscr, width):
        stdscr.addstr(0, 0, self.message[:width - 1])

    def draw_room_info(self, stdscr):
        try:
            room_id = self.engine.player.get_room()
            room_info = f"Room #{room_id}"
        except Exception:
            room_info = "Room: Unknown"
        stdscr.addstr(1, 0, room_info)

    def _get_char_attr(self, char):
        """Return curses attribute for a board character."""
        if char == '#':
            return curses.color_pair(5)
        if char in ('*', '$'):
            return curses.color_pair(4) | curses.A_BOLD
        if char in ('X', 'P', 'O'):
            return curses.color_pair(6) | curses.A_BOLD
        if char == '@':
            return curses.color_pair(1) | curses.A_BOLD
        return None

    def draw_game(self, stdscr):
        try:
            board_str = self.engine.render_current_room()
            rows = board_str.splitlines()
            
            SCALE = 2  # Slightly bigger than 1x
            
            for y, row in enumerate(rows):
                for x, char in enumerate(row):
                    attr = self._get_char_attr(char)
                    
                    # 1.5x effect: Draw char + light repeat
                    ny_base = 1 + y * SCALE
                    nx_base = x * SCALE
                    
                    h, w = stdscr.getmaxyx()
                    if ny_base < h - 5 and nx_base < w // 2:
                        
                        # Main char (bold)
                        if attr:
                            stdscr.addch(ny_base, nx_base, char, attr)
                        else:
                            stdscr.addch(ny_base, nx_base, char)
                        
                        # Subtle repeat (28% bigger)
                        if SCALE > 1 and nx_base + 1 < w // 2:
                            faint_attr = attr & ~curses.A_BOLD if attr else 0
                            stdscr.addch(ny_base, nx_base + 1, char, faint_attr)
                            
        except Exception:
            stdscr.addstr(3, 0, "[Board not available yet]")

    def draw_game_centered(self, stdscr):
        try:
            board_str = self.engine.render_current_room()
            rows = board_str.splitlines()
            h, w = stdscr.getmaxyx()
            
            board_w = len(rows[0]) if rows else 0
            board_h = len(rows)
            
            # Center board, use full width (up to 60 cols)
            # start_col = max(1, (w - board_w) // 3)  # Left-center
            start_col = 3
            start_row = 3
            
            for y, row in enumerate(rows):
                for x, char in enumerate(row):
                    screen_y = start_row + y
                    screen_x = start_col + x
                    
                    if screen_y < h - 5 and screen_x < w - 10:  # Safe bounds
                        attr = self._get_char_attr(char)
                        if attr:
                            stdscr.addch(screen_y, screen_x, char, attr)
                        else:
                            stdscr.addch(screen_y, screen_x, char)
                            
        except Exception:
            stdscr.addstr(3, 0, "[Board not available yet]")

    # ------------------------------------------------------------------ #
    # Minimap layout helpers                                               #
    # ------------------------------------------------------------------ #

    def _place_disconnected_rooms(self, room_ids, pos):
        """Place any rooms not reached by BFS into the layout."""
        for rid in room_ids:
            if rid not in pos:
                max_row = max(row for _, row in pos.values()) + 1
                pos[rid] = (0, max_row)

    @staticmethod
    def _bfs_enqueue_children(state, idx, actual_col, row):
        """Enqueue unvisited children during BFS."""
        child_col = actual_col
        for j in range(state.num_rooms):
            neighbor = state.room_ids[j]
            if state.matrix[idx * state.num_rooms + j] == 1 and neighbor not in state.visited:
                state.visited.add(neighbor)
                state.queue.append((neighbor, child_col, row + 1))
                child_col += 1

    @staticmethod
    def _bfs_step(state):
        """Process one BFS node — update pos and enqueue children."""
        rid, col, row = state.queue.popleft()
        state.row_usage.setdefault(row, 0)
        actual_col = max(col, state.row_usage[row])
        state.row_usage[row] = actual_col + 1
        state.pos[rid] = (actual_col, row)
        idx = state.room_ids.index(rid)
        GameUI._bfs_enqueue_children(state, idx, actual_col, row)

    def _bfs_positions(self, room_ids, matrix, num_rooms):
        """BFS to assign (col, row) grid positions to each room."""
        state = BFSState(
            room_ids=room_ids,
            matrix=matrix,
            num_rooms=num_rooms,
            visited={room_ids[0]},
            queue=deque([(room_ids[0], 0, 0)]),
            row_usage={},
            pos={},
        )
        while state.queue:
            self._bfs_step(state)
        return state.pos

    def compute_layout(self, room_ids, matrix, num_rooms):
        """BFS layout using adjacency matrix."""
        pos = self._bfs_positions(room_ids, matrix, num_rooms)
        self._place_disconnected_rooms(room_ids, pos)
        return pos

    def _compute_map_origin(self, pos, width):
        """Return (map_start_col, map_start_row) based on grid extents."""
        cell_w = 8
        max_col = max(col for col, _ in pos.values())
        map_start_col = max(width - (max_col + 1) * cell_w - 6, 1)
        return map_start_col, 3

    def _build_node_screen(self, pos, map_start_row, map_start_col):
        """Map each room id to its (screen_row, screen_col)."""
        cell_h = 3
        return {
            rid: (map_start_row + 2 + grid_row * cell_h,
                  map_start_col + grid_col * 8)
            for rid, (grid_col, grid_row) in pos.items()
        }

    @staticmethod
    def _build_node_cells(node_screen):
        """Set of (row, col) cells occupied by node labels."""
        return {
            (screen_row, screen_col + delta)
            for _, (screen_row, screen_col) in node_screen.items()
            for delta in range(6)
        }

    def _build_layout(self, pos, width):
        """Build MinimapLayout dataclass from computed positions."""
        map_start_col, map_start_row = self._compute_map_origin(pos, width)
        node_screen = self._build_node_screen(pos, map_start_row, map_start_col)
        node_cells = self._build_node_cells(node_screen)
        max_row = max(row for _, row in pos.values())
        return MinimapLayout(
            pos=pos,
            node_screen=node_screen,
            node_cells=node_cells,
            map_start_row=map_start_row,
            map_start_col=map_start_col,
            max_row=max_row,
        )

    # ------------------------------------------------------------------ #
    # Minimap edge drawing                                                 #
    # ------------------------------------------------------------------ #

    @staticmethod
    def _hline(stdscr, node_cells, row, col_start, col_end):
        """Draw a horizontal line avoiding protected node cells."""
        for col in range(col_start, col_end):
            if (row, col) not in node_cells:
                try:
                    stdscr.addch(row, col, '-', curses.color_pair(3))
                except curses.error:
                    pass

    @staticmethod
    def _vline(stdscr, node_cells, col, row_start, row_end):
        """Draw a vertical line avoiding protected node cells."""
        for row in range(row_start, row_end):
            if (row, col) not in node_cells:
                try:
                    stdscr.addch(row, col, '|', curses.color_pair(3))
                except curses.error:
                    pass

    @staticmethod
    def _edge_geometry(layout, rid, neighbor):
        """Extract EdgeGeometry for two connected rooms."""
        return EdgeGeometry(
            *layout.node_screen[rid],
            *layout.node_screen[neighbor],
            *reversed(layout.pos[rid]),
            *reversed(layout.pos[neighbor]),
        )

    def _draw_edge_lines(self, stdscr, node_cells, geom):
        """Draw the actual lines for one edge given its geometry."""
        exit_col = geom.screen_col1 + 5
        if geom.grid_row1 == geom.grid_row2:
            self._hline(stdscr, node_cells, geom.screen_row1,
                        min(exit_col, geom.screen_col2),
                        max(exit_col, geom.screen_col2))
        elif geom.grid_col1 == geom.grid_col2:
            self._vline(stdscr, node_cells, geom.screen_col1 + 1,
                        min(geom.screen_row1, geom.screen_row2) + 1,
                        max(geom.screen_row1, geom.screen_row2))
        else:
            elbow_col = geom.screen_col2 + 1
            self._hline(stdscr, node_cells, geom.screen_row1,
                        min(exit_col, elbow_col),
                        max(exit_col, elbow_col) + 1)
            self._vline(stdscr, node_cells, elbow_col,
                        min(geom.screen_row1, geom.screen_row2) + 1,
                        max(geom.screen_row1, geom.screen_row2))

    def _draw_edge(self, stdscr, layout, rid, neighbor):
        """Draw a single edge between two nodes."""
        geom = self._edge_geometry(layout, rid, neighbor)
        self._draw_edge_lines(stdscr, layout.node_cells, geom)

    def _process_edge(self, stdscr, room_ids, matrix, num_rooms, layout, i, drawn):
        """Check and draw edges from room at index i. Returns updated drawn set."""
        rid = room_ids[i]
        for j in range(num_rooms):
            if matrix[i * num_rooms + j] != 1:
                continue
            neighbor = room_ids[j]
            pair = (min(rid, neighbor), max(rid, neighbor))
            if pair not in drawn:
                drawn.add(pair)
                self._draw_edge(stdscr, layout, rid, neighbor)

    def _draw_all_edges(self, stdscr, room_ids, matrix, num_rooms, layout):
        """Draw all edges — each undirected edge drawn exactly once."""
        drawn = set()
        for i in range(num_rooms):
            self._process_edge(stdscr, room_ids, matrix, num_rooms, layout, i, drawn)
    
    def _get_node_label_attr(self, rid, current_room):
        """Return (label, attr) for a minimap node."""
        if rid == current_room:
            return f"[{rid}]", curses.color_pair(1) | curses.A_BOLD
        if rid in self.rooms_visited:
            has_treasure = self.engine.get_room_treasure_status(rid)
            label = f"(*{rid})" if has_treasure else f"({rid})"
            attr = curses.color_pair(4) if has_treasure else curses.color_pair(2)
            return label, attr
        return f" {rid} ", curses.color_pair(3)

    def _draw_all_nodes(self, stdscr, room_ids, layout, current_room):
        """Draw room labels on top of edges."""
        for rid in room_ids:
            screen_row, screen_col = layout.node_screen[rid]
            if screen_row >= curses.LINES - 4:
                continue
            label, attr = self._get_node_label_attr(rid, current_room)
            try:
                stdscr.addstr(screen_row, screen_col, label, attr)
            except curses.error:
                pass

    @staticmethod
    def _draw_legend(stdscr, legend_row, map_start_col):
        """Draw the minimap legend."""
        try:
            stdscr.addstr(legend_row,     map_start_col, "[x] you here",
                          curses.color_pair(1))
            stdscr.addstr(legend_row + 1, map_start_col, "(x) visited",
                          curses.color_pair(2))
            stdscr.addstr(legend_row + 2, map_start_col, "(*x) has loot",
                          curses.color_pair(4))
            stdscr.addstr(legend_row + 3, map_start_col, " x  unvisited",
                          curses.color_pair(3))
        except curses.error:
            pass

    def draw_minimap(self, stdscr, width):
        try:
            matrix, room_ids, num_rooms = self.engine.get_adjacency_matrix()
            current_room = self.engine.player.get_room()
            pos = self.compute_layout(room_ids, matrix, num_rooms)
            layout = self._build_layout(pos, width)

            try:
                stdscr.addstr(layout.map_start_row, layout.map_start_col,
                              "=== MAP ===", curses.color_pair(3) | curses.A_BOLD)
            except curses.error:
                pass

            self._draw_all_edges(stdscr, room_ids, matrix, num_rooms, layout)
            self._draw_all_nodes(stdscr, room_ids, layout, current_room)

            legend_row = layout.map_start_row + (layout.max_row + 1) * 3 + 3
            self._draw_legend(stdscr, legend_row, layout.map_start_col)

        except Exception:
            pass

    def draw_controls(self, stdscr, height):
        controls = "WASD / Arrows: Move | r: Reset | q: Quit"
        stdscr.addstr(height - 3, 0, controls)

    def _victory_status(self, total, rooms_total):
        """Return victory status string."""
        return (f"VICTORY! All {total} treasures collected! "
                f"Steps: {self.steps} | "
                f"Rooms visited: {len(self.rooms_visited)}/{rooms_total} | "
                f"Press 'q' to quit.")

    def _progress_status(self, collected, total, rooms_total):
        """Return in-progress status string."""
        return (f"Treasures: {collected}/{total} | "
                f"Steps: {self.steps} | "
                f"Rooms: {len(self.rooms_visited)}/{rooms_total}")

    def draw_title(self, stdscr, width):
        """Title + email at top"""
        title = "Treasure Runner - jiya.jayswal@email.com"
        stdscr.addstr(0, 0, title[:width-1], curses.A_BOLD | curses.color_pair(1))

    def draw_game_elements(self, stdscr):
        """Game elements legend shown to the right of the board."""
        try:
            board_str = self.engine.render_current_room()
            board_w = len(board_str.splitlines()[0]) if board_str.splitlines() else 0
        except Exception:
            board_w = 20

        legend_col = 3 + board_w + 3  # 3 = start_col from draw_game_centered, +3 gap

        elements = [
            ("Game Elements:", curses.A_BOLD),
            ("@ - player",     curses.color_pair(1) | curses.A_BOLD),
            ("# - wall",       curses.color_pair(5)),
            ("$ - treasure",       curses.color_pair(4) | curses.A_BOLD),
            ("X - portal",       curses.color_pair(6) | curses.A_BOLD),
            ("O - pushable",   curses.color_pair(6) | curses.A_BOLD),
        ]

        for i, (text, attr) in enumerate(elements):
            try:
                stdscr.addstr(3 + i, legend_col, text, attr)
            except curses.error:
                pass

    def draw_controls(self, stdscr, height):
        """Enhanced controls"""
        controls = "Game Controls: WASD/Arrows=Move | r=Reset | q=Quit"
        stdscr.addstr(height - 3, 0, controls, curses.A_BOLD | curses.color_pair(1))

    def draw_status_bar(self, stdscr, height, width):
        """Enhanced player status"""
        try:
            collected = self.engine.player.get_collected_count()
            total = self.engine.get_total_treasure_count()
            rooms_total = self.engine.get_room_count()
            status = (f"Player Status: Gold: {collected}/{total} | "
                    f"Rooms: {len(self.rooms_visited)}/{rooms_total} | "
                    f"Steps: {self.steps}")
            stdscr.addstr(height - 2, 0, status[:width-1], curses.color_pair(2))
        except:
            stdscr.addstr(height - 2, 0, "Player Status: Error")

    def _do_move(self, direction, message):
        """Execute a move and update tracking state."""
        self.engine.move_player(direction)
        self.steps += 1
        self.rooms_visited.add(self.engine.player.get_room())
        self.message = message

    def handle_input(self, key):
        try:
            if key == ord('q'):
                self.running = False
            elif self.victory:
                return
            elif key in (curses.KEY_UP, ord('w')):
                self._do_move(Direction.NORTH, "Moved up")
            elif key in (curses.KEY_DOWN, ord('s')):
                self._do_move(Direction.SOUTH, "Moved down")
            elif key in (curses.KEY_LEFT, ord('a')):
                self._do_move(Direction.WEST, "Moved left")
            elif key in (curses.KEY_RIGHT, ord('d')):
                self._do_move(Direction.EAST, "Moved right")
            elif key == ord('r'):
                self.engine.reset()
                self.steps = 0
                self.victory = False
                self.rooms_visited = {self.engine.player.get_room()}
                self.message = "Game reset"
        except Exception as err:
            self.message = f"Error: {str(err)}"
