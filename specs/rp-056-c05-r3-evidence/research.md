# Research: Evidence C05-R3

No NEEDS CLARIFICATION remained; decisions record defaults.

## D1 Candidate inventory

- `lit/candidates/scout-hci/C05-R3.json`: links Ferdowsi et al. CHI 2024 (arXiv 2306.09541, indirect), Cococo CHI
  2020 (author copy `louie2020-chi-cococo-authorcopy.pdf`, optional); contrary EvalGen UIST 2024 (arXiv 2404.12272).
- `lit/candidates/scout-contra/C05.json`: tau-bench (arXiv 2406.12045), target C05-R3, proposed contrary.
- All four cached files exist in `docs/pdf/` (checked 2026-12-03).

## D2 Ferdowsi et al.

- Decision: merge as indirect if Sec 5.1-5.2 confirm that wrong acceptances and rejections occurred only without live
  runtime values; keep "human validation; small N; reliance difference not significant".
- Rationale: different method (lab study, objective correctness coding) justifies a fourth link.

## D3 Cococo

- Decision: exclude for C05-R3 (preference-based keep/discard, not invalidity rejection); decision for C05-R4 is
  separate (RP-057).

## D4 Contrary entries

- Decision: EvalGen (criteria drift: validators reject only what their criteria capture) is the strongest contrary for
  the reason as stated; tau-bench (under 50% task success, pass^8 below 25% in retail) is merged and conceded as scope:
  validation bounds damage, not success or repeatability.
- Alternatives considered: tau-bench as strongest (rejected: it does not contradict rejection of invalid proposals).

## D5 No-direct search

- Decision: at least 6 queries over OpenAlex and Crossref: "LLM generated ABC notation syntax validity", "symbolic
  music generation constraint checking language model", "MIDI validity check LLM output", "music notation grammar
  constrained decoding", "music generation rule-based verifier feedback LLM", "self-correction symbolic music LLM";
  hits logged; any direct study becomes a lead-candidate row.

## D6 Labels

- Decision: SWE-agent and Self-Debug keep their matrix label "direct"; discrepancy reported to the lead.
