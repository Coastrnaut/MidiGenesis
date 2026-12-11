# Data model: MG-1098

## SignoffRecord (tools/release/templates/signoff.json)
- `schema` "mg.signoff/1"; `role` pm | qa | research; `area` (checklist id); `kind` review_signoff | research_signoff;
  `candidate` 40-hex; `verdict` approve | decline; `words` (verbatim); `time` (ISO-8601 with offset).
- Rules: research_signoff only with role research; decline gives `blocker` with the words as reason.

## OwnerMergeAuthorization
- MG-1051 `owner_authorization` record: action merge, candidate, decision reference (owner's words and time).

## ProtocolHandoff (protocol_handoff.json)
- `schema` "mg.protocol_handoff/1"; `candidate`; `binaries[]` {name, path, sha256}; `commands[]` {name, argv
  template}; `readiness[]` {check, status}; no other top-level keys.
- Forbidden key fragments (case-insensitive): result, outcome, score, response, transcript, tokens, cost, spend, usd.

## ReadinessRecord (.autonomy/evidence/MG-1098/<sha>/readiness.txt)
- candidate; per area: status and bound record files; `decision` (from evaluation); `reopen` list (areas with stale
  records and the SHA they were bound to); last line `final readiness: decision=<d> sha=<sha>`.

## Expected (tests/governance/r8/final_readiness/expected.tsv)
- set, mode, expected_area_status or expected_exit, reason fragment (hand-written).
