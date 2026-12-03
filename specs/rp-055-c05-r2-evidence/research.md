# Research: Evidence C05-R2

No NEEDS CLARIFICATION remained; decisions record defaults.

## D1 Candidate inventory

- Decision: 2 candidates in `lit/candidates/scout-llm/C05-R2.json`: Cheng et al. "To Diff or Not to Diff?" (arXiv
  2604.27296; proposed contrary) and Diff-XYZ (arXiv 2510.12487; proposed support). No scout-contra entry targets C05-R2.
- Cheng et al. is the preprint of `doi:10.18653/v1/2026.findings-acl.1483`, already a verified contrary (round-2
  review: Table 1 p. 29679 confirmed). Decision: skip as duplicate; add `arxiv: "2604.27296"` to the existing entry.

## D2 Diff-XYZ fit

- Decision: merge as indirect if Sec 4 Tables 1-2 / Sec 5 Table 5 confirm that anchored search-replace formats are
  applied and generated more reliably than line-numbered diffs by large models; cite it only for the clause "can be
  applied and checked mechanically" and for format dependence.
- Rationale: it measures diff application, not end-to-end resolution or a whole-file baseline (its own limitation).
- Alternatives considered: exclude (would leave the P1 reason at 2 links); cite for task resolution (rejected: not
  measured).

## D3 No-direct search

- Decision: at least 6 queries over OpenAlex and Crossref, e.g. "LLM symbolic music editing", "music infilling bar
  range language model", "ABC notation edit large language model", "MIDI editing instruction language model",
  "symbolic music inpainting edit operation", "music score diff patch"; examine top 10 each; log every query; any
  plausible direct study becomes a lead-candidate screening row, not a merge.
- Rationale: umbrella rule (>= 6 queries, >= 2 sources); brief limits merges to scout candidates.

## D4 Strongest counterevidence

- Decision: Cheng et al. (line-number diffs far below whole-file output; only structure-aware units match) stays the
  conceded strongest contrary; Diff-XYZ's "format effects vanish for small models" is added as a qualifier relevant to
  local models.

## D5 Labels

- Decision: SWE-agent's matrix label "direct" is left unchanged and reported (code, not music).
