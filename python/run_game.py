import argparse
from treasure_runner.ui.game_ui import GameUI

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--config", required=True)
    parser.add_argument("--profile", required=True)

    args = parser.parse_args()

    ui = GameUI(args.config, args.profile)
    ui.run()

if __name__ == "__main__":
    main()