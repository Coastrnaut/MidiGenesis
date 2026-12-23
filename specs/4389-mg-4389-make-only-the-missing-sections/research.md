# Research: MG-4389

**R1. Must anything be asked of an AI?** Read: no. `cmdCompose` sets the offline way (`src/cli_ws/ws_cli.cpp:2365`), and a part is cut out of a song that was planned as a whole at the start (`full_song_workflow.cpp:625-629`, `windowPatch`). The missing notes therefore exist
as soon as the same request is planned again. The ways with an AI (`WorkflowVariant::PlanOnly` and others) have no caller in `src` outside the workflow itself.

**R2. Where is the record kept?** Decision: in the song's store, one event `compose.time_stopped` with a blob, in one transaction, after the last draft was stored. Pattern: `appendEvent` with blobs in `src/orchestration/batch_campaign.cpp:548`. An event may hold 16 KiB; request and list go into the
blob, the event holds the draft, its hash and the blob's hash. *Alternatives*: a file beside the store (can be lost or go stale on its own); the reason text of the draft's version (too short, and meant for people).

**R3. Is the draft still the song that was planned?** Decision: plan again and compare the fingerprint (hash of the planned song) with the stored one. That covers a changed program, changed instruments and a request that is not stored without loss in one check. The same check is made once at the stop with the
request read back from its stored form; if it fails, no record is written and the output says that the song cannot be continued.

**R4. Comparing requests.** Options that are given are laid over the stored request in the same way as `compose` does today; the result is compared with the stored one field by field (`requestToJson`), and the first differing field is named with both values. Options that are not given come from the record.
A brief file is read as today; its text is compared through the request that comes out of it, not through its name.

**R5. Which draft does the work start from?** The present head of the named draft. The record says what it was at the stop. If they are equal, nothing more is checked. If not: the form (sections, tracks by name and role, tempo, metre) must be equal, and for each missing part the track must be empty in its bars.
The store refuses a write on a stale head by itself, so an edit in this very moment is not overwritten.

**R6. Order.** The missing parts run through the same stages and in the same order as in an uninterrupted song (`stageBatches`). A stop falls between two parts, also in the middle of a batch; the rest of the batch then becomes a batch of its own. Notes get their numbers when they are merged, in plan order within
a batch, so the numbers should be the same as without a stop. The test compares the hash for a stop in each stage; if the numbers differ, that is a finding for the lead and not a reason to weaken FR-005 silently.

**R7. The report.** `recordMissingParts` counts a part as written only when its job in this run was merged. For a continued song the parts that the record does not name count as written before; the parts missing for other reasons are carried over with their reasons. Else a finished song would be called incomplete.

**R8. The review.** `critiqueRounds` is 1 when nothing is said, and a kept round writes new notes into regions of its choice, also finished ones. Decision: 0 when continuing unless `--rounds` is given. The review saves each kept round as a draft of its own already.

**R9. Exit codes** of the existing table: 0 complete, 9 stopped again, 5 not complete or refused for its content (another request, another program, a changed form), 2 a branch that is no stopped draft or options that don't go together, 7 locks and a folder in use. No new number.

**R10. `song.compose_draft`** has no time limit and never writes a record. Its form is published; it stays.
