import json
import os
from datetime import datetime, timezone


class PlayerProfile:
    """Loads, updates, and saves the player profile JSON."""

    def __init__(self, profile_path: str):
        self.path = profile_path
        self.name = "Player"
        self.games_played = 0
        self.max_treasure_collected = 0
        self.most_rooms_completed = 0
        self.timestamp_last_played = ""
        self.is_new = False

    def load(self) -> bool:
        """Load profile from disk. Returns True if file existed."""
        if not os.path.exists(self.path):
            self.is_new = True
            return False
        with open(self.path, "r", encoding="utf-8") as file_handle:
            data = json.load(file_handle)
        self.name = data.get("player_name", "Player")
        self.games_played = data.get("games_played", 0)
        self.max_treasure_collected = data.get("max_treasure_collected", 0)
        self.most_rooms_completed = data.get("most_rooms_world_completed", 0)
        self.timestamp_last_played = data.get("timestamp_last_played", "")
        return True

    def save(self):
        """Write current profile to disk."""
        self.timestamp_last_played = datetime.now(timezone.utc).strftime(
            "%Y-%m-%dT%H:%M:%SZ"
        )
        data = {
            "player_name": self.name,
            "games_played": self.games_played,
            "max_treasure_collected": self.max_treasure_collected,
            "most_rooms_world_completed": self.most_rooms_completed,
            "timestamp_last_played": self.timestamp_last_played,
        }
        with open(self.path, "w", encoding="utf-8") as file_handle:
            json.dump(data, file_handle, indent=2)

    def update_after_run(self, collected: int, rooms_visited: int):
        """Update stats after a game session ends."""
        self.games_played += 1
        self.max_treasure_collected = max(self.max_treasure_collected, collected)
        self.most_rooms_completed = max(self.most_rooms_completed, rooms_visited)

    def summary_lines(self) -> list:
        """Return profile as list of display strings."""
        return [
            f"Player:          {self.name}",
            f"Games played:    {self.games_played}",
            f"Best treasure:   {self.max_treasure_collected}",
            f"Best rooms:      {self.most_rooms_completed}",
            f"Last played:     {self.timestamp_last_played}",
        ]
    