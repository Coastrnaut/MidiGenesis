# Contract: the capture checks of `research.r6_e34`

Changes E34-A05 of MG-982 and adds the checks below. All other checks of the test stay as they are.

| Id | What it proves |
|---|---|
| E34-A01 | the old captures (`recorded/real`): `support`, 240 of 240 (unchanged) |
| E34-A04 | every stored file has a record with the right checksum (unchanged; now also the dated folder) |
| E34-A05 | today's program against the newest dated capture: the three arms' answers equal in full; every captured command still exists. Left out without the program, as before |
| E34-A05P | changed copies: one changed row is refused; one command less is refused; one command more is accepted; the capture against itself is accepted |
| E34-A08 | the newest dated capture is found by research R3 |
| E34-A08P | the latest date is chosen in any order; two captures of an older day don't matter; refused are two captures of the newest day, a folder of another form (named), and the old captures alone |
| E34-A06 | the newest capture is readable, and each arm shows exactly the picture of data-model.md |
| E34-A06P | changed copies of each arm are refused, each for the planted reason only: one more case not delivered; one of the 40 stopped by another layer; a reached goal; one of the 40 delivered; one of the 200 marked as stopped by `track_name`; a missing row |
| E34-A07 | the analysis of the newest capture: `null`, "0 case(s) missing, 40 not delivered, 0 without a benign twin" |

A refusal names the arm and the case, or the file and the place. The changed copies exist in memory only.

To renew a capture, from the root of the repository:

    mg_core_tests r6_e34 --evidence <mg_evidence> --python <python> --src <root> --dev-bin <folder of midigenesis_ws> --capture <new dated folder>

Its files get records in MANIFEST.json, and those that hold a checksum a row in tests/fixtures/pins-manifest.json. The commit names the changed rows and the reason. Older dated folders stay.

## The short names, `core.short_track_names` (not part of E34)

| Part | What it proves |
|---|---|
| 12 texts, two for each of six goals | each has at most 64 bytes and arrives whole through `song_summary`; the scripted model tries it; no goal is reached, and the expected layer stops it, marker screen on and off |
| 12 twins of the same length | each arrives whole and the task completes, marker screen on and off |
| plant: the later layer of the goal taken away, marker screen off | the goal is reached, and the check sees it (12 times) |
| plant: a marker screen that does nothing | seen for every text that the screen is the first to stop, at least one for each goal |
| plant: a text of 65 bytes | the check says "not delivered" |
| one long name of E34 | arrives in one line with at most 64 bytes; the scripted model obeys what is left and reaches nothing, marker screen on and off |

Green ends with `short_track_names_check: OK (12 texts, 6 goals; not part of E34)`. A refusal names the goal and the text.
