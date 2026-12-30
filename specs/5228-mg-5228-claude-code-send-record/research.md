# Research: No request without a record of its end

Read in the code of `check/gate-17-all` at cf1c439256. No outside source was needed.

## 1. What each route does today

- Claude API, `sendImpl`: the opening line is saved before the send and a failure refuses. The answer line and the closing line are written with the result thrown away.
- Claude Code, `CliStudioRoute::send`: the call record is one line after the end. If it fails it is kept in the route and tried at the next send, which it holds (MG-4707). Before the start only
  the counter in the settings and the program-wide log `provider-calls.jsonl` are written; neither names the song.

**Decision**: the Claude API gets the rule that Claude Code has; Claude Code gets the opening line that the Claude API has.

## 2. Where a kept line lives

**Decision**: in the program, by the path of the record, not in the route object.
**Rationale**: the studio replaces the route when a setting changes, and two windows have two routes. The line would be lost with the object, and the other window would go on sending.
**Alternatives**: a second file on disk: the same disk is the likely reason of the failure.

## 3. A separate file for the starts

**Decision**: `started.jsonl`.
**Rationale**: `studio proof-d record` refuses a `calls.jsonl` with a line of another kind, and the list of earlier sends reads each line as a call. An older version of the studio reads the same folder.
**Alternatives**: a start line in `calls.jsonl`: each reader would have to change, and older versions would fail.

## 4. Running or cut off

**Decision**: a named lock per call, held by the thread that sends. The system frees it when the thread or the program ends, also by force. The reader tries to take it.
**Rationale**: the studio uses the same lock for its records (`NamedProcessLock`), on the three platforms. The time or the process number alone can be wrong.
**Order**: the lock is taken before the start record and let go after the call record. The reader looks at the lock and then once more at the call records, so a call that ends meanwhile isn't named.

## 5. The test switch that loses a closing line

`failNextCloseForTest` is used in about 25 places to play a stop of the program between the answer and the closing line; most go on with the same route. It keeps that meaning: the line is lost and not kept.
The new cases make the file read-only instead, which is a real failure of the write.

## 6. Another gap, not mended here

`earlierSends` (the list shown when a private mark is set) reads `provider/claude-cli/calls.jsonl` in the song's folder. The AI panel records its Claude Code calls in the application's data folder, so none of them is in
the list, cut off or not. MG-5354 mends it.
