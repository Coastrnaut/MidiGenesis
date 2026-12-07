# Implementation Plan: Evidence C20-R4 (code, documented settings and derivation trails let outsiders inspect results)

**Branch**: `research/paper` (Spec Kit dir `rp-117-c20-r4-evidence`; ledger RP-117) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-117-c20-r4-evidence/spec.md`

## Summary

C20-R4 has 3 counted links (Pineau direct; Raji, Raff indirect), none from music. Verify the four scout-repro
candidates (Urbano et al. 2013 survey; Six et al. 2018 replication; annotated-score corpus infrastructure, Sci Data
2025; Gesture Following documentation case, CMJ 2012). Merge Six et al. as direct if verified; merge the survey,
infrastructure and case papers as indirect only where their locators give observed facts or reasoned analysis
(opinion-only dropped), relabelling the corpus paper from the scout's "direct". Rewrite the note (revision 3),
keeping Raff's code-release concession and adding Six et al.'s "values differed despite reimplementation" limit.
Research only; implementation waits for "proceed".

## Technical Context

**Language/Version**: none to build; Python 3 stdlib (`python -I`); scratch in `.../scratchpad/sk-c20/`.

**Primary Dependencies**: OpenAlex (bearer key, per-page at most 10); Crossref for the four DOIs; `pdftotext`.

**Storage**: `lit/C20.json` (C20-R4 object only), `lit/search-log-C20.jsonl`, `lit/screening-C20.csv`; PDFs in
`docs/pdf/` (all four present; Urbano and CMJ are institutional-repository author copies whose source URLs are kept);
audit table `verification.md` (at implement).

**Testing**: JSON parses; sha256 match; note at most 4 sentences; one screening row per candidate; no direct label
without a test; other reasons unchanged; governance/docs ctest subset unaffected.

**Target Platform**: the research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper; refreshed 2026-12-03).

**Project Type**: research evidence record.

**Performance Goals**: at most 15 registry calls.

**Constraints**: open access only (author copies from institutional repositories qualify); quotes under 15 words;
writes limited to three lit files and this directory; `.specify/feature.json` persist skipped; edits serialized with
RP-114..RP-116 (re-read `lit/C20.json` before each write and change only the C20-R4 object); the stale ledger baseline is reported, not edited.

**Scale/Scope**: 4 candidates; 1 reason; 1 note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: research-only |
| II Offline core / VII privacy | PASS: scholarly registries only; key as header |
| V Evidence-backed delivery | PASS (adapted): verified by this worker; merged not counted until re-review |
| VI Honest claims | PASS: descriptions are not labelled as tests; opinion-only dropped; code-release null result kept |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes |
| Research lead boundary | PASS |

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-117-c20-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c20-r4-merge.md
├── checklists/requirements.md, checklists/evidence.md
├── verification.md      (created at implement)
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C20.json              reason C20-R4: links[], argument_note(+revision)
docs/lab/paper/evidence/literature/search-log-C20.jsonl  identity lookups tagged RP-117
docs/lab/paper/evidence/literature/screening-C20.csv     rows with reason "RP-117: ..."
docs/lab/paper/evidence/literature/candidates/scout-repro/C20-R4.json   input (read only)
```

**Structure Decision**: umbrella contract plus `revision`, `merged_from`, `music_domain`, `verification`.

## Complexity Tracking

None.
