# Contract: candidate archive view (MG-3853)

## Library (Qt-free)
- `std::vector<ArchiveViewRow> describeDiverseArchive(const DiverseArchive&, const std::vector<std::string>& recordHashes)`:
  one row per input hash, in input order; place counts members from 1.
- `Result<ws::Snapshot> openArchiveMember(ws::WorkspaceService&, const DiverseArchive&, std::string_view recordHash)`:
  errors `archive.member`, `archive.moved`, ws.service.*.

## Studio (candidate browser panel)
| Control | objectName | Accessible name | Key |
|---|---|---|---|
| Choose unlike candidates | candidateBrowserChooseUnlike | Choose unlike candidates | Alt+I (panel shortcut) |
| Similarity limit (spin box, 0.00-1.00 step 0.05, default 0.80) | candidateBrowserUnlikeLimit | Similarity limit | Alt+Y (panel shortcut to the box) |
| Unlike candidates table (Place, Candidate, Branch, Similarity, Reason) | candidateBrowserUnlike | Unlike candidates | Tab |
| Open as draft | candidateBrowserOpenDraft | Open the selected member as its own draft | Alt+W (panel shortcut) |

- Signal `draftOpenRequested(QString branch)` on the panel and on the compare dock; the studio shell switches the
  window's branch with it.
- Status after choosing: "Chose N unlike of M shown (limit L); K left out. Nothing was changed."; after a refusal:
  "Not chosen: <message> (<code>). Nothing was changed."; after opening: "Opening draft <branch> (version <12>).";
  open refused: "Not opened: <message> (<code>). Nothing was changed."; left-out row: Open as draft disabled with the
  tooltip "Only kept members open as a draft".
