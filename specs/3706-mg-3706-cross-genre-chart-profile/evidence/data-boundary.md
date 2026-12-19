# MG-3706 data boundary scan (T036, SC-006)

Scope: `git diff 8fa61ea6c0 HEAD` (the branch after the MG-3704 merge), 43 files, on 2026-12-18.

- No MIDI file in the diff (no `.mid`/`.midi` path).
- No added line names `MidiGenesis-tmp` or `lmd_full`, and no tab-separated row leads with an md5 or sha256.
- The only data resource is `resources/analysis/range/declaration-v1.json`, converted from research's side file
  (research/paper 8dab39e11a, sha256 205798698a477698d1dd7de9166ad575371e5f4e2993b5aee6f2fb30ea08cc62): metric ids,
  sides and reasons only.
- Tests build every input in code (synthetic statistics, declarations, metric tables and MIDI bytes); no build or test
  reads the dataset. Prototype profiles and their inputs stay in MidiGenesis-tmp/mg3706-proto and are not committed.
