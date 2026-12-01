# Research: MG-455 Proposal detail

Sources: S813 (new, Turpin et al., NeurIPS 2023), S310 (Amershi et al., registered: G11 make clear why the system did
what it did), section 6 of the AutoCreator ("do not expose purported private reasoning; show concise rationale,
structured output and tool actions").

## Decision: show the result's stated summary, labelled as such, never as reasoning
- Rationale: S813 shows that chain-of-thought explanations can systematically misrepresent why a model produced its
  answer; presenting a stated summary as the model's reasoning would overclaim. The summary is shown as the result's own
  statement with a disclaimer, beside the evidence that matters (exact changes, measures, provenance).
- Alternatives: hide all model text (rejected: loses useful findings); show transcripts (rejected: optional encrypted
  transcripts are a separate, off-by-default feature and are not structured output).

## Decision: provenance from stored records only
- Rationale: the candidate record already holds role, profile, model label and mock flag; audit rows hold attempts;
  everything is hash-verified, so the detail is real provenance rather than reconstruction.
