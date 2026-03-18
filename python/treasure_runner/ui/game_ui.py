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

    # =========================
    # ENTRY POINT
    # =========================
    def run(self):
        curses.wrapper(self.main)

    # =========================
    # MAIN LOOP (MVC FLOW)
    # =========================
    def main(self, stdscr):
        curses.curs_set(0)
        stdscr.keypad(True)

        while self.running:
            stdscr.clear()

            # 1. DRAW
            self.draw(stdscr)

            stdscr.refresh()

            # 2. INPUT
            key = stdscr.getch()

            # 3. UPDATE (Controller via GameEngine)
            self.handle_input(key)

    # =========================
    # DRAWING
    # =========================
    def draw(self, stdscr):
        height, width = stdscr.getmaxyx()

        self.draw_message_bar(stdscr, width)
        self.draw_room_info(stdscr)
        self.draw_game(stdscr)
        self.draw_controls(stdscr, height)
        self.draw_status_bar(stdscr, height, width)

    def draw_message_bar(self, stdscr, width):
        stdscr.addstr(0, 0, self.message[:width - 1])

    def draw_room_info(self, stdscr):
        # TODO: replace with actual room info from engine
        try:
            room_info = self.engine.get_current_room_name()
        except:
            room_info = "Room: Unknown"

        stdscr.addstr(1, 0, f"Room: {room_info}")

    def draw_game(self, stdscr):
        try:
            board_str = self.engine.render_current_room()
            rows = board_str.splitlines()
            for y, row in enumerate(rows):
                for x, ch in enumerate(row):
                    stdscr.addch(y + 3, x, ch)
        except Exception:
            stdscr.addstr(3, 0, "[Board not available yet]")

    def draw_controls(self, stdscr, height):
        controls = "WASD / Arrows: Move | >: Portal | r: Reset | q: Quit"
        stdscr.addstr(height - 3, 0, controls)

    def draw_status_bar(self, stdscr, height, width):
        try:
            # 🔴 TODO: replace with real engine calls
            gold = self.engine.get_gold()
            rooms = self.engine.get_rooms_visited()
            status = f"Gold: {gold} | Rooms: {rooms}"
        except:
            status = "Gold: ? | Rooms: ?"

        stdscr.addstr(height - 2, 0, status[:width - 1])

    # =========================
    # INPUT HANDLING
    # =========================
    def handle_input(self, key):
        try:
            if key == ord('q'):
                self.running = False

            elif key in (curses.KEY_UP, ord('w')):
                self.engine.move_player(Direction.NORTH)
                self.message = "Moved up"

            elif key in (curses.KEY_DOWN, ord('s')):
                self.engine.move_player(Direction.SOUTH)
                self.message = "Moved down"

            elif key in (curses.KEY_LEFT, ord('a')):
                self.engine.move_player(Direction.WEST)
                self.message = "Moved left"

            elif key in (curses.KEY_RIGHT, ord('d')):
                self.engine.move_player(Direction.EAST)
                self.message = "Moved right"

            elif key == ord('r'):
                self.engine.reset_game()
                self.message = "Game reset"

            elif key == ord('>'):
                self.engine.use_portal()
                self.message = "Used portal"

        except Exception as err:
            self.message = f"Error: {str(err)}"

   
       