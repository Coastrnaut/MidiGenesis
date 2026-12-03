# Research decisions: RP-085 (C12-R4)

## D1 Verification order
- **Decision**: identity (OpenAlex; Crossref for the LNCS DOI) → sha256 → locator read → decide → merge. Budget
  Boundary Effects reuses RP-082's verification row (identity and sha256), but its C12-R4 locator (abstract and
  Sec 1 reporting recommendations) is read again for this reason's why test.

## D2 Directness and music_domain
- **Decision**: all four measure LLM agents or LLM reasoning under bounds → `direct` if verified; `music_domain: false`.

## D3 Published versus arXiv (Illusion of Success)
- **Decision**: DOI as `work_key`, arXiv 2603.03116 in `arxiv`, both titles recorded; `limitations` says the arXiv v1
  text was read; numbers taken from the read text.

## D4 Transfer limits
- **Decision**: false-success studies support "unrecognised termination is common" (agents claim completion that
  environment state contradicts); limitation: they measure agent self-reports and benchmark grading, not a caller
  stop-reason field. Truncated Reasoning supports "partial results have measurable, budget-dependent quality".

## D5 Argument note
- **Decision**: <= 4 sentences: (1) anytime and bounded computations yield partial results whose quality should be
  measurable (Zilberstein; AnytimeReasoner; Truncated Reasoning, pending re-review); (2) LLM agents often end without
  recognising or truthfully reporting termination (Cemri et al.; AgentBench; false-success studies, pending
  re-review); (3) together: report stop reasons and partial status rather than trusting the agent; (4) concession:
  contract algorithms are an alternative, stop reasons expose but do not diagnose incompleteness, and a budget curve
  needs its cap and stopping rule stated (Budget Boundary Effects).
