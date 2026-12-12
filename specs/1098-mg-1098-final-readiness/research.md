# Research: MG-1098

- R1 Kinds for drift and lineage. Decision: lineage verify = authority `trace_report`; integration review log rides in
  the integration `gate_manifest` record. Rationale: checklist v1 kinds; adding kinds changes MG-1051 data.
  Alternative: new kinds `drift_review`/`lineage_verify` (deferred to a later checklist version through MG-1051's owner).
- R2 Pin. Decision: MG-1002's review file `pin`; the base is main at the candidate's merge base. Missing pin: the
  review refuses (exit 2) and the row is `not_run`.
- R3 Signoff roles. Decision: review_signoff from pm/qa/research per area needing it; research_signoff by research
  only; owner signs only the merge authorization (MG-1051 `owner_authorization`).
- R4 Handoff content check. Decision: parse the JSON package and refuse any key (at any depth) whose lower-case name
  contains result, outcome, score, response, transcript, tokens, cost, spend or usd; values are not matched so command
  names stay allowed. Alternative: line grep (rejected: false positives on command names).
- R5 No outbound. Decision: the handoff only hashes local files and copies readiness lines; the planted test runs it
  under `mg_repo_check offline-probe watch` to prove zero connections.
