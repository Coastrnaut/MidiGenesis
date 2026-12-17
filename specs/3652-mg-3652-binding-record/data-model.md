# Data model: MG-3652

`mg.binding/1`: schema; chart {path, sha256}; midi {path, sha256}; verdict {sha256, outcome}; rules_stamp; rule_hashes
(object with constants_sha256, 64 hex); build {id, reader_sha256}; coverage {path, sha256} | null; trace {path, sha256} |
null; credit_label (none | strict | first_pass | grandfathered | lead_hook_replaced | prototype); drop_sha (40 hex, for
prototype; else null); written (UTC, YYYY-MM-DDTHH:MM:SSZ).
