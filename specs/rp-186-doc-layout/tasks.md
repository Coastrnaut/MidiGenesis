# Tasks: Simple public docs layout (RP-186)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/layout.md, quickstart.md
**Tests**: no new tracked tests; verification by throwaway helpers in gitignored `out/rp186/` and the existing checks.

## Phase 1: Setup

- [X] T001 Write the link helper `out/rp186/links.py` (python -I, stdlib): `rewrite` (move map, base-relative resolution, merge-source and lost-anchor rules of research D3, code fences skipped), `check` (broken relative links now vs base), `strings` (check-string finder), `scope` (allow-list over `git diff --name-only 14bfa905a..HEAD`)
- [X] T002 Record the baseline of the 29 doc-related checks in `out/rp186/baseline.txt` with `out/rp186/runchecks.sh` (done during plan: all pass)
- [X] T003 Re-grep the base for every non-markdown reference to a moved/merged/trimmed path into `out/rp186/refs.txt` (git grep over src/, include/, tests/, tools/, cmake/, CMakeLists, scripts/, .github/, docs/**/*.json)

## Phase 2: Foundational (blocks all stories)

- [X] T004 `git mv` the 38 `move` files of classification-v2.csv to `docs/lab/reference/<p>` (`docs/process/speckit.md` → `docs/lab/process/speckit.md`), run `links.py rewrite` over every markdown file in scope, commit and push (one commit)
- [X] T005 Copy the pre-trim text of the 13 kept pages that will be trimmed (docs/README.md, docs/guides/{quickstart,build,professional,ai-composer,engines,privacy-security,troubleshooting}.md, docs/mgl/{README,grammar}.md, docs/samples/README.md) to `docs/lab/reference/<p>`, and README.md, CONTRIBUTING.md to `docs/lab/reference/root/`, rewrite links inside the copies, commit and push

## Phase 3: User Story 1 - A newcomer finds the right page (P1)

**Goal**: the public tree of contracts/layout.md, brief and user-facing. **Independent test**: docs/README.md lists every public page; FR-005 holds.

- [X] T006 [US1] `git mv` the 12 merge sources to `docs/lab/reference/<p>` (full originals)
- [X] T007 [P] [US1] Write `docs/cli/README.md` from studio-cli.md, workspace-cli.md, generator-browser CLI part, midi-production-export synopsis, campaigns one-liner; keep the studio exit table verbatim and an `#adherence` section
- [X] T008 [P] [US1] Write `docs/mcp/README.md` from host-configuration.md, api-mcp-setup.md (MCP rows) and protocol.md summary; copy the `Supported revisions:` line byte-identical
- [X] T009 [P] [US1] Write `docs/architecture/README.md` from boundaries.md and developer-architecture.md (layers, directions, workspace authority, enforcement, link to lab ADRs)
- [X] T010 [P] [US1] Rewrite `docs/guides/professional.md` (~220 lines) absorbing generator-browser, instrument-preview, midi-production-export (`## Export` section), workspace basics and evaluation view; keep the round3_guides MG-574 menu paths and keys where they remain true
- [X] T011 [P] [US1] Rewrite `docs/guides/ai-composer.md` (~200 lines) absorbing composer-session, provider connect steps, song/album summary; keep online-offer statements
- [X] T012 [P] [US1] Rewrite `docs/guides/quickstart.md` (~220 lines) absorbing tutorial.md CLI part (verified sessions) and keeping images and the 11 AI-first steps
- [X] T013 [P] [US1] Rewrite `docs/guides/engines.md` (~150 lines) with summaries of profiles, forms, prompt words, pipelines, metrics, an `## Engine limits` paragraph; keep `## Determinism, seeds and reproduction` and count markers
- [X] T014 [P] [US1] Trim `docs/guides/build.md` (~110), `docs/guides/privacy-security.md` (~120, keep Recorded fields tables and online-offer statements), `docs/guides/troubleshooting.md` (~90, exit codes linked to docs/cli/README.md, recovery linked to professional.md)
- [X] T015 [P] [US1] Trim `docs/mgl/README.md` (~80), `docs/mgl/grammar.md` (~300, every keyword and mgl block kept), `docs/samples/README.md` (~40)
- [X] T016 [US1] Trim `README.md` (~80; research preview, release hold, docs list, Status markers, loopback phrases, count markers, verified session) and `CONTRIBUTING.md` (~60); rewrite `docs/README.md` as the index
- [X] T017 [US1] Run `links.py rewrite`, commit and push the merges and public pages (one or more commits, links fixed in each)

## Phase 4: User Story 2 - Nothing written is lost (P1)

**Independent test**: every move/merge is a rename; every trimmed page has a full lab copy.

- [X] T018 [US2] Verify with `git diff --name-status -M 14bfa905a..HEAD` that all 50 moves/merges are renames and that each trimmed page has `docs/lab/reference/<p>`

## Phase 5: User Story 3 - Links keep working (P1)

**Independent test**: `links.py check` reports 0 broken and 0 newly broken.

- [X] T019 [US3] Run `links.py check`; fix any broken link in the page that holds it; commit

## Phase 6: User Story 4 - Engineering can finish the switch (P2)

**Independent test**: the follow-up lists every reference of T003 and every check-string location.

- [X] T020 [US4] Write `docs/lab/process/rp186-engineering-followup.md`: references `file:line → new path` by owning file and by slot A/B, agreed product-string targets, check-string locations, before/after check results; commit and push

## Phase 7: Polish

- [X] T021 Run `out/rp186/runchecks.sh out/rp186/after.txt` and the claims_docs Python checks; record differences in `specs/rp-186-doc-layout/status.md`
- [X] T022 `links.py scope` (FR-010, FR-011: no SECURITY.md, no tracked .py added), public page count ≤ 20 and line total ≤ 3,000 (SC-001), and a scan of public pages for MG/RP ids, round names, personal paths and the two banned words
- [X] T023 Write `specs/rp-186-doc-layout/status.md` (counts, deviations, check results) and commit

## Dependencies

T001-T003 → T004 → T005 → T006 → T007-T016 (parallel, disjoint files) → T017 → T018-T019 → T020 → T021-T023.
US2 and US3 depend on US1's commits; US4 depends on the final paths.

## Parallel example

T007, T008, T009 (new pages) and T010-T015 (one file group each) are drafted in parallel subagents writing disjoint
files without committing; the lead runs T016-T017.

## Implementation strategy

MVP = Phase 2 (moves with links fixed): already shrinks the public tree. Then public pages, then verification and the
follow-up.
