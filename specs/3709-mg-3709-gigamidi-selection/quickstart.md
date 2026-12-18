# Quickstart: MG-3709

Tests (synthetic): `ctest --preset agent-ninja-release -R "^evidence\.giga_" --timeout 900`.

Real run (outside the repository; counts only reported):

```text
mg_evidence giga-select --csv C:/GIT/MidiGenesis-tmp/gigamidi/Final-Metadata-Extended-GigaMIDI-Dataset-updated.csv
  --midi-root C:/GIT/MidiGenesis-tmp/gigamidi/extracted/Final_GigaMIDI_V1.1_Final/unz
  --map C:/GIT/MidiGenesis-tmp/steer-dialogue/quality-metrics/giga-genre-map-v1.tsv
  --rules C:/GIT/MidiGenesis-tmp/steer-dialogue/quality-metrics/research-lakh.md
  --lakh-root C:/GIT/MidiGenesis-tmp/lakh --lakh-corpus C:/GIT/MidiGenesis-tmp/lakh-run/select/corpus.tsv
  --lakh-rest C:/GIT/MidiGenesis-tmp/lakh-run/select/rest.tsv
  --lakh-artist-keys C:/GIT/MidiGenesis-tmp/lakh-run/select/artist_keys.tsv
  --lakh-lastfm C:/GIT/MidiGenesis-tmp/lakh/lastfm/lastfm_tags.tsv --out-dir C:/GIT/MidiGenesis-tmp/giga-run/select --jobs 6
```

Expected: selection.json counts (release pool 53,493 before identity; dedup and filter drops; kept per genre and tier).
A rerun with --jobs 1 gives byte-identical outputs.
