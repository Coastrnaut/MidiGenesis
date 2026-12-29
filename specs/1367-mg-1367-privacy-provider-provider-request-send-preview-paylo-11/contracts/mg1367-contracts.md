# Contracts: MG-1367

## Egress events (in-process; moved to MG-4764, not built here)
`mg::qt::egressEvents()` returns a snapshot {events, dropped}. Each network object gives exactly one open and one end
event, both before `guardedPostJson` returns. A request refused before a network object exists gives none.

## Key-check audit
Every `AiAccountService::testKey` call appends one KeyCheckEntry. With an attached AuditStore and retention > 0 it is
saved as session "key-check-<yyyymmddThhmmsszzzZ>" (zzz: milliseconds); with retention 0, `saved` is false and nothing is written.

## Timing terms
`findTimingTerms(req)` → list of TimingMatch; empty means the request carries no timing text.

## Test names
backlog.cap_0081.ac01_capture_network_traffic_during_offli, ac02_keep_timing_allowance_out_request,
ac03_record_consent_entry_failed_key_chec, ac04_record_egress_connection_event (moved to MG-4764),
ac05_record_sampling_parameter_local_runt (alias of ai.call_identity's program).
