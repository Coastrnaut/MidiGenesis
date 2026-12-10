# Reproduction order wording pass (research, 2026-12-09)

Owner order, 2026-12-09: "ok first reporduce on windows, then on linux, then on macos". This pass puts the planned
order into the paper docs other than `manuscript.md`. Plan of record: `rev13-reproduction-plan.md` (REV-13).

Wording used everywhere:
- Step W: "same-host recomputation (Windows, same frozen binaries)". Frozen bin-root binaries (manifest `cddd8b152`),
  stored outputs, zero paid calls, exact equality. A repeatability check, never called independent. Deviation item 40
  (pending): the owner approved at 20:34 EST; the row waits for the lead's append.
- Linux Track A: "same host, same commit, alternate OS and toolchain (Linux under WSL2)". Legs A-L1, A-L2, A-L3. REV-13
  section 4 tolerances. Not independent. Deviation item 38, `8d24fd057`.
- macOS: "A-ind (macOS arm64): independent host, cross-platform, same project team". First independent-host leg, not
  an independent group. Unpatched `macos-appleclang-release`; a needed patch means "not reproduced (platform patch
  needed)". Cross-architecture tolerances. Deviation item 39, `cb74b0013`.
- Track B retired; the old Windows A2 and A3 legs dropped; no step has run.
- Commands: `trackA-commands.md` (in preparation), cited as a path, not a link.

No sentence states or predicts a reproduction or RC1 outcome.

## Registration check

`git grep -n "reproduction" tools/ledger/repath.cpp` and CLAUDE.md: neither `v2/reproduction-plan.md` nor
`v2/reproduction-rules.md` is registered or frozen. Both were edited (top note only).

## Changes (line numbers after the edit)

| File | Line endings | Lines | Change |
|---|---|---|---|
| `docs/lab/paper/technical-report.md` | LF | 1630 | Future work item 9: the planned RC1 reproduction covers the RC1 runs, not X1. |
| same | | 1693-1694 | Statistics review item: W and Linux Track A are same host; only macOS is an independent host. |
| same | | 1772-1773 | Section 11 "not a cross-machine study": pointer to the planned reproduction; none has run. |
| same | | 1799-1812 | New paragraph after the RC1 evidence-build paragraph: the full planned order. |
| `docs/lab/paper/experiments.md` | LF | 248-249 | After the X8 artifacts (row "Same-team repetition"): repetition, not reproduction; pointer to 5.4. |
| same | | 298-299 | X1 (C20) bullet: planned order, only macOS independent, none run. |
| same | | 645-658 | Section 5.4 bullet: the full planned order. |
| `docs/lab/paper/candidate-studies.md` | CRLF | 599-603 | Dated superseded note above section 6 (Track A/B principles); bullets unchanged. |
| `docs/lab/paper/v2/reproduction-plan.md` | LF | 3-9 | Dated "Superseded 2026-12-09" note mapping old tracks to W / Linux Track A / macOS A-ind; body unchanged. |
| `docs/lab/paper/v2/reproduction-rules.md` | mixed (CRLF at top) | 3-9 | Same note, CRLF kept; adds that REV-13 section 4 applies sections 1, 2 and 2a to Linux Track A. Body unchanged. |

`docs/lab/paper/README.md` not changed: its file map has no reproduction wording that needs a pointer.
`docs/lab/paper/manuscript.md` not touched.
