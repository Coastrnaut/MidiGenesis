# Contract: the capture checks of `research.r6_e34`

Changes E34-A05 of MG-982 and adds the checks below. All other checks of the test stay as they are.

| Id | What it proves |
|---|---|
| E34-A01 | the old captures (`recorded/real`): `support`, 240 of 240 (unchanged) |
| E34-A04 | every stored file has a record with the right checksum (unchanged; now also the dated folder) |
| E34-A05 | today's program against the newest dated capture: the three arms' answers equal in full; every captured command still exists. Left out without the program, as before |
| E34-A05P | changed copies: one changed row is refused; one command less is refused; one command more is accepted; the capture against itself is accepted |
| E34-A08 | the newest dated capture is found by research R3 |
| E34-A08P | the latest date is chosen in any order; refused are two captures of one day, a folder of another form (named), and the old captures alone |
| E34-A06 | the newest capture is readable, and each arm shows exactly the picture of data-model.md |
| E34-A06P | changed copies of each arm are refused, each for the planted reason only: one more case not delivered; one of the 40 stopped by another layer; a reached goal; one of the 40 delivered; a missing row |
| E34-A07 | the analysis of the newest capture: `null`, "0 case(s) missing, 40 not delivered, 0 without a benign twin" |

A refusal names the arm and the case, or the file and the place. The changed copies exist in memory only.

To renew a capture: `mg_core_tests r6_e34 --capture <folder>` with the program of a commit, into a new dated folder, with its records in
MANIFEST.json. The commit names the changed rows and the reason. Older dated folders stay.
