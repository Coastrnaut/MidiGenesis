# c-subtypes-inferred.tsv: re-derivation check (Codex 11.7.77 item 5)

Written 2026-12-11 (EST) by a research agent. Doc-only, nothing committed.

**Inputs:**
- `merged/c-subtypes.tsv` (1,872 c rows);
- `merged/ideas.tsv` (the evidence and detail columns);
- the scratchpad first-pass files: `csub/crows.tsv`, the agents' input (trimmed evidence and detail), and `outNN.tsv` / `outNN.v2.tsv`.

The keyword lists were rebuilt from the text itself, not copied from rp-join-check.md:
- every `Evidence type:` value was tabulated;
- every negated-verification phrase was tabulated;
- every first cited source was parsed.

The three rules were then applied in the order H1, then H2, then H3, so each row gets at most one label.

## Result

**The same 67 ids come out: 0 added, 0 dropped, and every row keeps its heuristic label** (H1 26, H2 21, H3 20). One H3 boundary case is noted below.

| Heuristic | Re-derived rule | Rows |
|---|---|---|
| H1 | Some `Evidence type:` value contains "inference". The values found: inference (17), inference) (14), observed result plus inference (4), inference from code (3), and single cases ("protocol and inference", "inference stated in the manuscript text", "inference from the record", "inference from cited source", "inference from the generated files"). | 26 |
| H2 | The evidence or detail contains "not verified", "gap not verified", "unverified" or "not located", whole-word and case-insensitive. Rows already in H1 are not counted again. | 21 |
| H3 | The first cited source has no exact line number. Three cases count: a path with no `:line`; a `:~N` approximation; and a `:N.N` section number (3.6, 3.10, 3.13, 3.14, 3.15, 4.1, 6.5). | 20 |

## Boundary case (H3)

- **R-IDEA-11636 (c-theme):** its first source is `rev11-fill-sheets.md:~1010-1016`, an approximate range.
  - The original list leaves it out, while it includes the single approximations such as `:~131`. It therefore treated an approximate range as having line numbers.
  - If every `~` counts as "no exact line", it is added, giving 68 rows.
  - The re-derived count of 67 uses the original reading (an approximate range counts as lines).
- **A trap for any re-run:** a stricter regex that requires the line spec to end the segment also catches three more rows: R-IDEA-22510 and R-IDEA-22512 (`:51-57 (pretty-printed)`) and R-IDEA-42620 (`:546-617 item 2`). These do have line numbers, so they are a regex artefact and are not added.

## Phrases outside the H2 list (not added; candidates only)

- **The other negated-verification phrases** in the c rows: not found (15 rows), not checked (14), not read (11), unread (7), unchecked (4), not confirmed (3), unconfirmed (2), not measured (2), not re-read (1), could not be verified (1).
- **Most describe the finding's content, not an unread inventory basis.** Examples: literature not read in full, or a feature "not found by git grep at the pin", which is a checked negative.
- **About 15 rows say that the reader itself did not check the basis.** They would join H2 if its list were widened to "not checked here", "not re-read", "could not be verified", "not read (per brief / outcome-blind)" and "not confirmed":
  - R-IDEA-0040, 0047, 6503, 6519, 6522, 7330, 7652, 11957, 21908, 31048, 31677, 32195, 41727, 43337, 43826.
  - Five of these (0040, 0047, 6522, 11957, 32195) were unread on purpose (outcome-blind or out of scope), not by oversight.
- These rows are not added to `c-subtypes-inferred.tsv`. The list's stated rules reproduce exactly. Widening H2 is a separate decision, and it would give about 82 rows.

The script ran from the scratchpad (`verify_csub.py`) and is not committed.
