# Research: MG-1455
- Decision: compute the bar when the result is checked and store it. Rationale: the quarantined draft is not stored (only codes and paths), so a later reader cannot find the bar; storing it keeps the inbox a pure reader. Alternative: store the draft (rejected: model text in the record).
- Decision: optional fields in schema /1. Rationale: readers ignore unknown fields (`result_summaries.cpp` reads `code` only); old records stay valid. Alternative: /2 schema (needless migration).
- Decision: a separate entry type. Rationale: the type system keeps diagnostics out of `decide`. Alternative: an `InboxItem` kind (approve paths would need guards everywhere).
