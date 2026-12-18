# Data model: MG-3537 fault list

| RP-735 finding | Fault | Disposition | Planted case(s) |
|---|---|---|---|
| 1 | matcher counts co-author hits in citations, other works' entries and neighbouring citations | fixed (8f50caf6a) | co-author in a citation; co-author in another work's entry; neighbour in a list of citations |
| 2 | matcher misses name-only mentions | fixed (8f50caf6a) | name alone (and "longer name" must not match) |
| 3 | manifest `pdf` field covers other formats | left with research (RP-735) | - |
| 4 | music_domain not enforced as true/false | fixed (9aa264845) | planted null music_domain: old exit 0, new refusal |
| 5a | version read in an arXiv copy not stated | fixed, report only (9aa264845) | research self-test `test_link_fields` |
| 5b | reference entries not cross-checked with the register | left with research | - |
| 6 | manuscript file:line statements not checked by tool | left with research | - |
| 7 | counted links of one reason sharing authors not flagged | fixed, report only (9aa264845) | research self-test (shared authors) |
| 8 | search client: keyless calls, calls after 429, oversized pages, unbooked parse failures | fixed (10779d87b) | no key; right after a 429; refusal does not end the wait; page too large; unreadable reply booked |
| 9 | licence/provenance labels treated as verified | left with research | - |

Planted case: input lines or call settings, wanted result, old result, new result. Unchanged-behaviour cases (good
reply, call after the wait, own entry, citation, citation over two lines) must pass on both.
