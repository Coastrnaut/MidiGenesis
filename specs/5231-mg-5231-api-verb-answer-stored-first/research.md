# Research: MG-5231

Read at c1f967a2ef (origin/main 06b817af03 with MG-5240 ca42fe2193) on 2026-12-27, without a build.

## 1. Where the answer is today

- The route returns the text in `SendOutcome::reply` ("shown, never recorded", api_verb_route.h:94); the record holds hashes and
  counts only (header comment :8). The panel puts it in the answer box (ai_verb_panel.cpp:763) with `routeFile` only when the
  transport gave a complete `replyFile`; the API transport never sets it (api_verb_transport.cpp:207).
- The answer box already has the whole behaviour for a stored answer: "The full reply is saved in %1." (ai_answer_box.cpp:172),
  no question when the file holds all bytes (`onDisk`, :216-224), Delete removes the file after a question (:226-).
- The Claude Code route writes `replies/call-N.txt` with `keepNewCallFile` (cli_studio_route.h:341, MG-4373): never replaces,
  `-2`, `-3` names.
- MG-4802 kept plans (kept_plans.h): file before use, used by rename, offered again; folder beside the library.

## 2. Decision: the folder beside the call record, not compose-plans

- **Rationale**: AC-1 says "beside the call record"; the record, the consent and the song title of a song already live in
  `claude-api/projects/<key>/`; deleting the song's AI exchanges already reaches that folder (forgetSongTitle).
- **Alternatives**: compose-plans (MG-4802): holds Compose plans beside the library, outside the song's records; the list window
  offers "Make the song", which doesn't fit an AI verb answer.

## 3. Decision: the used mark is a rename, not a record line

- **Rationale**: same pattern as MG-4802; no new kind of record line next to MG-4803's lines; a failed rename only offers the
  answer again (careful side for lost work).
- **Alternatives**: a `used` line in calls.jsonl: a second meaning beside MG-4803's "kept" line; needs the record lock.

## 4. Decision: store in the route (core), before settle and close

- **Rationale**: the route is the one place that sees every answer of this path first; Qt-free; the file is there before the
  closing line, so a kill at any later moment leaves the file.
- **Alternatives**: store in the transport after the route returns: the closing line would be written before the file.

## 5. Decision: a failed write doesn't refuse

- **Rationale**: the coordinator's limit: the answer stays in the window and closing asks. The money was spent already.
- **Alternatives**: refuse before sending when `replies` can't be made (the ruling's strict letter): refuses work the person paid
  nothing for yet, but a later write can still fail; named as an open point for the lead.

## 6. Privacy

- Stored: the answer text only (no request text, no key). Where: application data, `claude-api/projects/<key>/replies/`.
- How long: until deleted by the person (answer area Delete; records dialog "delete AI exchanges"; by hand).
- Archive and backup: the folder is outside every song folder; song archives and backups read only the song folder.
- The guide sentence (docs/guides/privacy-security.md, "An answer that was not used is only in the window") becomes untrue;
  replacement proposed in contracts/answer-file.md for the owner.

## 7. Neighbours

- MG-4803 (pending, branch feat/mg-4803-paid-answers-kept, conflicts with main in 9 files today): kept/told lines and naming
  answered calls at opening. Once both are in, MG-4803's notice can name the file of an answered call; nothing here writes its
  lines.
- MG-4666 "Ask again" joins after MG-4803; it reads the `answer` line and the file before offering a second paid request
  (outside reading of MG-4666, F1). Order: 5240, 5231, 4803, 4666.

## 8. Decision: an `answer` line, not a fingerprint in the closing line (F1)

- **Rationale**: a kill between the answer and the closing line must still leave a mark that an answer arrived; the record
  reader already knows the `answer` kind and the keyed resend check already refuses a call that has one.
- **Alternatives**: `answer_sha256` in the closing line (first plan): lost when the studio stops before the closing line; the
  state isn't visible.
