# Contract: redteam-C03.json

The record is the brief's schema (see [data-model.md](../data-model.md)). Consumers: the C03 argument feature (RP-120)
must answer every `reasons[].audit` finding and `must_answer`.

Invariants:
- `claim == "C03"`, `rp == "RP-140"`.
- `preregistered_queries.R1..R4` each has >= 8 entries and equals the spec's lists.
- Every `evidence[].quote` has fewer than 15 words; every non-null `pdf_path` exists and its sha256 equals
  `cache_sha256`.
- `verdict` in {stands, narrow, concede, drop}.
- File: UTF-8, LF, `json.dump(..., indent=1, ensure_ascii=False)`.
