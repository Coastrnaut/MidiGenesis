# dr-s30 missing and partly done ideas

Slice: the Q9 rule and case files (v1, v2), the RP-209 research-rows delta, the RP-225 Python census, the RP-227 regex inventories and the RP-237 move table, read at pin f91f77541. No row is "partly done"; the open work is listed below, then ledgered rows whose item does not yet cover the finding (crosswalk b).

## Copy check for generated MIDI (Q9)
- R-IDEA-43001 (missing): no code compares a song's tracks with listed reference MIDI (exact and near runs, triviality filter, coverage). The rule is fully specified but no MG item owns the oracle; it could also give musicians a "does my song copy this reference?" report.
- R-IDEA-43004 (missing): no check that a study song starts from an empty state built from the brief alone (no leftover notes, no hidden chord or motif snapshot).
- R-IDEA-43005 (missing): no scanner for reference material injected into requests or tool results, with replay confirmation for tool output.

## Tooling ownership
- R-IDEA-43036 (missing): the 15 engineering-owned Python tools in docs/lab/eng-support/tools have no recorded keep, port or retire decision; their regex route ("MG-1166 if it reads docs/lab, else the MG-1099 map") is undecided, and MG-1166 counts only C++ and CMake regex.

## History-area move safety
- R-IDEA-43045 (missing): six READMEs that hash-pin sibling scripts are marked "can move" alone; a pinning README and its pinned files should move as one unit.
- R-IDEA-43046 (missing): the move table comes from an older walk and omits later records (for example the q9-q11 v2 and v3 files); it needs a refresh at the move commit.

## Ledgered, but the named item does not cover the finding (crosswalk b)
- R-IDEA-43002 (RP-197): the allowed result wording and the known-limits list are not in RP-197's acceptance.
- R-IDEA-43003, 43006 (new): the reference-list writer and the tool-domain screen are engineering work with no MG item.
- R-IDEA-43008 (MG-1145): MG-1145's census lists tools, not the reference MIDI and MGL files the census check needs.
- R-IDEA-43011 (RP-197): the two-stage reference-list hash and the final-binary screen are not in RP-197's acceptance.
- R-IDEA-43016 (RP-196): a planted prior-cell candidate test (no state leaks between songs) exists only as a red-team line, with no fixture.
- R-IDEA-43037 (MG-1017): retiring the research-side R8F36 Python group has no item; MG-1017's scope says it is research work.
- R-IDEA-43041 (RP-223): the order for replacing regex in round6/prompts.md (after MG-1164, reader moves and sha256 references) exists only in the inventory.
- R-IDEA-43042 (MG-1166): the 121 Python regex sites in scripts/experiments are outside MG-1166's C++ and CMake baseline, and MG-1170 has no regex criterion.
- R-IDEA-43044 (MG-1195): six records are blocked by engineering doc readers, which MG-1195's scope does not name explicitly.
- Stale note in R-IDEA-43031 and 43043: RP-237's predecessor text says B26 and B27 have "no MG home yet", but MG-1195 and MG-1185 exist.
