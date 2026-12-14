# Data model: MG-3583

- **LockSummary.trackIds**: IDs (StableId) of locked tracks whose name is empty or shared with another track, in song order. JSON `locks.track_ids` (array of integers), absent when empty.
- **Track.locked**: unchanged; follows the track's stable ID.
