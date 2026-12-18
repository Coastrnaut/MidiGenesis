# Quickstart: MG-3628 independent acceptance (backfill, 2026-12-18)

Prerequisites: a Release build (`midigenesis.exe` and the studio tools in one folder) and the experiment Python
(`python -I`). Inputs are the repository's funk fixture only (`tests/fixtures/chart/funk-002.mgchart`).

## Run the acceptance tests

```text
ctest --preset agent-ninja-release -R "^(cli\.chart_accept|core\.chart_identity|core\.revision_store_recovery|core\.experiment_audibility_guard)$" --output-on-failure
```

Expected: all pass. `cli.chart_accept` runs `scripts/experiments/review/tests/accept_test.py` against the build folder.

## What the run shows

| Case (spec) | Expected |
|---|---|
| pair against itself, a tie (SC-2, FR-2) | `retained reference`, two "gain against" causes |
| gain of exactly 1e-9, CHART exactly 0.90 (FR-2) | not a strict pass; the next float above passes |
| lost metric (SC-2) | `inconclusive`, the term named against both records |
| source or MIDI hash mismatch (FR-13) | `error` |
| moved hook onset, about 16 ms nudge (SC-2 report-only, owner Q2) | `onsets_moved` reported in the records; no cause names an onset, nudge, timing or hook; `hook` "not judged" |
| velocity cell below the lane minimum, no receipt (SC-3) | sound decision `pending`; symbolic verdict still given |
| nonmusical negative controls (SC-1) | `error` with the reader's named cause |
| replay of a credited title (FR-4) | the correction record appends nothing (`core.revision_store_recovery`) |

## Run one contract by hand

```text
python -I scripts/experiments/review/accept.py <contract.json> --bin-dir <build folder>
```

The contract is `mg.accept.contract/1` (title, weights, dialect, lead, final, parent with spans, original, each pinned
by sha256). The verdict (`mg.accept.verdict/1`) is printed as JSON; in the default mode exit 0 is a strict pass and 3 any other verdict.
