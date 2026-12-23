# Contract: bank order round trip

| Test | Pass when |
|------|-----------|
| `backlog.cap_0502.ac03_bank_select_before_program` | prints `bank_order_roundtrip_check: OK`; part A's tick-0 events are CC0 1, CC32 2, program 49; part B's are CC0 0, CC32 1, program 25; the re-export is byte-identical; roles equal; the planted `program-first` order is refused |
