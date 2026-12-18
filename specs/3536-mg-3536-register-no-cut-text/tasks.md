# Tasks: The generated red-team register shows whole verdicts and titles (MG-3536)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md
**Scratch**: `<scratch>` is the session scratchpad; `<scratch>/rpw` is a detached worktree of research/paper 306462d32.

## Phase 1: Setup

- [ ] T001 Create the scratch worktree `<scratch>/rpw` at research/paper 306462d32 and confirm it contains 7593af560 (quickstart.md step 1)

## Phase 3: User Story 1 - whole titles and verdicts (P1)

**Independent test**: source comparison of every register title and verdict.

- [ ] T002 [US1] Regenerate the register in `<scratch>/rpw/docs/lab/paper` and run the source comparison on `redteam-register.json` and `.md` (quickstart.md step 4); expect 0 titles and 0 verdicts differing
- [ ] T003 [US1] Regenerate with `7593af560^:docs/lab/paper/tools/integrate.py` and repeat the comparison for the before numbers (quickstart.md step 5); restore with `git checkout -- .`

## Phase 4: User Story 2 - header and stable bytes (P1)

- [ ] T004 [US2] Run the generator twice and `cmp` both register files; read the Markdown first line for "report only, never counted" (quickstart.md steps 2-3)

## Phase 5: User Story 3 - counting untouched (P2)

- [ ] T005 [US3] Compare `evidence-register.json` and `claim-evidence-matrix.csv` from the generator at `7593af560^` and at 306462d32 on the same inputs (quickstart.md step 6)

## Phase 6: Polish

- [ ] T006 Run research's self-check `python -I docs/lab/paper/tools/test_integrate_redteam.py` in `<scratch>/rpw`, confirm `git status --short` is empty, and record every result in specs/3536-mg-3536-register-no-cut-text/quickstart.md "## Result"

## Dependencies

T001 first; T002-T005 in any order after it (each restores the scratch tree); T006 last.

## Implementation strategy

US1 is the MVP (AC-1); US2 closes AC-2; US3 guards counting. No engineering source file changes.
