# Research: MG-4802

All places read at b8243251c6.

## R1 Where the answer is lost

- `MainWindow::composeWithProvider` (src/gui/mainwindow.cpp:2213) calls `planWithStructuredFallback` in the job (:2291) and composes at once (:2302). Nothing stores the text.
- `requestStructured` (src/ai/provider/structured.cpp:334) sends, checks, and sends the repair request with an excerpt of at most 2,000 characters.
- `JobManager::onDone` (src/gui/panels.cpp:470) drops the result of a cancelled job.

**Decision**: a hook in `requestStructured` directly after `provider.send`. **Rationale**: the only place that sees each answer before its check. **Alternatives**: a layer in the provider chain (cannot stop the repair request cleanly, and would touch every route); storing in the job after the plan returned (too late for the first of two answers).

## R2 Which store

**Decision**: `qt::keepNewCallFile` (src/qt/cli_studio_route.cpp:117) below `compose-plans` beside the library file. **Rationale**: it already keeps paid replies, never replaces a file and works without a song. **Alternatives**: the song planner's attempts and the workspace drafts need an open song, but Compose makes a new one; encrypted transcripts are off by default and expire.

## R3 Denied answers

The outermost checks move a denied text to `refusedText` and MG-4612 forbids writing it. A broken stream uses the same field. **Decision**: only `text` is written; `refusedText` is held in the window. A reply that is no JSON at all is denied as `response.malformed_json`, so prose is held in the window only.

## R4 How the job's files reach the window

**Decision**: `JobContext` gets an optional `received` function; `startComposeJob` fills it with a collector that it reads again when the job has ended. **Rationale**: no change to the signature of `startProviderComposeJob` nor to the captures that MG-4441 changes. The job has ended before the window reads the collector, so there is no shared access.

## R5 When a plan is used

**Decision**: in `placeComposedSong`, after the song was put in place and only when its provenance is the AI's. The file is renamed from `call-N.txt` to `used-call-N.txt`. A rename is one step; a kill before it leads to one notice too many, never to a lost plan.

## R6 Making the song again

**Decision**: the stored text goes through `parseStructuredReply`, the enum repair, the schema and `planFromJson`, as a new answer does; then `requestFromPlan`, the pad and bass guard and `composeSong`. The job's seed is not stored; the time of the answer (in its file name) is the seed, so the same kept plan always gives the same song.

## R7 Writability

**Decision**: before the consent question a small probe file is created and removed in the folder. **Alternative**: only `QDir::mkpath`: does not notice a read-only folder.
