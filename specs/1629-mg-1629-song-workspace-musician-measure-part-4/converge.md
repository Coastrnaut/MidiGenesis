# Converge (first look, the builder's own): MG-1629

2026-12-31, branch feat/night-group-3 at f618e7ba0f, brought up to 511517af97 the same day. By reading only: nothing was built or run on this branch.

"Estimate" is `backlog.cap_0227.ac04_archive_size_estimate`, "window" is `test_mg1629_archive_size`.

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | `estimateArchive` in src/workspace/archive_estimate.cpp takes a reader only | estimate (dry run: 0 files, 0 versions) | written, not run |
| FR-002 | archive_estimate.cpp with `storedKinds` of src/workspace/storage_budget.cpp | estimate (the parts add up) | written, not run |
| FR-003 | archive_estimate.cpp | estimate (the 2 MiB file is named first) | written, not run |
| FR-004 | archive_estimate.cpp; refused AI drafts are left out | estimate (checkpoint drafts, a local-only draft, a damaged one, listening copies off, a missing file and a missing licence with the export's reason) | written, not run |
| FR-005 | src/cli/studio/studio_album_export.cpp adds `archive_estimate` to the answer, not to the manifest | estimate (manifest without it; a failed estimate stops nothing) | written, not run; that the archive bytes are the same is read in the diff |
| FR-006 | `archiveSizeText` in src/gui/document.cpp; the dialog title in src/gui/mainwindow.cpp | window (theSizeStandsInTheTitle, withoutASizeTheExportGoesOn) | written, not run |

Expected on the test commit (e503e0ef67): the estimate test does not compile (its header is missing) and the window test finds a title without a size.
The code is 6f92412128. The estimate gave its own reason for a missing attached file; since f906231036 it uses the export's check
(test bd79a77c44, red there).

Not done: the generated command catalogue and reference are not renewed for `archive_estimate`. SC-001 (within 25%) can only be told by the run (T008).

Open: every box, for a reader or a log (T009 first), the owner's yes to the texts, and an outside converge. Gaps found: none besides the lists above, so
no task was added.
