# MG-1155 GEN census comparison (FR-011, tasks T012)

Open, not run yet (2026-12-31). MG-1145 has landed: its census is `real_validation gen-census`, and its tests are
tests/qt/gen/. This file said "pending: MG-1145 not on base" until then.

The two features met in the merge f79b25fc9d. Its first parent 0bf826ceda has the census without this feature; the merge has
both. So the comparison is:

1. Build `real_validation` at 0bf826ceda and at f79b25fc9d (two build trees; no key, nothing is sent by this command).
2. Run `real_validation gen-census --tool-subset gen-t --out census.json` with each.
3. Compare the `census_sha256` of the two files, and the files without the line of `binary_sha256`, which always differs.

Equal: this feature leaves the census as it was (FR-006, FR-011). Different: look first at what else that merge brought in,
because it joined a whole group of features. Write both hashes and the log path here.
