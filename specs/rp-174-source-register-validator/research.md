# Research: RP-174

## R1 Layout: JSON Lines versus one file per entry

- Decision: one file per entry below `docs/lab/engineering/research/register/` (header.json, excluded.json, sources/S<id>.json, feature-map/MG-<id>.json; LF; indent 2). Full comparison in the spec document.
- Initial expectation before the replay was JSON Lines (fewer reader changes). The replay reversed it: per-entry files remove 110 of 117 conflicts and leave 1 clean merge with a new error; the 7 remaining conflicts are add/add collisions on the same new id or feature key, which surface at merge time. JSON Lines with union removes all 117 textual conflicts but leaves 20 clean merges with silent duplicates (duplicate id 9, duplicate feature 10, duplicate DOI 1), and merges field edits of the same entry badly (whole-line duplicates). Reader impact is equal through the shim; per-entry diffs are readable; LF pinning is cosmetic for JSON files but mandatory for union-merged lines.
- Alternatives: JSON Lines with union (rejected above); JSON Lines without union (rejected: 117 of 117 still conflict, arm S2); pretty JSON with union (rejected: union breaks array commas, the reason given by engineering).

## R2 Simulating the new layout on history

- Decision: synthetic single-file trees for base and both parents, merged with `git --attr-source=<base tree> merge-tree --write-tree --merge-base=<base tree> <ours> <theirs>`; `.gitattributes` inside the synthetic trees sets `merge=union`.
- Rationale: merge-tree reads attributes from `--attr-source` (verified on a toy tree: without it the union attribute is ignored and the merge conflicts). Using trees avoids building synthetic commit history.
- Limitation: for merges with several merge bases the first base is used instead of ort's virtual base; the control arm (legacy layout) measures the effect.
- Object hygiene: loose objects are written in Python into `out/eng-support/rp174/objects` (`GIT_OBJECT_DIRECTORY`, repository objects as alternates); one process per blob was too slow (about 1 minute per merge, measured).

## R3 DOI and arXiv normalization

- Decision: DOI lowercased, trimmed, prefixes `https://doi.org/`, `http://doi.org/`, `https://dx.doi.org/`, `http://dx.doi.org/`, `doi:` stripped, trailing dot removed; values `none`, `n/a`, empty ignored; only values starting `10.` count. arXiv id from `arxiv.org/abs|pdf/<id>`, `10.48550/arXiv.<id>` or `arXiv:<id>` in doi, url, venue or verified_via; version suffix `vN` removed; old-style `archive/NNNNNNN` ids supported.
- Rationale: DOIs are case-insensitive by the DOI handbook; arXiv versions are the same work.

## R4 Same-URL rule

- Decision: no URL rule. On the current register 85 pairs share a URL (living documents cited once per claim, e.g. WCAG 2.2 in S335, S388, S410); they are legitimate.
