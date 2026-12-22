# Evidence: MG-3853 candidate archive view

Slot 1, branch feat/g-splits-3, Release build (windows-msvc-ninja), offline; reads only.

## Tests
| Test | Result | What it shows |
|---|---|---|
| core.candidate_archive_view | pass | the six MG-2012 lines plus the shared not_draft record: 7 rows in input order, 4 kept (places 1-4, highest similarity equal to the matrix and below 0.8), 2 similar naming places 1 and 2, 1 not_draft; one member reads "none (only member)"; openArchiveMember gives each member's draft branch and version, refuses left-out rows (archive.member) and a moved branch (archive.moved); no event written |
| gui.candidate_browser.unlike_archive | pass | Alt+I chooses over the shown rows: "Chose 4 unlike of 7 shown (limit 0.80); 3 left out."; kept rows match the library; similar and not_draft rows name their codes; Alt+W emits each member's own branch (4 of 4); a left-out row disables Open as draft with the reason; limit 1.00 keeps 5; a refused choice shows (archive.options) and keeps the table; a moved branch shows (archive.moved); keys unique and free of the menu letters; no event written |
| backlog.cap_0437.ac01_choose_diverse_candidate_archive, gui.candidate_browser.archive_order, gui.candidate_browser.empty_starts_generation, test_candidate_browser_panel | pass | existing behaviour and the MG-1456 table unchanged |
| governance.ia_catalogue, docs.panel_reference, mg_repo_check ux-capability (0 defects) | pass | capability rows for the four controls |

## Planted faults
- A left-out record described as kept: caught by the core oracle (rowsAgree) and by the GUI slot (each row's "kept" cell
  is compared with the library's members).

## Goldens
- None changed by this feature.

## Notes
- A refused branch switch in the studio uses the existing MG-382 status line of the window (switchBranchInteractive).
