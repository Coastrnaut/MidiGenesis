# Implementation Plan: Evidence C10-R3 (default-deny destinations and data-flow policies)

**Branch**: `research/paper` (Spec Kit dir `rp-076-c10-r3-evidence`; ledger RP-076) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-076-c10-r3-evidence/spec.md`

## Summary

Verify the five scout-sys candidates for C10-R3 (three supporting: Silent Egress EIT 2026, AgentDojo NeurIPS 2024 D&B,
IsolateGPT NDSS 2025; two contrary: EchoLeak AAAI Symposium Series 2025, IFC limits arXiv 2611.10395) independently,
correct AgentDojo's mismatched scout author list from the resolved record, merge those that pass (revision 3,
`merged_from: scout-sys`, `music_domain`), class each link by mechanism (destination allowlist, tool/capability
allowlist, data-flow/isolation policy), and rewrite the C10-R3 `argument_note`. The note can now cite one measured
destination allowlist (Silent Egress, single-model ablation, with its bypass caveats) and concedes EchoLeak's relay
bypass. No `no_direct_search` (Progent is a counted direct link). Research only; waits for "proceed".

## Technical Context

**Language/Version**: none to build. Python 3 stdlib (`python -I`) one-off edits, scripts in `.../scratchpad/sk-c10/`.

**Primary Dependencies**: OpenAlex (bearer key from file, never printed); Crossref; arXiv records; `pdftotext`.

**Storage**: `docs/lab/paper/evidence/literature/C10.json` (reason C10-R3 object only), `lit/search-log-C10.jsonl`,
`lit/screening-C10.csv`. PDFs in `docs/pdf/`; all five present with matching sha256 (research R1).

**Testing**: JSON parses; sha256 recomputed equals recorded; note 4 sentences or fewer; one screening row per
candidate; other reasons unchanged; AgentDojo identity fields match the arXiv record;
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected.

**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch
research/paper; the shared checkout was used before the owner's 2026-12-03 worktree rule).

**Project Type**: research evidence record.

**Performance Goals**: shares the C10 budget of 60 OpenAlex calls; no arXiv fetches expected; any fetch at least 3 s apart, 60 s wait on HTTP 429.

**Constraints**: lawful open access; quotes under 15 words; writes limited to the three lit files; no
`.specify/feature.json`; re-read `lit/C10.json` before editing (other C10 features edit sibling reasons).

**Scale/Scope**: 5 candidates; 1 reason; 1 argument note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no product build (doc/research-only rule) |
| II Offline core / VII privacy | PASS: outbound only to scholarly registries; key only as a header; no personal data |
| V Evidence-backed delivery | PASS (adapted): identity, hash and locator verified by this worker; merged entries not counted until re-review |
| VI Honest claims | PASS: tool-call vs destination allowlists distinguished; single-model ablation and relay bypass conceded |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Research lead boundary | PASS: no src/, CMake, presets, tests, MG IDs |

Post-design re-check (after Phase 1): PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-076-c10-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c10-r3-merge.md
├── checklists/requirements.md, checklists/evidence.md
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C10.json              reason C10-R3: links[], contrary[], argument_note(+revision)
docs/lab/paper/evidence/literature/search-log-C10.jsonl  appended lines tagged RP-076
docs/lab/paper/evidence/literature/screening-C10.csv     appended rows
docs/pdf/                                cached PDFs (read only)
docs/lab/paper/evidence/literature/candidates/scout-sys/C10-R3.json   input (read only)
```

**Structure Decision**: reuse the worker-brief schema and `specs/rp-001-evidence-round2/contracts/reason-evidence.md`,
adding `revision`, `merged_from`, `music_domain` and a `verification` block.

## Complexity Tracking

None.
