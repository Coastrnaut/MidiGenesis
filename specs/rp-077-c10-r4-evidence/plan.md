# Implementation Plan: Evidence C10-R4 (sensitive transcripts and opt-in retention)

**Branch**: `research/paper` (Spec Kit dir `rp-077-c10-r4-evidence`; ledger RP-077) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-077-c10-r4-evidence/spec.md`

## Summary

Verify the three scout-sys candidates for C10-R4 (agent-memory extraction, ACL 2025; platform privacy-control
walkthrough, CHI 2026; arXiv 2610.41045 mental-health exposure) independently, merge those that pass (revision 3,
`merged_from: scout-sys`, `music_domain`), state in each `entailment` which clause of the reason it supports, and
rewrite the C10-R4 `argument_note`. The note adds the first support for "a retained store is itself exposed" and
"platforms retain by default", keeps the Presidio and self-report caveats, and concedes that no work evaluates opt-in
local stores and that retention does not limit what users send. `revised_text` unchanged. No `no_direct_search` (Tran et
al. is a counted direct link). Research only; waits for "proceed".

## Technical Context

**Language/Version**: none to build. Python 3 stdlib (`python -I`) one-off edits, scripts in `.../scratchpad/sk-c10/`.

**Primary Dependencies**: OpenAlex (bearer key from file, never printed); Crossref; arXiv records; `pdftotext`.

**Storage**: `docs/lab/paper/evidence/literature/C10.json` (reason C10-R4 object only), `lit/search-log-C10.jsonl`,
`lit/screening-C10.csv`. PDFs in `docs/pdf/`; all three present with matching sha256 (research R1).

**Testing**: JSON parses; sha256 recomputed equals recorded; note 4 sentences or fewer; one screening row per
candidate; other reasons unchanged; arXiv 2610.41045 identity/cache fields identical in C10-R2 and C10-R4;
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected.

**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch
research/paper; the shared checkout was used before the owner's 2026-12-03 worktree rule).

**Project Type**: research evidence record.

**Performance Goals**: shares the C10 budget of 60 OpenAlex calls; no arXiv fetches expected; any fetch at least 3 s apart, 60 s wait on HTTP 429.

**Constraints**: lawful open access; quotes under 15 words; writes limited to the three lit files; no
`.specify/feature.json`; re-read `lit/C10.json` before editing (other C10 features edit sibling reasons).

**Scale/Scope**: 3 candidates; 1 reason; 1 argument note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no product build (doc/research-only rule) |
| II Offline core / VII privacy | PASS: outbound only to scholarly registries; key only as a header; no personal data |
| V Evidence-backed delivery | PASS (adapted): identity, hash and locator verified by this worker; merged entries not counted until re-review |
| VI Honest claims | PASS: each link cited only for its clause; transfer limits and the untested opt-in store conceded |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Research lead boundary | PASS: no src/, CMake, presets, tests, MG IDs |

Post-design re-check (after Phase 1): PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-077-c10-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c10-r4-merge.md
├── checklists/requirements.md, checklists/evidence.md
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C10.json              reason C10-R4: links[], contrary[], argument_note(+revision)
docs/lab/paper/evidence/literature/search-log-C10.jsonl  appended lines tagged RP-077
docs/lab/paper/evidence/literature/screening-C10.csv     appended rows
docs/pdf/                                cached PDFs (read only)
docs/lab/paper/evidence/literature/candidates/scout-sys/C10-R4.json   input (read only)
```

**Structure Decision**: reuse the worker-brief schema and `specs/rp-001-evidence-round2/contracts/reason-evidence.md`,
adding `revision`, `merged_from`, `music_domain` and a `verification` block.

## Complexity Tracking

None.
