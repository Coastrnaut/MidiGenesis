# Research: Evidence C05-R4

No NEEDS CLARIFICATION remained; decisions record defaults.

## D1 Candidate inventory

`lit/candidates/scout-hci/C05-R4.json` (all cached in `docs/pdf/`, checked 2026-12-03):
- AI Chains, Wu et al. CHI 2022 (arXiv 2110.01691), proposed direct;
- AGDebugger, Epperson et al. CHI 2025 (arXiv 2503.02068), proposed indirect;
- Cococo, Louie et al. CHI 2020 (author copy), proposed direct (music);
- HaLLMark, CHI 2024 (arXiv 2311.13057), optional/weak.
No scout-contra entry targets C05-R4.

## D2 Cococo

- Decision: merge as direct if p7-8 confirm that novices generating one voice or chunk at a time could tell which part
  caused a discordant passage; `entailment` states the analogy (separately inspectable generation steps, not stored
  traces); limitation: qualitative, 21 novices.
- Rationale: the only music-domain evidence for attribution by inspection.
- Check: the author copy's source URL is an author or institutional page (lawful OA); otherwise drop.

## D3 AI Chains

- Decision: merge as indirect (text tasks), logging the label correction; method differs from the counted log
  studies (controlled within-subject user study, Wilcoxon tests).

## D4 AGDebugger

- Decision: merge into `contrary` with bearing "trace inspection helps localize but stays laborious; only 2 of 8
  steered to the exact answer"; not a supporting link (method overlaps AI Chains, no control condition).

## D5 HaLLMark

- Decision: exclude (authorship provenance, not failure attribution).

## D6 Strongest counterevidence

- Decision: Who&When step-level accuracy stays the conceded strongest; AGDebugger adds that human inspection is costly.
