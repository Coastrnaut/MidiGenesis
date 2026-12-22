# Data model: MG-1629

- **ArchivePart** (not stored): kind (stored kind | renders | asset:<name> | records), text for people, bytes.
- **ArchiveEstimate** (not stored): bytes (sum of parts), parts (largest first), dominant (bytes*5 >= total, at most 3;
  else the largest), compact flag.
