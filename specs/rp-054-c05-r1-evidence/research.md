# Research: Evidence C05-R1

No NEEDS CLARIFICATION remained in the Technical Context; decisions below record the defaults used.

## D1 Candidate inventory

- Decision: 3 candidates: CSyMR (`doi:10.1145/3805712.3809923`, arXiv 2601.11556, scout-hci, proposed direct),
  Ferdowsi et al. (`doi:10.1145/3613904.3642495`, arXiv 2306.09541, scout-hci, proposed indirect), ToolBeHonest
  (`doi:10.18653/v1/2024.emnlp-main.637`, scout-contra, proposed contrary for C05-R1).
- Rationale: these are all candidate records naming C05-R1 in `lit/candidates/scout-*/`.
- Alternatives considered: re-searching from scratch (rejected: the scouts already searched; the brief asks to merge
  their candidates).

## D2 Verification method

- Decision: identity via OpenAlex work lookup (bearer key) or Crossref `works/DOI`; sha256 recomputed over
  `docs/pdf/<cache_file>` and compared with `cache_sha256`; locator read in a `pdftotext -layout` extraction written to
  the scratch folder.
- Rationale: matches the brief and the round-2 reviewers' method.
- Alternatives considered: trusting scout hashes (rejected: the brief requires the worker's own check).
- Note: all three cached files exist in `docs/pdf/` (checked 2026-12-03); CSyMR has no copy in
  `out/paper-cache`, which is not needed for the check.

## D3 Directness

- Decision: CSyMR is direct (symbolic-score reasoning with music21 tools versus without); Ferdowsi and ToolBeHonest are
  not music. Counted links keep their matrix labels (CRITIC "direct" is a code/QA study: discrepancy reported).
- Rationale: umbrella clarification "direct = mechanism tested on symbolic music or LLM music generation".

## D4 Ferdowsi for C05-R1

- Decision: exclude for C05-R1 (grounds a human's judgement, not the model's reasoning); screened under C05-R3.
- Alternatives considered: include as indirect (rejected: fails the "why" test for model-side grounding).

## D5 Strongest counterevidence

- Decision: ToolBeHonest (models still hallucinate tool use and solvability; open-weight models score far lower) joins
  ReAct's search-error mode; the note concedes that tools add failure modes and that local models need per-model
  measurement, and cites CSyMR's own category where the tool agent was worse.
- Rationale: it bears on the mechanism, not only on scope.

## D6 Reason wording

- Decision: no `revised_text` change; append a `wording_log` proposal to drop or soften "not yet for note inspection"
  pending re-review of CSyMR.
