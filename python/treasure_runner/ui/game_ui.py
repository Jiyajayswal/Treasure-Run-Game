# python3 python/run_game.py --config assets/example_integration_run.ini --profile assets/test.json
import curses
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.bindings.bindings import Direction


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
        curses.init_pair(6, curses.COLOR_MAGENTA, -1)  # portals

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
        self.draw_game(stdscr)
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

    def draw_game(self, stdscr):
        try:
            board_str = self.engine.render_current_room()
            rows = board_str.splitlines()
            for y, row in enumerate(rows):
                for x, char in enumerate(row):
                    if char == '#':
                        stdscr.addch(y + 3, x, char, curses.color_pair(5))
                    elif char == '*':
                        stdscr.addch(y + 3, x, char, curses.color_pair(4) | curses.A_BOLD)
                    elif char in ('X', 'P'):
                        stdscr.addch(y + 3, x, char, curses.color_pair(6) | curses.A_BOLD)
                    elif char == '@':
                        stdscr.addch(y + 3, x, char, curses.color_pair(1) | curses.A_BOLD)
                    elif char == 'O':
                        # pushable block — magenta bold
                        stdscr.addch(y + 3, x, char, curses.color_pair(6) | curses.A_BOLD)
                    elif char == '$':
                        # treasure on floor — cyan bold
                        stdscr.addch(y + 3, x, char, curses.color_pair(4) | curses.A_BOLD)
                    else:
                        stdscr.addch(y + 3, x, char)
        except Exception:
            stdscr.addstr(3, 0, "[Board not available yet]")


    def compute_layout(self, room_ids, matrix, n):
        """BFS layout using adjacency matrix."""
        from collections import deque

        pos = {}
        visited = set()
        queue = deque()
        queue.append((room_ids[0], 0, 0))
        visited.add(room_ids[0])
        row_usage = {}

        while queue:
            rid, col, row = queue.popleft()
            if row not in row_usage:
                row_usage[row] = 0
            actual_col = max(col, row_usage[row])
            row_usage[row] = actual_col + 1
            pos[rid] = (actual_col, row)

            idx = room_ids.index(rid)
            child_col = actual_col
            for j in range(n):
                if matrix[idx * n + j] == 1 and room_ids[j] not in visited:
                    visited.add(room_ids[j])
                    queue.append((room_ids[j], child_col, row + 1))
                    child_col += 1

        for rid in room_ids:
            if rid not in pos:
                max_r = max(r for _, r in pos.values()) + 1
                pos[rid] = (0, max_r)

        return pos


    def draw_minimap(self, stdscr, width):
        try:
            matrix, room_ids, n = self.engine.get_adjacency_matrix()
            current_room = self.engine.player.get_room()
            pos = self.compute_layout(room_ids, matrix, n)

            cell_w = 8
            cell_h = 3

            max_col = max(c for c, r in pos.values())
            max_row = max(r for c, r in pos.values())
            map_start_col = width - (max_col + 1) * cell_w - 6
            map_start_row = 3
            if map_start_col < 1:
                map_start_col = 1

            # precompute screen pos for every node
            node_screen = {}
            for rid in room_ids:
                c, r = pos[rid]
                sr = map_start_row + 2 + r * cell_h
                sc = map_start_col + c * cell_w
                node_screen[rid] = (sr, sc)

            # build protected zone — no edge drawing over these cells
            node_cells = set()
            for rid in room_ids:
                sr, sc = node_screen[rid]
                for dc in range(6):
                    node_cells.add((sr, sc + dc))

            # header
            try:
                stdscr.addstr(map_start_row, map_start_col,
                            "=== MAP ===", curses.color_pair(3) | curses.A_BOLD)
            except curses.error:
                pass

            # helpers that never write on node cells
            def hline(row, c_start, c_end):
                for c in range(c_start, c_end):
                    if (row, c) not in node_cells:
                        try:
                            stdscr.addch(row, c, '-', curses.color_pair(3))
                        except curses.error:
                            pass

            def vline(col, r_start, r_end):
                for r in range(r_start, r_end):
                    if (r, col) not in node_cells:
                        try:
                            stdscr.addch(r, col, '|', curses.color_pair(3))
                        except curses.error:
                            pass

            # PASS 1 — edges only
            drawn = set()
            for i, rid in enumerate(room_ids):
                sr1, sc1 = node_screen[rid]
                c1, r1 = pos[rid]
                for j in range(n):
                    if matrix[i * n + j] != 1:
                        continue
                    nb = room_ids[j]
                    key = (min(rid, nb), max(rid, nb))
                    if key in drawn:
                        continue
                    drawn.add(key)

                    sr2, sc2 = node_screen[nb]
                    c2, r2 = pos[nb]

                    # exit right side of source label, enter left side of target
                    ex = sc1 + 5   # exit col
                    ey = sr1
                    tx = sc2       # target col
                    ty = sr2

                    if r1 == r2:
                        # pure horizontal
                        hline(ey, min(ex, tx), max(ex, tx))

                    elif c1 == c2:
                        # pure vertical
                        vline(sc1 + 1, min(ey, ty) + 1, max(ey, ty))

                    else:
                        # elbow: horizontal first, then vertical
                        elbow_col = tx + 1
                        hline(ey, min(ex, elbow_col), max(ex, elbow_col) + 1)
                        vline(elbow_col, min(ey, ty) + 1, max(ey, ty))

            # PASS 2 — nodes always drawn last so labels are never overwritten
            for rid in room_ids:
                sr, sc = node_screen[rid]
                if sr >= curses.LINES - 4:
                    continue

                if rid == current_room:
                    label = f"[{rid}]"
                    attr = curses.color_pair(1) | curses.A_BOLD
                elif rid in self.rooms_visited:
                    has_t = self.engine.get_room_treasure_status(rid)
                    label = f"(*{rid})" if has_t else f"({rid})"
                    attr = curses.color_pair(4) if has_t else curses.color_pair(2)
                else:
                    label = f" {rid} "
                    attr = curses.color_pair(3)

                try:
                    stdscr.addstr(sr, sc, label, attr)
                except curses.error:
                    pass

            # legend
            legend_row = map_start_row + (max_row + 1) * cell_h + 3
            try:
                stdscr.addstr(legend_row,     map_start_col, "[x] you here",  curses.color_pair(1))
                stdscr.addstr(legend_row + 1, map_start_col, "(x) visited",   curses.color_pair(2))
                stdscr.addstr(legend_row + 2, map_start_col, "(*x) has loot", curses.color_pair(4))
                stdscr.addstr(legend_row + 3, map_start_col, " x  unvisited", curses.color_pair(3))
            except curses.error:
                pass

        except Exception:
            pass


    def draw_minimap_legend(self, stdscr, map_start_row, map_start_col):
        stdscr.addstr(map_start_row + 2, map_start_col, 
                    "[X] = you", curses.color_pair(1))
        stdscr.addstr(map_start_row + 3, map_start_col, 
                    "(X) = visited", curses.color_pair(2))
        stdscr.addstr(map_start_row + 4, map_start_col, 
                    "(X) = has treasure", curses.color_pair(4))
        stdscr.addstr(map_start_row + 5, map_start_col, 
                    " X  = unvisited", curses.color_pair(3))

    def draw_controls(self, stdscr, height):
        controls = "WASD / Arrows: Move | r: Reset | q: Quit"
        stdscr.addstr(height - 3, 0, controls)

    def draw_status_bar(self, stdscr, height, width):
        try:
            collected = self.engine.player.get_collected_count()
            total = self.engine.get_total_treasure_count()
            rooms_total = self.engine.get_room_count()

            if total > 0 and collected >= total:
                self.victory = True
                status = (f"🎉 VICTORY! All {total} treasures collected! "
                          f"Steps: {self.steps} | "
                          f"Rooms visited: {len(self.rooms_visited)}/{rooms_total} | "
                          f"Press 'q' to quit.")
            else:
                status = (f"Treasures: {collected}/{total} | "
                          f"Steps: {self.steps} | "
                          f"Rooms: {len(self.rooms_visited)}/{rooms_total}")
        except Exception as e:
            status = f"Error: {e}"

        stdscr.addstr(height - 2, 0, status[:width - 1])

    def handle_input(self, key):
        try:
            if key == ord('q'):
                self.running = False

            elif self.victory:
                return  # ignore all input except q after victory

            elif key in (curses.KEY_UP, ord('w')):
                self.engine.move_player(Direction.NORTH)
                self.steps += 1
                self.rooms_visited.add(self.engine.player.get_room())
                self.message = "Moved up"

            elif key in (curses.KEY_DOWN, ord('s')):
                self.engine.move_player(Direction.SOUTH)
                self.steps += 1
                self.rooms_visited.add(self.engine.player.get_room())
                self.message = "Moved down"

            elif key in (curses.KEY_LEFT, ord('a')):
                self.engine.move_player(Direction.WEST)
                self.steps += 1
                self.rooms_visited.add(self.engine.player.get_room())
                self.message = "Moved left"

            elif key in (curses.KEY_RIGHT, ord('d')):
                self.engine.move_player(Direction.EAST)
                self.steps += 1
                self.rooms_visited.add(self.engine.player.get_room())
                self.message = "Moved right"

            elif key == ord('r'):
                self.engine.reset()
                self.steps = 0
                self.victory = False
                self.rooms_visited = {self.engine.player.get_room()}
                self.message = "Game reset"

        except Exception as err:
            self.message = f"Error: {str(err)}"
# import curses
# from treasure_runner.models.game_engine import GameEngine
# from treasure_runner.bindings.bindings import Direction


# class GameUI:
#     def __init__(self, config_path, profile_path):
#         self.config_path = config_path
#         self.profile_path = profile_path

#         self.engine = GameEngine(config_path)

#         self.message = "Welcome to Treasure Runner!"
#         self.running = True
#         self.steps = 0
#         self.rooms_visited = set()
#         self.rooms_visited.add(self.engine.player.get_room())
#         self.victory = False

#     def run(self):
#         curses.wrapper(self.main)

#     def main(self, stdscr):
#         curses.curs_set(0)
#         stdscr.keypad(True)

#         while self.running:
#             stdscr.clear()
#             self.draw(stdscr)
#             stdscr.refresh()
#             key = stdscr.getch()
#             self.handle_input(key)

#     def draw(self, stdscr):
#         height, width = stdscr.getmaxyx()

#         self.draw_message_bar(stdscr, width)
#         self.draw_room_info(stdscr)
#         self.draw_game(stdscr)
#         self.draw_controls(stdscr, height)
#         self.draw_status_bar(stdscr, height, width)

#     def draw_message_bar(self, stdscr, width):
#         stdscr.addstr(0, 0, self.message[:width - 1])

#     def draw_room_info(self, stdscr):
#         try:
#             room_id = self.engine.player.get_room()
#             room_info = f"Room #{room_id}"
#         except Exception:
#             room_info = "Room: Unknown"

#         stdscr.addstr(1, 0, room_info)

#     def draw_game(self, stdscr):
#         try:
#             board_str = self.engine.render_current_room()
#             rows = board_str.splitlines()

#             for y, row in enumerate(rows):
#                 for x, char in enumerate(row):
#                     stdscr.addch(y + 3, x, char)

#         except Exception:
#             stdscr.addstr(3, 0, "[Board not available yet]")

#     def draw_controls(self, stdscr, height):
#         controls = "WASD / Arrows: Move | r: Reset | q: Quit"
#         stdscr.addstr(height - 3, 0, controls)

#     def draw_status_bar(self, stdscr, height, width):
#         try:
#             collected = self.engine.player.get_collected_count()
#             total = self.engine.get_total_treasure_count()
#             rooms_total = self.engine.get_room_count()

#             if total > 0 and collected >= total:
#                 self.victory = True
#                 status = (f"🎉 VICTORY! All {total} treasures collected! "
#                         f"Steps: {self.steps} | "
#                         f"Rooms visited: {len(self.rooms_visited)}/{rooms_total} | "
#                         f"Press 'q' to quit.")
#             else:
#                 status = (f"Treasures: {collected}/{total} | "
#                         f"Steps: {self.steps} | "
#                         f"Rooms: {len(self.rooms_visited)}/{rooms_total}")
#         except Exception as e:
#             status = f"Error: {e}"

#         stdscr.addstr(height - 2, 0, status[:width - 1])


#     def handle_input(self, key):
#         try:
#             if key == ord('q'):
#                 self.running = False

#             elif self.victory:
#                 return  # ignore all input except q after victory

#             elif key in (curses.KEY_UP, ord('w')):
#                 self.engine.move_player(Direction.NORTH)
#                 self.steps += 1
#                 self.rooms_visited.add(self.engine.player.get_room())
#                 self.message = "Moved up"

#             elif key in (curses.KEY_DOWN, ord('s')):
#                 self.engine.move_player(Direction.SOUTH)
#                 self.steps += 1
#                 self.rooms_visited.add(self.engine.player.get_room())
#                 self.message = "Moved down"

#             elif key in (curses.KEY_LEFT, ord('a')):
#                 self.engine.move_player(Direction.WEST)
#                 self.steps += 1
#                 self.rooms_visited.add(self.engine.player.get_room())
#                 self.message = "Moved left"

#             elif key in (curses.KEY_RIGHT, ord('d')):
#                 self.engine.move_player(Direction.EAST)
#                 self.steps += 1
#                 self.rooms_visited.add(self.engine.player.get_room())
#                 self.message = "Moved right"

#             elif key == ord('r'):
#                 self.engine.reset()
#                 self.steps = 0
#                 self.rooms_visited = {self.engine.player.get_room()}
#                 self.message = "Game reset"

#         except Exception as err:
#             self.message = f"Error: {str(err)}"

