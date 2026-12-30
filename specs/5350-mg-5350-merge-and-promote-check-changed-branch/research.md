# Research: MG-5350

Read in the source at 6c537b7652; nothing was run.

- **R1. Where the take without a word comes from.** `StudioDocument::stageMerge` and `stagePromotion` read the branch from the store, not from the version the window shows. The merge then
  carries the token of that newer version, so the check at the store passes.
  *Decision*: compare the shown version (`bridge()->head()`) with the prepared one (`StagedMerge::current`) before the store. *Alternative*: prepare against the shown version. The store would
  then refuse as stale, and the person would have to start again without learning what changed.
- **R2. What counts as seen.** Both commands store into the active branch, which the window shows, so the shown version is always known. MG-5308's case "main isn't shown" doesn't exist here, and
  neither does its text for a change that can't be named.
- **R3. A version that comes after the preparation.** The store refuses it (`ws.service.stale`), and the document then reads the new version and shows it. *Decision*: remember the version that
  the yes was about, prepare again and compare with that. Without the memory the new version would count as seen, because the window shows it by then.
- **R4. When a second look is needed.** The choices are answers to rows. *Decision*: when the rows (key and three texts) and the changes taken are the same, the choices stand. When not, the person looks
  first. *Alternative*: always stop. That would add a press for every unrelated change. The changes taken are known by name only ("note:5"), so a new version of the source branch counts as different
  too: the same note can have another value.
- **R5. An endless loop.** Each round needs a new version by another writer and a yes. When the store refuses as stale but the stored head is still the prepared one, the refusal is shown and the loop ends.
- **R6. One box or two in Promote candidate.** *Decision*: one. Its box already asks for a yes to store, and it had No as the default since MG-4864.
- **R7. Unsaved edits.** Both commands store pending edits at the store step today, which makes a prepared merge stale. *Decision*: store them first, before the comparison. The person's own version is then the
  shown one and is not named.
- **R8. The studio follows while the merge window is open.** A job that ends in the background can make the studio show the new version. *Decision*: remember the version shown at the first
  Prepare merge, so the change is named all the same. A second Prepare doesn't forget it. *Alternative*: the version shown at Merge; it takes a change for seen that the person never met.
