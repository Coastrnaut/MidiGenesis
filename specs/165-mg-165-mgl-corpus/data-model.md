# Data model: MG-165 MGL corpus

- **corpus.json**: `{"version": 1, "provenance": string, "entries": [Entry]}`.
- **Entry**: `file` (relative path under corpus/), `kind` (song | exercise), `family` (genre family or technique), `purpose`
  (one line), `seed` (integer), `midi_sha256` (64 lowercase hex).
- **Rules**: songs 285..315 s and ≥ 8 distinct families; exercises ≤ 8 bars; every `*.mgl` under corpus/ listed exactly once;
  titles unique and not in the deny list; plans canonical; zero errors and warnings; theme identities unique.
