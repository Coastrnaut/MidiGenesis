# Data Model: Branch from a favourite without stopping playback

- **SessionView**: active branch name and id (never stored in the song history).
- **FavouriteBranchResult**: the new branch record and the view after the action.
- Playback state (existing MG-512 `TransportSnapshot` and event log): read only.
