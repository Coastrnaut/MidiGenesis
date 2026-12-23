# Research: MG-4262

What was read: the report false-success.md of the research review (branch research/paper), the code named in the plan, and the replies of an
older build of main. Each fault was repeated by hand, offline, with short synthetic songs.

## What the program does today

| Case | Reply today |
|---|---|
| `studio auto album`, second text has a wrong chord | exit 0, `satisfied`, no warning, the album is saved and names a branch for the second track |
| `studio auto album`, bass with a range of one pitch | exit 0, no warning |
| `studio auto run`, the same text | exit 0, `satisfied`, no warning |
| `studio album add-track --mgl`, the same text | exit 0, `added`, `warnings` is empty |
| `mgl compile`, the same text | the warning `mgl.compile.engine_fallback` |

So the compiler knows; the four commands drop it.

## Decisions

**D1, where the texts are checked.** Decision: one function in the core, called by the command and by the app's way before a workspace service
writes. Rationale: both ways refuse alike. Alternative: inside the run itself. Rejected, because then the case "a track produced nothing" (FR-005
to FR-007) could not be tested at all without a switch in the product.

**D2, with what the texts are checked.** Decision: the function of the song loop that parses, checks the rules and compiles, with the seed and
the pad and bass guard of the run. Rationale: a text that passes is exactly a text that the first round can use. Alternative: the parser only.
Rejected: a text can parse and still not compile.

**D3, the error code.** Decision: `orch.auto.loop.plan`. Rationale: the family `orch.auto.loop.` already has the exit code 5 for input that is not
valid. No change of the exit table.

**D4, the outcome of a run with a missing song.** Decision: `tracks_missing` where it would have been `satisfied`. Rationale: programs that wait
for `satisfied` stop being misled, and other outcomes keep their meaning.

**D5, which warnings a run reports.** Decision: those of the final song. The warnings about a swapped engine are kept as the shared swaps of
MG-4274 and follow the repairs: a repair replaces the entries of the bars it wrote. The other warnings of the compiler are about the text and stay
with it. Alternative: compile the final text again. Rejected: a repaired song is not what its text gives.

**D6, notes that are not warnings.** The reader of song texts also passes on one note that says that a VOICING is heard. That is not a warning, and
passing it on would change replies about good texts. The album commands leave it out (FR-010).
