# Research: operator replay (MG-958)

## R1 Normaliser path matching
- Decision: plain-text case-insensitive (ASCII) replacement for both slash forms of each anchor folder, longest pattern
  first (studio.py sorts by escaped pattern length; escaping adds one backslash per special character, so the order is
  computed on the escaped form to match exactly); a string holding `{` afterwards has `\` turned into `/`.
- Alternatives: std::regex icase with escaping (rejected: slower, same result).

## R2 Fresh folder
- Decision: default `<session>/replay-scratch`, removed first (studio.py `shutil.rmtree(ignore_errors=True)`); `--fresh`
  must be new or empty.

## R3 Script check
- Decision: a `studio run --transcript T` step copies the kept bytes to `<session>/replay-check/<seq>.jsonl` and runs
  `studio replay --transcript <copy>` with the step's `--input/--project/--seed/--clock` in the fresh scratch, as studio.py.

## R4 Rejection re-validation
- Decision: rejected.jsonl entries keyed by record sha256; codes re-derived by the MG-956 request checks with no child;
  secret-like requests withheld (reason secret_like), entries without a sidecar no_argv, non usage/validation codes
  session_state.

## R5 Comparison in the test
- Decision: each tool replays its own copy of the recorded session (default fresh folder), so the anchored report and the
  appended records compare byte for byte; planted copies: a rewritten output blob (mismatch, field files), a provider
  rewritten to a non-offline value with the chain re-hashed (refused step), and the four tamper cases (refused before
  any child).
