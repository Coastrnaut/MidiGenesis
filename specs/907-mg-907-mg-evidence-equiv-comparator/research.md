# Research: `mg_evidence equiv` (MG-907)

## D1 Field classes by name, not by value

- **Decision**: The tolerance class of a float is decided by its field name:
  - The last object key on its path names a statistic: `estimate`, `interval`, `lo`, `hi`, `p`, `p_raw`, `hl`, `mde`.
  - Or it names a log or exp value: the key contains `log`, `exp`, `entropy`, `information`, `tension` or `fit`.
  - Or it names a ratio or correlation: the value and its partner both lie in [0, 1], or the key contains `corr`,
    `rate` or `ratio`.
  - Any other float is exact.
- **Rationale**: reproduction-rules.md section 2 defines its classes by kind of value. Field names are the only stable
  marker in the result files. The conservative reading leaves unknown floats exact, so the comparator never invents a
  tolerance.
- **Alternatives considered**: a per-entry tolerance table, rejected because none exists and Round 7 expects byte
  identity. A single global 1e-9, rejected because it is wrong for log values.

## D2 Statistic tolerance = 10x the class tolerance

- **Decision**: A statistic field is compared within 10 times the tolerance of its underlying class. The underlying
  class is 1e-9, or 1e-7 when the key also matches the log/exp marker. So the bound is 1e-8 or 1e-6.
- **Rationale**: The rules say statistics may differ "within 10x". The class of the input values is not visible in a
  result file, so the class of the field name is used.

## D3 Export through git objects

- **Decision**: `git rev-parse --verify REV^{commit}` gives the full commit. Then `git ls-tree -r -z --full-tree
  <commit> -- scripts/experiments/<path>` lists the files. Each blob is written from `git cat-file blob <sha>`, taken
  raw from the MG-906 process helper's stdout bytes.
- **Rationale**: This is byte-exact, with no checkout and no autocrlf or smudge filters. It needs no tar and works on
  Linux unchanged.
- **Alternatives considered**: `git archive` piped to tar, rejected (needs tar and a pipe). `git show REV:path`,
  rejected (applies textconv in some configurations).
- **Note**: Symlinks and submodules under scripts/experiments are refused (exit 5). None exist today.

## D4 Worktrees for `equiv run`

- **Decision**: `git -C ROOT worktree add --detach WORK/<side>/checkout HEAD` for each side. The old side gets
  scripts/experiments deleted and replaced by the export. After the run, `git worktree remove --force` removes each
  worktree, then `git worktree prune`.
- **Rationale**: The runner reads registry, freeze, fixtures and git state from `--root`. A worktree gives both sides
  the same commit and the same inputs. Only the old side's scripts differ, which is exactly the variable under test.
- **Risk**: A crash leaves a registered worktree behind. The next `equiv run` on the same WORK refuses a non-empty
  WORK (exit 7) and names `git worktree prune` in the message.

## D5 Fixed clock

- **Decision**: Both runners get `--clock 2000-01-01T00:00:00+00:00`.
- **Rationale**: The runner stamps `ended_utc` and the songs folder name from the clock. A fixed clock makes the two
  sides and repeats byte-comparable. The excluded-field list still names the time fields for runs made without it.

## D6 Refusal rule source

- **Decision**: These locations are refused when given anywhere as input:
  - out/r6-holdout and any folder named `MidiGenesis-holdout-backup`.
  - tests/fixtures/r6/holdout and tests/fixtures/r6/main.
  - The seeds in `run_seeds` of tests/fixtures/r6/manifest.json.
  The manifest is read from the root. If it is missing, the seed list is empty and the run record notes it.
- **How paths are checked**: Each path is made absolute and normalised lexically. Its components are then compared
  case-insensitively against each refused location. Nothing is listed or opened at a refused location.
- **Rationale**: Equivalence-checklist 5.5 (no-peek) and 1.3 (classes), and the brief's rule that inputs are dev,
  synthetic, planted and mock only.

## D7 Condition 9 real-shaped pair

- **Decision**: One real run folder pair is captured into tests/evidence/equiv/real/: a dry run of an entry with the
  slot's Release binaries on dev inputs, run twice. A capture note records the command, the commit and the sha256 of
  every file. keys.txt lists every field name the comparator treats specially. The test fails when a listed key
  appears in no real fixture file (key presence) and when the real pair does not compare `identical`.
- **Rationale**: This is the lead's condition 9 lesson (E17). Hand-planted pairs alone cannot show that the
  comparator's special keys exist in real output.
