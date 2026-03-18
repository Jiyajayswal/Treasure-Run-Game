#!/usr/bin/env python3
"""Deterministic system integration test runner for Treasure Runner."""

import os
import argparse
from treasure_runner.bindings import Direction
from treasure_runner.models.game_engine import GameEngine
from treasure_runner.models.exceptions import GameError, ImpassableError


def parse_args():
    parser = argparse.ArgumentParser(description="Treasure Runner integration test logger")
    parser.add_argument("--config", required=True, help="Path to generator config file")
    parser.add_argument("--log", required=True, help="Output log path")
    return parser.parse_args()


def player_state_str(engine):
    player = engine.player
    room = player.get_room()
    x, y = player.get_position() 
    collected = player.get_collected_count()
    return f"room={room}|x={x}|y={y}|collected={collected}"


def find_entry_direction(engine):
    directions = [Direction.SOUTH, Direction.WEST, Direction.NORTH, Direction.EAST]

    for direction in directions:
        before_room = engine.player.get_room()
        before_pos = engine.player.get_position()

        try:
            engine.move_player(direction)

            after_room = engine.player.get_room()
            after_pos = engine.player.get_position()

            if after_room == before_room and after_pos != before_pos:
                engine.reset()
                return direction
            else:
                engine.reset()

        except ImpassableError:
            engine.reset()
        except GameError:
            engine.reset()

    return None


def run_integration(config_path, log_path):
    lines = []
    step = 0

    dir_names = {
        Direction.NORTH: "NORTH",
        Direction.SOUTH: "SOUTH",
        Direction.EAST: "EAST",
        Direction.WEST: "WEST",
    }

    lines.append(f"RUN_START|config={config_path}")

    engine = GameEngine(config_path)

    spawn_state = player_state_str(engine)
    lines.append(f"STATE|step={step}|phase=SPAWN|state={spawn_state}")

    entry_dir = find_entry_direction(engine)

    if entry_dir is None:
        lines.append("ENTRY|direction=NONE")

        step += 1
        before_state = player_state_str(engine)

        lines.append(
            f"MOVE|step={step}|phase=ENTRY|dir=NONE|result=ERROR|before={before_state}|after={before_state}|delta_collected=0"
        )

        lines.append("TERMINATED: Initial Move Error")
        lines.append(
            f"RUN_END|steps={step}|collected_total={engine.player.get_collected_count()}"
        )

        engine.destroy()

        with open(log_path, "w") as f:
            f.write("\n".join(lines) + "\n")

        return

    lines.append(f"ENTRY|direction={dir_names[entry_dir]}")

    engine.reset()

    step += 1
    before_state = player_state_str(engine)
    collected_before = engine.player.get_collected_count()

    try:
        engine.move_player(entry_dir)

        after_state = player_state_str(engine)
        delta = engine.player.get_collected_count() - collected_before

        lines.append(
            f"MOVE|step={step}|phase=ENTRY|dir={dir_names[entry_dir]}|result=OK|before={before_state}|after={after_state}|delta_collected={delta}"
        )

    except GameError:
        after_state = player_state_str(engine)

        lines.append(
            f"MOVE|step={step}|phase=ENTRY|dir={dir_names[entry_dir]}|result=ERROR|before={before_state}|after={after_state}|delta_collected=0"
        )

        lines.append("TERMINATED: Initial Move Error")

        lines.append(
            f"RUN_END|steps={step}|collected_total={engine.player.get_collected_count()}"
        )

        engine.destroy()

        with open(log_path, "w") as f:
            f.write("\n".join(lines) + "\n")

        return

    for sweep_dir in [Direction.SOUTH, Direction.WEST, Direction.NORTH, Direction.EAST]:

        dir_name = dir_names[sweep_dir]

        lines.append(f"SWEEP_START|phase=SWEEP_{dir_name}|dir={dir_name}")

        seen_states = set()
        stop_reason = None
        move_count = 0

        while stop_reason is None:

            current_state = player_state_str(engine)

            if current_state in seen_states:
                stop_reason = "CYCLE_DETECTED"
                break

            seen_states.add(current_state)

            before_state = player_state_str(engine)

            step += 1

            collected_before = engine.player.get_collected_count()

            try:
                engine.move_player(sweep_dir)

                after_state = player_state_str(engine)

                delta = engine.player.get_collected_count() - collected_before

                move_count += 1

                lines.append(
                    f"MOVE|step={step}|phase=SWEEP_{dir_name}|dir={dir_name}|result=OK|before={before_state}|after={after_state}|delta_collected={delta}"
                )

            except ImpassableError:

                after_state = player_state_str(engine)

                lines.append(
                    f"MOVE|step={step}|phase=SWEEP_{dir_name}|dir={dir_name}|result=BLOCKED|before={before_state}|after={after_state}|delta_collected=0"
                )

                stop_reason = "BLOCKED"

            except GameError:

                after_state = player_state_str(engine)

                lines.append(
                    f"MOVE|step={step}|phase=SWEEP_{dir_name}|dir={dir_name}|result=ERROR|before={before_state}|after={after_state}|delta_collected=0"
                )

                stop_reason = "ERROR"

        lines.append(
            f"SWEEP_END|phase=SWEEP_{dir_name}|reason={stop_reason}|moves={move_count}"
        )

    final_state = player_state_str(engine)

    lines.append(f"STATE|step={step}|phase=FINAL|state={final_state}")

    lines.append(
        f"RUN_END|steps={step}|collected_total={engine.player.get_collected_count()}"
    )

    engine.destroy()

    with open(log_path, "w") as f:
        f.write("\n".join(lines) + "\n")


def main():
    args = parse_args()

    config_path = os.path.abspath(args.config)
    log_path = os.path.abspath(args.log)

    run_integration(config_path, log_path)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())


