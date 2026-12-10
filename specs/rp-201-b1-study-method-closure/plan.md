# Implementation Plan: B1 study-method closure (CR-15) (RP-201)

**Branch**: `research/paper` (worktree, no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-201-b1-study-method-closure/spec.md`

## Summary

Item 2 (ST re-run of d*) is done now: a new standard-library script computes d*, d and the cap-stop shares exactly for
the 120 b103 scenarios by numerical integration of the bivariate normal, checks the b113 lemma, the G1-row bound and
the 0.005 literal of design v6.5 §25, and reports b103's Monte Carlo standard error per row (2-D integration of the
joint arm outcome). A closure table records the five items with receipt hashes; items 1, 3, 4, 5 stay OPEN on
MG-1152, MG-1147, RP-190 (H1) and RP-191. Handoffs go to the lead (items 1, 3) and to RP-190 (the literal).

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I` (research measuring script, docs/lab)
**Primary Dependencies**: standard library only (hashlib, math, os; Phi via math.erf); reads `agents-1210b/b103/dstar_r12_output.txt` as data
**Storage**: `docs/lab/research-review-audit/rp-201/` (script, output, report, closure table)
**Testing**: script self-checks (row count 120; lemma on every row; integration accuracy check against closed forms at
and Owen's identity Phi2(0,0;rho) = 1/4 + asin(rho)/(2 pi)); quickstart.md
**Target Platform**: Windows 11 research worktree
**Project Type**: research statistics check and closure record
**Performance Goals**: script finishes in under 5 minutes on one core
**Constraints**: no import or copy of b103/b98/b113 code; outcome-blind; no builds, binaries, sends; no edits to design
v6.x, b103, b113 or frozen files; the writer records no PASS on its own work
**Scale/Scope**: 120 scenarios; 5 closure items

## Constitution Check

- I-IV: no product code, build or MIDI change. PASS
- V (evidence-backed): ST output file hashed; every closure needs a committed receipt and a non-writer review. PASS
- VI (no unsupported claims): exact values with stated integration error; MC error of b103 reported, not hidden. PASS
- VII: no secrets, no run output, MIT untouched. PASS
- Python rule: research measuring script under docs/lab (research section of CLAUDE.md), not product tooling; run with
  `python -I`. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-201-b1-study-method-closure/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/st-output.md        # ST output and closure table contract
├── handoff-engineering.md        # MG-1152, MG-1147 deliverables
├── handoff-rp190.md              # ST finding on the 0.005 literal
├── checklists/
└── tasks.md
```

### Research deliverables

```text
docs/lab/research-review-audit/rp-201/
├── st_dstar_exact.py             # ST re-run (new code)
├── st_dstar_exact_output.txt     # its output
├── st-dstar-rerun.md             # ST report
└── b1-closure.md                 # five-item closure table
```

## Complexity Tracking

No violations.
