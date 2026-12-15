# Contract: Proof E (mg_core)

## ai::brief (include/midigenesis/ai/brief.h)
- `const std::vector<Profile>& profiles()`; `Result<Profile> findProfile(std::string_view idAtVersion)`.
- `Brief localBrief(std::string_view sentence)`: no send; errors none (an unreadable genre leaves `profile` unresolved).
- `std::vector<Unresolved> checkBrief(const Brief&)`: profile, lanes, ranges, kit, metre, tempo, sections.
- `Result<Brief> readBriefReply(std::string_view reply, std::string_view sentence)`: `brief.reply_invalid` for anything
  but one `mg.brief/1` object; values the profile cannot play become unresolved.
- `std::string interpreterText(std::string_view sentence)`; `std::string writerBriefBlock(const Brief&)`.
- `std::string briefJson(const Brief&)` (canonical) and `briefHash`.
- `Comparison compareBrief(const Brief&, std::string_view chartText, chart::Dialect)` (slice 1: the chart; slice 2 adds
  the offline score).
- `gen::ComposeRequest offlineRequest(const Brief&)` with the stand-in note (slice 2).
Errors: `brief.sentence`, `brief.reply_invalid`, `brief.unresolved`, `brief.unknown_profile`.

## orch::sentence (include/midigenesis/orchestration/sentence_song.h)
- `Result<Run> startRun(ws::WorkspaceService&, const Brief&, std::string backend, bool mock)`: creates `brief/<run>`.
- `Result<PreparedSend> prepareBrief(Run&, sentence)` / `prepareWrite(Run&)`: text, bytes, cost; refuses
  `proof_e.open_send`, `brief.unresolved`, `ai.verb.context_overflow`.
- `Result<Json> send(Run&, const PreparedSend&, const Transport&)`: sent event, one dispatch, outcome event; no resend.
- `Result<Json> sendWrite(service, flow, Run&, PreparedSend, approved brief, backend, transport, repairTransport,
  confirmRepair)` (as built; replaces `send` + `finish`): one writer send, an agent_patch of the chart on the draft
  branch, chart check, F2 repair on errors with each send confirmed, keep; returns the run record.
- `Result<CommitResult> applyKept(Run&, const ws::Actor& person)`: main gets the kept chart (person only; refuses
  `candidate.stale` when main moved or the brief changed after the preview).
- `Result<std::vector<std::string>> openRunSends(...)`, `closeOpenSend(...)` (person only).
Never sends without the caller's transport call; never switches the transport; never writes main except in applyKept.
