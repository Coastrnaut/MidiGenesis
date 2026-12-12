# One MG-1155 amendment for the dispatch-record fields (2026-12-11)

## Decision

- codex-wave-009:480 (b, amendment to MG-1155) and R-IDEA-20900 (receipt-v1: b:new) ask for the same thing.
  Both now go to **b:MG-1155 (amendment)**.
- R-IDEA-20900 is recorded as a **duplicate of codex-wave-009:480**. There is one amendment, owned by
  codex-wave-009:480.
- R-IDEA-20900's source: C11.json@feb9b2842:1767-1771 (RP-180 rse-07). The response ends with "Engineering task: add
  the fields to the dispatch record". The finding names the missing fields: sampling parameters, the local weights
  checksum and the LM Studio/llama.cpp runtime version.
- R-IDEA-22063 (review-round16-rse.json, not C11) asks for the same values at the same stage. Its observable is
  "Dispatch record carries temperature/top_p/top_k or provider-default, weights checksum and runtime version". It
  joins the same amendment. The lead's newer-items check had already pointed it to codex-wave-009:480.

## MG-1155 today (origin/main ledger, pending)

- Scope: "Generic fingerprint of offered schema/settings per provider/model; unsupported route refused."
- Acceptance: "changed model metadata changes the fingerprint; unsupported tool setting refused before send; spy = 0".
- Spec (specs/1155-mg-1155-provider-capability-fingerprint, US1): the fingerprint hashes what was offered and accepted.
  That covers model id, limits, supported settings and the tool schema set. The spec does not record the values a call
  actually used.
- MG-677 (pass) already records the runtime name, weight format and quantisation for local models. It does not record
  the runtime version, a weights checksum or the resolved sampler values.

## Amendment text (1-2 lines)

> MG-1155 also persists, per provider call, the resolved sampler values (temperature, top_p, top_k, seed, each with
> "requested", "provider default" or "unavailable"), the local weights sha256 and the runtime name and version, in the
> dispatch/audit record beside the capability fingerprint.

## Shared acceptance (for the one amendment)

1. A historical attempt can be retrieved after the defaults have changed. Record a mock call, then change the provider
   default sampler values and the runtime version. Reading the stored attempt must return the values that were in force
   when the call was made, not the current defaults.
2. Each field is checked one by one:
   - the resolved temperature, top_p, top_k and seed (and which of them came from provider defaults);
   - the weights sha256, compared with the sha256 of the planted weights file;
   - the runtime name and version.
   A planted change to any one field shows up in that field alone.
3. A value that is not available is marked explicitly as "unavailable" with a reason. Examples: a cloud provider
   exposes no weights; a server reports no runtime version. The field is never omitted, left empty or filled with a
   current default.
4. The values are recorded before any send, through the mock provider only. No credentials and no prompt text appear
   in the record (MG-677's export rules), and the spy count is 0.

## C11 dispatch-fingerprint rows (Codex 11.7.93 item 3)

- C11-sourced rows in receipt-v1.tsv and receipt-v1b.tsv (source C11.json, redteam-C11, review-*-C11):
  - R-IDEA-20900 is the only one that still carries a child b. It asks for the same persisted values at the same stage
    (the dispatch record, per call), so it shares the destination (duplicate, above).
  - The other C11 rows whose prior verdict pointed at MG-1155 were re-read as r:RP-252 records with no child. They need
    no destination:
    - R-IDEA-20903
    - R-IDEA-21804
    - R-IDEA-22629
    - R-IDEA-23824
- **R-IDEA-22627** (review-round7-C11) differs. It asks for per-call wall time, which is a duration and not a
  configuration value. MG-677 (pass) already records it as `millis` (tests/ai/audit/export.golden.jsonl:1-8). Its
  destination is a(i) MG-677, not MG-1155. See child-b-older-items.tsv.
- **R-IDEA-21959** (review-round15-agents, not C11) also differs. It asks for a run-time guard: compare the served model
  id with the requested id and stop sending on a mismatch. That is a refusal at send/response time, not a persisted
  value. It stays a separate b:MG-1155 clause, beside MG-1155's existing "Sends for that run stop with the reason
  capability changed" rule. It is not part of this amendment.
