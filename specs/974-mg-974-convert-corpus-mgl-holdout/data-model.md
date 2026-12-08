# Data model: MG-974

## Converted test (one per CTest name)
| Field | Value rule |
|---|---|
| name, labels, RUN_SERIAL, TIMEOUT, WORKING_DIRECTORY, skip and pass condition | equal to main after the last `git merge main` (T2) |
| program | `r6_<stem>_check` on `mg_core_tests` |
| subject | named in the map header (contracts/subjects.md) |
| ALLOW_INCLUDES / ALLOW_LINKS | test folder headers and tests/harness only; ALLOW_LINKS empty (mg_test_harness is implicit) |
| FIXTURES | the test folder plus the committed pinned files it reads |
| OLD_HARNESS | the Python file it replaces |
| SUBPROCESS_SCRIPTS | scripts/experiments/corpus.py (holdout tests only); scripts/experiments/run_experiment.py and the E13 step script (e13 tests, through the runner) |

## Holdout stand-in (holdout_standin)
- sealed/: briefs/brief-01..30.md, sidecars/brief-01..30.targets.json, songs/song-01..12.mgl (one invalid on request),
  bytes equal to standin.py's `standin_files`.
- repo/: git root with tests/fixtures/r6/holdout/sealed.sha256 (standin.py `render_hash_file` format), README.md,
  optional evidence-build record naming a source commit; git config as standin.py.
- States: sealed -> unsealed (record written) -> committed -> verified; planted transitions per the old tests.

## Corpus fixture tree (corpus_fixture_tree)
- ev/MG-286/real-claude-20261201T2103Z with mgl/, cells.jsonl (4 cells), wire.jsonl (3 dispatch, 2 results),
  result.json, sources.json; planted variants: identical duplicate, conflicting duplicate, hash mismatch, unknown source,
  missing path, unlisted folder.

## E13 synthetic corpus (e13_corpus_fixture)
- Sources fx-claude (cell 4, call 5), fx-local (call 3), fx-song (stage 2); EXPECTED rows per (provider, class); pooled
  cap 3 of 7; audit fixture tests/fixtures/r6/e13/mock-session-audit.json (pinned).

## Evidence (per HA data-model)
- `evidence/<stem>.assertion-map.md`, `evidence/<stem>.mutation-cases.txt`, `evidence/<stem>.mutation.log`,
  `evidence/properties-main.txt`, `evidence/properties-branch.txt`.
- State of an old harness: present -> replaced and deleted in one commit with map-lint OK, mutation run OK and
  props-compare OK.
