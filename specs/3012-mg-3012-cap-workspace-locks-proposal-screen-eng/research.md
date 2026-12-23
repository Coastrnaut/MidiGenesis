# Research: MG-3012

## R1 One list of checks
- Decision: factor reserve's checks into `CandidateStore::check` (const) and call it from reserve; the flow's applyCheck
  mirrors apply's prefix (person_only, reload, unknown, legacy, orphan, chart patch recheck) and then calls check.
- Rationale: FR-004 (same codes, same order); a drift between the two would show a wrong reason.
- Alternatives: a dry-run apply that reserves then releases (rejected: it changes state, even briefly, and could race).

## R2 Reason text
- Decision: the refusal's message (already plain words ending "; nothing was changed").

## R3 Split
- The studio proposal window showing the answer beside Apply: studio GUI follow-up (slot 8).
