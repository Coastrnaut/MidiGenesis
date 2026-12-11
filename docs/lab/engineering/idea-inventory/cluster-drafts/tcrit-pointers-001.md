# T-CRIT evidence pointers 001 (steer.md 11.7.69 item 5)

These are evidence pointers for the two items Codex added to T-CRIT. Every path:line is in src/, include/ or tests/ at origin/main df11201c3, read only. Nothing was built or run. "Today" describes what the code says; it is not an observed run. The proposed tests are named but not written; a failure counts only once it has been observed.

## (a) Can the exact accepted draft be recovered after a retry or a fallback?

What the code does today:

- **Accepted candidates are stored before display, and survive reopen.**
  - The candidate store keeps every validated result before it is shown: the exact score as an agent version on its own draft branch (never main), the exact note patch, and a content-addressed record (include/midigenesis/orchestration/candidate_store.h:3-11).
  - The record never references prompts or transcripts, so it can be loaded and approved after reopen (:9-10).
  - The API is `listCandidates`, `loadCandidate` (verifies every hash) and `approveCandidate` (compare-and-commit against the record's base token) (:102, :105, :109).
- **Retries are new attempts linked to the old one.** A retry creates a new journal attempt with `retry_of` pointing at the previous attempt, which must exist (src/workspace/request_journal.cpp:425-429, :450-457). The old attempt is not replaced.
  - A retry of an uncertain or incomplete request needs explicit acknowledgement of a possible second charge (:709-711).
  - The retry's reservation is checked against the budget (:714-721).
- **The in-memory plan retry loop keeps only error strings.** `requestPlan` (src/ai/ai.cpp:260) records each rejected reply as an error string only (:272, :276), not the reply text. It returns the first valid plan, or `plan.retries_exhausted` (:287).
  - Before a valid plan exists, nothing is "accepted", so nothing is lost.
  - After exhaustion, `planWithFallback` switches to the algorithmic planner with a note (:297).
- **The studio CLI song flow stores the attempt.** When the model's plan is refused and `--fallback offline` is given, it:
  - drops the refused outcome (src/cli/studio/studio_song.cpp:497);
  - plans offline with an announced fallback (:500);
  - stores the record, including `fallback.used` and its reason (:511);
  - reloads the stored attempt by id (:516).

  Refused plan text is kept locally (MG-624) and left out of portable archives by default (include/midigenesis/workspace/archive.h, `ArchiveLocalDrafts`).

Gap: no test shows that a draft accepted before a later retry or offline fallback can still be loaded byte-for-byte afterwards, with main untouched.
- `core.candidate_store` (tests/orchestration/CMakeLists.txt:16; tests/core_standalone/candidate_store_check.cpp:51-57) proves load and approve after reopen.
- It does not cover the sequence "accepted, then retry, then fallback".

Proposed discriminating test `core.accepted_draft_after_fallback` (mock transport, dev fixture):
- **Inputs:**
  1. A song has a stored accepted candidate C1 with record hash H1 and draft branch B1.
  2. A follow-up request on the same task is retried once (`retry_of` = the first attempt), and the retry returns a truncated reply.
  3. The flow falls back offline (announced).
- **Expected:**
  - `loadCandidate(H1)` returns C1 with every hash verified.
  - The head of B1 still equals C1's revision; main is unchanged.
  - The fallback output is a separate candidate or branch, labelled offline.
  - The journal lists both attempts with `retry_of` linked.
  - The mock transport counts exactly the two sends; reopen adds none.
- **Fails when** any of these happens: C1 cannot be loaded or its hash differs; B1's head moves to the fallback output; main changes; the first attempt is overwritten; or a send happens on reopen.

## (b) Does an archive restore external song references?

What the code does today:

- **The archive is self-contained.** A portable archive holds:
  - the manifest;
  - one SQLite snapshot of the workspace;
  - optional assets the person declares licensed;
  - data-only renders (include/midigenesis/workspace/archive.h:3-14).

  All song state inside the workspace travels in the snapshot, including album tracks. Album tracks are branches of the same workspace ("album-<track.id>", include/midigenesis/workspace/album_store.h:2-8, :62-66); they are not external files.
- **Nothing outside the workspace is followed.** A file outside the workspace travels only if the person adds it as an asset. `ArchiveAsset` carries name, licence and `sourcePath` (archive.h, struct ArchiveAsset).
  - Import copies the assets into a plain `assets` folder of the new workspace (src/workspace/archive_import.cpp:226-234; include/midigenesis/workspace/archive_import.h:27).
  - No record links an asset back to the song that used it.
- **Some references stay outside the archive.** Originality screen references are an external manifest of files (`studio screen --references MANIFEST.json`, sources {label, provenance, file}: src/cli/studio/studio_screen.cpp:1, :95, :122).
  - Package export receives them as options (`opt.screenSources`, src/export/package.cpp:850-853).
  - They are not stored in the workspace, so an archive neither carries nor restores them.
- **Restore is tested for workspace state only.**
  - test_fault_archive_portability (MG-567) imports into a new folder on a separate process and requires the canonical state to match byte for byte, with no absolute source paths (tests/qt/test_fault_archive_portability.cpp:1-9).
  - test_workspace_archive_import exports a workspace with one asset and checks the asset listing (tests/workspace_qt/test_workspace_archive_import.cpp:1-3, :91-109).
  - Neither covers a song that refers to something outside the workspace.

Answer today:
- Internal song references are restored: versions, branches, album track branches and candidates.
- External references are not restored and not reported. A reference file that was never declared as an asset is silently absent after import. A declared asset is copied but not re-linked to the song that used it.

Proposed discriminating test `core.archive_external_references` (dev fixture, no provider):
- **Inputs:** a workspace with:
  - an album of two track branches;
  - one originality-screen reference manifest pointing at a reference MIDI outside the workspace;
  - one declared asset used by a song.

  Export, then import into a new folder on a machine profile where the original paths do not exist.
- **Expected:**
  - Both album tracks open with identical revision hashes.
  - The import report lists each external reference, either as restored (an asset, re-linked to its song) or as missing (with its label and provenance, never an absolute path).
  - Re-running the screen with the imported workspace either works on the restored reference or refuses with a named missing-reference code.
- **Fails when:**
  - a track branch is lost;
  - an external reference disappears without being listed;
  - the screen reports "no reference" or "original" for a song whose reference was only lost in transit;
  - an absolute source path appears in the archive or the report.
