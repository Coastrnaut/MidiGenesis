# Data model: MG-1118

- **Briefs fixture** `tests/fixtures/x1_census/briefs.json`: JSON `{ "briefs": [ { "brief_id", "prose", ... } x 24 ] }`, bytes identical to the paper copy; sha256 `3b1a61af473c1be0c3090b3daa37a0fc33b7ee4049acc3cdb88ad2ff5a124c72`.
- **Driver constant** `BRIEFS_SHA256` in `tests/cmake/x1_census.cmake`, equal to that value.
