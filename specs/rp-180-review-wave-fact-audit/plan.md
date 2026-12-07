# Implementation Plan: Second review wave and fact audit of the paper (RP-180)

**Branch**: research/paper (spec dir `specs/rp-180-review-wave-fact-audit`) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-180-review-wave-fact-audit/spec.md`

## Summary

Three strands over the paper, reusing the RP-179 machinery. (1) A citation-health build: the metering tool gains a
pass option (separate log and caps) and a batch lookup; a new builder looks up every register work in batches of up to
50 index ids per filter call, records retraction, type, date, citation count and locations, looks for a version of
record for each preprint, and fetches one newest-first citing page for every counted work. (2) A fact audit: five
agents each audit a disjoint slice of the manuscript against committed result files, the pinned code and the claim
files; the lead fixes or justifies every wrong statement in a fix log. (3) A second review wave: five referees with new
lenses, seeded by the citation-health data, write reports; independent verifiers write `lit/review-round16-*.json`;
the lead decides, answer agents record answers in the claim files, the lead integrates, regrades (round 2) and
rewrites manuscript 7.1 to cover both waves and the audit.

## Technical Context

**Language/Version**: Python 3.10+ standard library only, run with `python -I` (research tooling under docs/lab).
**Primary Dependencies**: OpenAlex REST API (keyed, metered), arXiv and publisher open-access PDFs; `pdftotext`.
**Storage**: JSON and Markdown under `docs/lab/paper/archive/review-wave2/`, `lit/`, `peer-review/`; downloads in gitignored
`out/rp180/`.
**Testing**: `tools/oa.py selftest` (with pass-option cases), `tools/integrate.py` 0 errors,
`tools/build_sources.py --offline`, `scripts/r6/paper/citation_integrity.py`, `tools/test_integrate_redteam.py`,
JSON validation of every new file, a coverage check that every manuscript section has fact-audit entries.
**Target Platform**: research worktree on Windows; no product build.
**Project Type**: research documentation.
**Performance Goals**: pass spend <= 0.80 USD; each referee <= 0.10; data build + lead + verifiers <= 0.30.
**Constraints**: key only as bearer header, never logged; floor 0.03 USD daily; open access only; quotes under 15 words;
results attributed to pin f30c9b8d; no product, MG or product-spec changes; no paid model calls; no T10 terms; no
attribution lines; 20 claims x 4 reasons kept.
**Scale/Scope**: 665 register works (645 with an identifier, 611 with an index id), 310 counted works, 2421 manuscript
lines in 5 audit slices, 5 referees x 8 claims.

## Constitution Check

- Offline default / no silent network use: product untouched; the research tool makes only owner-approved OpenAlex,
  arXiv and publisher OA requests, each logged. PASS.
- Credentials: key read at call time, header only; logs carry cost and remaining budget only. PASS.
- Primary literature, provenance, no fabricated evidence: links count only after independent round-16 verification;
  fact verdicts name file+field, file+line at the pin, or claim-file locator. PASS.
- No copied works: quotes under 15 words; PDFs in gitignored out/. PASS.
- MIT license, no artist imitation: not affected. PASS.
- Spec Kit workflow: all eight steps for RP-180. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-180-review-wave-fact-audit/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/ (oa-tool-v2.md, citation-health.md, fact-audit.md, review-round16.md)
├── checklists/ (requirements.md, review.md)
├── tasks.md
└── status.md
```

### Outputs

```text
docs/lab/paper/tools/oa.py                       + --pass review2, batch command, health fields
docs/lab/paper/tools/citation_health.py          builder (new)
docs/lab/paper/archive/review-wave2/
├── oa-calls.jsonl                               pass log
├── citation-health.json | .md                   US1
├── BRIEF-fact-audit.md, fact-audit-<slice>.json US2 (5 slices)
├── fact-fixes.md                                lead fix log
├── BRIEF-referee.md, <lens>.md|json             US3 (cc, pl, rse, law, daw)
└── objections.md                                second-wave objections with answers
docs/lab/paper/evidence/literature/review-round16-<lens>.json    verifier verdicts
docs/lab/paper/evidence/literature/CXX.json                      links, contrary entries, answers
docs/lab/paper/archive/review-wave1/claim-strength.md     + Round 2 (RP-180) section
docs/lab/paper/manuscript.md                     fixes, reference updates, rewritten 7.1
```

**Structure Decision**: extend the RP-179 tool and briefs; the only new code is the batch lookup and the builder.

## Phases

1. Setup: oa.py pass option + batch + selftest; builder; briefs (fact audit, referee, verifier reuse, answer reuse).
2. Data (lead): citation-health build and report.
3. Parallel: 5 fact-audit agents (disjoint slices) and 5 referee agents (disjoint output files) at once.
4. Lead: apply fact fixes and reference updates; verifiers (round 16); lead decisions; answer agents per claim group.
5. Integrate: integrate.py, build_sources --offline, citation integrity; round-2 grades; manuscript 7.1.
6. Close: ledger, status, tasks, converge, commit and push.

## Complexity Tracking

None.
