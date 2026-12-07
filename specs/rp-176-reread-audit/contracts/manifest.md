# Contract: audit manifest

File `docs/lab/paper/archive/reread-audit/manifest.json`, UTF-8 JSON object, written by the lead only.

- Key `_pin` (object, required before readers start): `commit` (40-hex research-paper commit), `register_sha256`
  (64-hex digest of docs/lab/paper/evidence-register.json at that commit), `counted_links` (int, 373 at writing),
  `built` (YYYY-MM-DD), `refetched` (array of {claim, work_key, old_sha256, new_sha256, source_url, date}; empty when
  no hash failed). After a re-fetch the entry's `sha256` holds the new verified digest.
- Keys `C01`..`C20` (all 20 required): arrays of objects with exactly the fields `reason`, `work_key`, `title`,
  `authors`, `year`, `pdf`, `pdf_exists`, `sha256`, `sha_ok`.
- Keys starting with `_` are metadata and are ignored by coverage.
- The lead's existing file (written 2026-12-04 without `_pin`) already has the claim arrays in this shape; T001 adds
  `_pin`.
- Invariant: the multiset of (claim, reason, lower(work_key)) equals the counted links of the register at the pin;
  `sum(len(Cxx)) == _pin.counted_links`.
