# Research: No raw track name in text sent to a model (MG-4717)

All citations at main b75329331c.

## R1. Why the privacy layer does not catch the fallback

- Decision: the formatter must be safe on its own (FR-004).
- Rationale: `SongScopedProvider` builds its alias list from the base snapshot (`include/midigenesis/ai/privacy.h:133-139`,
  `songTrackAliases`); a name the snapshot lacks is not on it. `effectiveTrackAliases` drops later duplicates and role names, and
  `replaceTrackNames` replaces text names only with at least 3 characters (`privacy.h:80-90`). A caller may also build the
  provider chain without `PrivacyFilteredProvider` (the full-song route takes a factory, `full_song_workflow.cpp:712`).
- Alternatives: extend the privacy layer to every short or missing name (rejected: it can't know names it is not given, and short
  names like "Jo" would also replace ordinary words).

## R2. How to find the window's own track among duplicates

- Decision: carry the track's stable id from planning (`full_song_workflow.cpp:129-136`, `t->id`) in `StudyWindow` and `WindowPlace`.
- Rationale: a name can't tell two "Velvet" tracks apart; the id can. Position counted from 0 names it without a name.
- Open check for implement (T005): the base snapshot's track ids must equal the reference's ids (the workspace is seeded from the
  reference). If they differ, the id lookup fails and the words fall back to "the window's track", which is still safe.
- Alternatives: index of the first name match (rejected: names the wrong track for the second duplicate).
- Finding (T005, implement 2026-12-25): equal. The route's base snapshot is `studySkeleton(reference)` (a copy of the reference
  with its notes cleared, `src/orchestration/full_song_workflow.cpp:80-84`) stored through `ws::envelopeFromScore`, which keeps
  the score as given (`src/workspace/envelope.cpp:108-116`); so every window's `trackId` is in the base snapshot. Shown by the
  route tests: `fullsong.repair_turn_location` still names each window's track by its sent name (SC-003) with the id lookup.

## R3. Sharing setting

- Decision: sharing never allows a raw name (Clarifications Q2). With `shareTrackNames`, the privacy layer passes the sent name of
  a unique match through as today.

## R3b. The sent task and the fragment check (J4717 B1, B2)

- Decision: the sent `task` is always `track<i>@<from>-<to>` (or `track@...`); the checks split words at every character that is
  not a letter or a digit and also search name-derived fields as substrings.
- Rationale: `keyName` (`full_song_workflow.cpp:98-104`) lowercases a name and writes `_` for every other character; the alias
  pass and the personal-term pass replace whole words only and count `_` as part of a word (`privacy.cpp` `wordChar`,
  `replaceTerm`; `privacy.h:81-84`), so `song_for_greta@9-12` and a cut fragment such as `..._rosal__12@...` would be sent. A test
  whose word rule also counts `_` cannot see them.
- Alternatives: keep `keyName` of the sent name for unique names (rejected: the leak above); teach the alias pass `_` as a
  separator (rejected: it would change every request's bytes and still not cover a fragment of a cut name). The personal-term
  pass does split at `_` (FR-012, J4717b N1): it changes bytes only where a listed term touches a `_`.

## R4. Text hash

- Decision: new `repairIssueTextSha256` value; record field `repair_turn_text_sha256` (`tests/tools/real_validation.cpp:5108-5110`)
  carries it; old records are not rewritten; runs with different values are separate arms. Research is told before merge.
  The `task` field changes in every window request, so the GEN census (`census_sha256`, `real_validation.cpp:4485-4487`) and
  the first-request bytes (`fullsongFirstRequest`, `:5183`) change as well (J4717c R2); old and new values of all three are in
  `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/repair-hash.txt`, and runs before and after are never pooled.
- Finding (2026-12-28): `census_sha256` is taken over the whole census, the hash of the running program (`binary_sha256`) and the
  `request_bytes` of every entry included. So it differs from build to build even when no request changed. The value of gate 13
  (e954205230, program `mg_qt_tests`) is 8fac313a...; it says that the arms differ, but not why. The `request_bytes` do.
- Finding (2026-12-28): the first-request value before this feature was never written down. `fullsong.repair_turn_location` now
  prints it beside the new one, from the same requests with the old `task` (the plan's key) and the old `track` (the song's name).

## R4b. One form of a window's name in the records (FR-008, F1 of converge-4717-g14.md)

- Decision: the plan's key everywhere; the sent task is turned back in one place (`windowOfSentTask`).
- Rationale: the first version left the records looking up the sent task among the plan's keys. Every row fell to window 0, and
  accepted notes named no request. With the sent task as the key instead, a checkpoint written before this feature would hold
  unknown keys: its answers and its open requests would be sent, and paid, a second time. With the plan's key they are recognised;
  the answer to the old text is refused and the open request stays uncertain.
- A window that the old run had not started has no line in its checkpoint, so it would be sent with the new text and paid (second
  reading, N1). So the settings line holds the version of the request text, and a checkpoint of another version, or of none, is
  refused before anything is sent. Such a run starts again with a new checkpoint.
- Alternatives: `track<i>@<from>-<to>` in all records (rejected: see above); both forms side by side (rejected: two names for one
  window are what broke).

## R4c. A personal word that is also a program word (FR-012, ruling 505, F2 of the same report)

- Decision: the rule looks at the word around the match, plan Design 9.
- Rationale: `defaultPrivacyPolicy()` (`src/qt/payload.cpp:29-49`) puts the Windows user name and the computer name among the
  personal words. With `_` as a word end, the user name "Max" turned `max_velocity` into `[personal]_velocity`.
- Limit: a person's own joined word all in small letters in free text, a title or a section label stays. Before FR-012 it stayed
  too, so nothing is sent now that was held back before, with one exception: a personal word that is a JSON key (`"max":`). The
  one place that makes a key from a name, the bar features of `context_compression.cpp:85`, is closed: a shared track name is
  replaced there too (second reading, N2). In such a request the program's own key of the same name is replaced as well; no
  product route shares track names today.

## R5. Audit of model-bound track and section names (FR-006)

| # | Site (file:line) | What is written | Where it goes | Decision |
|---|------------------|-----------------|---------------|----------|
| 1 | `src/orchestration/result_ingestion.cpp:332-334` | `window.track` when 0 or 2+ matches | repair-turn text to the model | **Fixed here** (FR-001, FR-002) |
| 2 | `result_ingestion.cpp:335` | same place in the unparsable-draft line | repair-turn text | **Fixed here** (same `place`) |
| 3 | `result_ingestion.cpp:304-309` (`entryPlace`) | sent name only when unique, else omitted | repair and check lines | Safe: unique sent name |
| 4 | `result_ingestion.cpp:298-301, 333` | section by number only | repair lines | Safe: no label |
| 5 | `src/orchestration/full_song_workflow.cpp:217` | `j["track"] = w.track` | every window request | **Fixed here** (FR-003) |
| 6 | `full_song_workflow.cpp:216` with `:143`, `:98-104` | `task` key built from the lowercased track name | every window request | **Fixed here** (FR-003; internal key unchanged) |
| 7 | `result_ingestion.cpp:451` (`notePatchToJson`) | track of each addition (song name after `:647`) | callers: `candidate_store.cpp:93` (hash), `parallel_roles.cpp:309`, `proposal_review.cpp:147`, `refused_answer.cpp:188`, `revision_request.cpp:381`, `contextual_actions.cpp:813` | Safe: local records and hashes, not request text |
| 8 | `result_ingestion.cpp:544, 553` | lookup and scope comparison of the model's own name | issue messages hold no name (`:131`, `:246`) | Safe: not written into text |
| 9 | `result_ingestion.cpp:647` | `songName` on the accepted patch | the stored candidate | Safe: local, not model-bound |
| 10 | `result_ingestion.cpp:678-711` | finding and claim tracks, the model's own words, cleaned | local findings | Safe: the model's own words; no song name swapped in |
| 11 | `src/orchestration/concurrent_realisation.cpp:191, 212, 239` | all track names in the request | mock provider only (`:167-168` refuses a real provider) | Safe: never reaches a real model |
| 12 | `src/orchestration/context_compression.cpp:399` | note track in `retrievalToJson` | no product caller (only `tests/unit/test_orch_context.cpp:386`) | Safe: not model-bound today |
| 13 | `src/orchestration/critique_iteration.cpp:595` | finding track in the iteration report | local report; the critique route's sends go through `SongScopedProvider` (`:399`) | Safe: not model-bound |
| 14 | `src/orchestration/parallel_roles.cpp:303`, `critique_check_guard.cpp:133`, `durable_critique.cpp:40, 310` | finding tracks from model answers | local records | Safe: the model's own words |
| 15 | `src/orchestration/chart_repair.cpp:92, 211` | lane list "id: name, channel" in chart repair and revision requests, the raw `t.name` (not cleaned as MG-3551 requires: a line break in a name adds lines to the list) | Claude over the chart route (`studio_chart.cpp:582`, `sentence_song.cpp:315`) | Content: the request also carries the chart source, which holds the lane names. No private-mark check was found in `chart_repair.cpp` or its two callers in this read. **Proposed follow-up** for the lead: confirm the MG-4303 route table covers chart repair and revise (refuse a marked song before send); allocate a new id if not |
| 16 | `src/ai/consent/sent_names.cpp:78-102` (`songForProvider`), callers `role_context.cpp:43`, `song_tools.cpp:958`, `region_instructions.cpp:253`, `mcp/tools/*` | title, section label and type, engine, group, motif id cut to 200 bytes after redaction with the default policy, before the person's policy | tool results and role context | **Proposed follow-up** for the lead (reviewer, 2026-12-25): same order fault as FR-011 for names over 200 bytes; apply the person's policy before that cut |
| 17a | `src/orchestration/full_song_workflow.cpp:36-43, 783` (`planFeedbackTurn`) | the check's issue lines of a rejected draft | the plan-feedback turn | **Fixed here** through `entryPlace` (FR-005): the lines come from `checkWindowDraft`, whose entry places name only a unique sent name of 3+ characters without a private part; test `fullsong.raw_name_planted` (plan-feedback attempt) |
| 17b | `full_song_workflow.cpp:726` (`options.draftValidator`) | lines from a caller's validator | the repair and feedback turns | Safe: a caller-supplied test or experiment seam that no product route sets (`FullSongOptions::draftValidator`); the product route uses `checkWindowDraft` |
| 17c | `full_song_workflow.cpp:786-790` (window tool results: `critiqueClientTools`, `windowToolSet`, `extraWindowTools`) | sent names in tool results, including a unique sent name under 3 characters that the alias pass does not replace | the tool-use arm | **Proposed follow-up** for the lead (same group): name tracks in tool results by the rule of FR-002, and cover a chain built without `PrivacyFilteredProvider`. Outside AS3 and SC-001 |
| 17d | `src/qt/payload.cpp:59, 79, 94` (consent preview) | the request after `sanitizeRequest` | shown to the person before a send | **Fixed here** (FR-011): the preview runs the same `sanitizeRequest` with the request's song tracks, so it shows the safe form; test `core.mg4717_shared_name_cut` case (g). T023 (read again at cd0451833d, `C:/GIT/MidiGenesis-tmp/closeout/mg4717-t023-callers.md`): the product has two callers. The provider check (`src/gui/provider_studio.cpp:1545, 1552`) comes through `ProviderChain::previewPayload` (`src/qt/provider_factory.cpp:234`); the batch check (`src/gui/provider_studio.cpp:761`) calls `previewClaudeBatchPayload` itself. Both show two fixed sentences, and their requests carry no song data. No window-route request has a preview (its sends are approved by plan, decision 201) |
| 17 | window route turn text (`privacy.h:80-90`, names under 3 characters) | a unique sent name under 3 characters ("Jo") | the window route's turns and request fields | **Fixed here** (FR-002 position form), test `fullsong.raw_name_planted` (AS3) |
| 17e | text-mode turn text and tool results on other routes, and the tool-use arm's tool results | a unique sent name under 3 characters in plain text with names withheld | other routes | **Proposed follow-up** for the lead (same group); T013 lists the routes |
| 21 | `src/ai/consent/privacy.cpp:43-60` (`replaceTerm`, personal terms) | a listed personal term joined with `_` ("Song_for_Greta") | every request with names shared, and any request text | **Fixed here** (FR-012), test `core.mg4717_shared_name_cut` case (h) |

### R5 re-run at implement (T013, 2026-12-25, branch `feat/mg-4717-no-raw-names`)

Search commands and hits: `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/audit-search.txt` (outside the repository). The rows
above were re-read at the implement revision; the code they cite moved as follows, and three rows were added. Rows marked
"built" were pending at 591d2e5888 and are in the code from 3ad6642d5c; T013 re-runs this table at the merge revision.

| # | Now at | Decision at implement |
|---|--------|-----------------------|
| 1, 2 | `src/orchestration/result_ingestion.cpp:341-350` (`windowTrackWords`), used at `:352-357` | **Fixed here**, tests `fullsong.raw_name_planted`, `fullsong.raw_name_formatter`, `fullsong.raw_name_private_mark` |
| 3 | `result_ingestion.cpp:280-327` (`entryPlace`, track check at `:317`) | **Fixed here** as well (FR-005, FR-002): a track with a private part or a sent name under 3 characters is left out like a non-unique one; tests `fullsong.raw_name_formatter`, `fullsong.raw_name_private_mark` |
| 5, 6 | `src/orchestration/full_song_workflow.cpp:215-226` (`task` = `track<i>` at `:224`, `track` at `:227`), called at `:762`, `:843` | **Fixed here** (built at 3ad6642d5c): test `fullsong.raw_name_planted` (fields and task form of every attempt) |
| 7-14 | unchanged in content (line numbers moved by at most 15 lines in `result_ingestion.cpp`) | as above |
| 15 | `src/orchestration/chart_repair.cpp:92, 211` | T014 answer: no private-mark refusal and no name cleaning were found in `chart_repair.cpp` or its two callers: `src/cli/studio/studio_chart.cpp:576-582` replays captured replies only (its transport never sends), and `src/orchestration/sentence_song.cpp:308-315` (proof E writer) sends to the run's backend a chart the model itself wrote from the person's sentence (lane names are the model's own words). **Proposed follow-up** stays for the lead: refuse a marked song before the chart repair and revise sends, and write lane names as sent names (MG-3551), so a later person-edited chart cannot carry a raw or uncleaned name |
| 16 | `src/ai/consent/sent_names.cpp:78-102` | **Proposed follow-up**, unchanged (FR-011 last sentence) |
| 17, 17e | `privacy.h:80-90` | split: row 17 fixed for the window route, row 17e proposed follow-up for other routes |
| 18 (new) | `src/ai/consent/privacy.cpp:375-434` (`cutEnding`, `safeSharedNames`, `replaceInJsonText`), used in `sanitizeRequest` (`:436`) and `PrivacyFilteredProvider::send` (`:512`) | **Fixed here** (built at 3ad6642d5c): `cutEnding` already triggers on every numbered cut (`base.size() > room`, so a 62-byte cleaned name with id 7 is covered); test `core.mg4717_shared_name_cut` cases (a)-(g) |
| 19 (new) | `src/orchestration/roles/role_context.cpp:41-44` -> `src/orchestration/context_compression.cpp:196, 209` | track names (sent names, `songForProvider`) in the role context | Safe: replaced by a privacy layer that is on that route (aliased when withheld, safe-formed when shared, FR-011; names under 3 characters are row 17e) |
| 19b (new) | `context_compression.cpp:196, 209` | section labels cut at 200 bytes after the default-policy redaction | the role context | **Proposed follow-up** (the order fault of row 16, same group) |
| 20 (new) | `src/mcp/tools/arrangement_tools.cpp:126, 252`, `evaluation_tools.cpp:554`, `inspection_tools.cpp:242` | section labels (cut to 128 bytes) in tool results | In-app routes: redacted by the person's policy as tool results (`sanitizeRequest`), labels are never aliased (MG-179 withholds track names only). External MCP clients (stdio) are the person's own client, with no privacy layer of ours in front. **Proposed follow-up** for the lead (same group as rows 15-17): confirm the MG-4303 route table covers MCP tool results for marked songs |

### R5, third reading on the merged code (2026-12-28, branch `feat/mg-4717-g15`, gate 13's e954205230 merged in)

Searched: every write of a track's `name` or a section's `label` in `src/ai`, `src/orchestration`, `src/qt`, `src/mcp` and
`src/composer`, and every place in `src` that builds a `StructuredRequest`, each followed to the request it reaches. The rows
above stand. The outside reading of the same day (`C:/GIT/MidiGenesis-tmp/closeout/converge-4717-g14.md`) found no new way
that sends a raw name in gates 9 to 13, and named the rows that were missing. They are added here; each has one decision.

| # | Site (file:line) | What is written | Where it goes | Decision |
|---|------------------|-----------------|---------------|----------|
| 1, 2, 5, 6 | `src/orchestration/result_ingestion.cpp:341, 352-357`; `src/orchestration/full_song_workflow.cpp:215, 232-242` | the window's words and the sent task | the window route | **Fixed here**, as above |
| 15 | `src/orchestration/chart_repair.cpp:93, 216` | the lane list, names not cleaned | chart repair and revise requests | Handed to MG-4719: chart repair and revise are owned by MG-4719 |
| 17e | text-mode turns and tool results of other routes | names of 1 or 2 characters | Regenerate, Vary, Revise and the roles | Handed to MG-4315 (one owner; its notes name this case). MG-4719 keeps chart repair and revise only |
| 21 | `src/ai/consent/privacy.cpp` (`termChar`, `ownName`, `mglWord`, `replaceTerm`) | a personal word joined with `_` | every request | **Fixed here** (FR-012 with ruling 505), tests `core.mg4717_shared_name_cut` case (h) and `core.mg4717_own_names` |
| 22 | `src/ai/verbs.cpp:297, 313, 479-508, 711`; also the chart or MGL text; sent by `src/qt/cli_studio_route.cpp:838-843` and `src/ai/api_verb_route.cpp:368-377` without a list of song tracks | AI verbs, Ask, Section edit and Global change: real track names, section names and chart text | Claude Code or the Claude API | Handed to MG-4315, MG-4324 and MG-4596. A song with private marks is refused. The hand-over includes the Claude Code send preview (`src/qt/cli_studio_route.cpp:1010-1016`): it has no list of song tracks either and can show real track names, the same text that is then sent (`C:/GIT/MidiGenesis-tmp/closeout/mg4717-t023-callers.md`) |
| 23 | `src/orchestration/session_locks.cpp:62` (`lockNote`), put in front at `src/orchestration/coordinator.cpp:1084-1090` | the names of locked tracks | the instructions of a session role | Safe: replaced by a privacy layer that is on that route (`SongScopedProvider` stands behind the note) |
| 24 | `src/cli/studio/studio_critique.cpp:257-268` (`studio critique run`) | findings with real track names | a model on this computer only | Handed to MG-4324, which owns what each route says that it sends. The guide tells the person (`docs/guides/privacy-security.md:108`), and a song with private marks is refused (`:193`) |
| 25 | `src/orchestration/contextual_actions.cpp:63, 802`; `src/gui/ai_connection.cpp:768` | the chosen tracks' names | Regenerate, Vary, Revise | Safe: replaced by a privacy layer that is on that route (the request carries the song's tracks). Names of 1 or 2 characters are row 17e |
| 26 | `src/orchestration/region_instructions.cpp:113, 122, 169`, called with `songForProvider` at `:253` | names of tracks inside and outside the region | the actions of row 25 | Safe: cleaned sent names, replaced by the privacy layer of that route |
| 27 | `src/orchestration/song_tools.cpp:155, 177, 219, 762, 824` | track names and section labels in tool results | the roles' musical tools | Safe: replaced by a privacy layer that is on that route (track names); section labels as row 20 |
| 28 | `src/mcp/tools/tool_support.h:204-210`, `src/mcp/resources.cpp:135`, and `song.read` with the whole score | cleaned names; `song.read` gives the whole song unchanged | an assistant that the person connects over MCP | Handed to MG-4324. No send of ours: the person's own program reads it. The guide says so (`docs/guides/privacy-security.md:126-131`) |
| 29 | `src/orchestration/llm_song_plan.cpp:233-246`, repair requests at `:1105` | lane names of the plan the model wrote | the repair request of Compose and New song with AI | Safe: the name is the model's own words |
| 30 | `src/ai/factory/factory_run.cpp:68`, `src/orchestration/batch_campaign.cpp:803`, `src/orchestration/pairwise_judge.cpp:172` | the recorded brief of a cell, the facts of a judge file | batches and the judge | Safe: not model-bound (no name of a song's track or section is written there; the text is the cell's or the file's own) |
| 31 | `src/ai/verb_reply.cpp:179-194, 536` (the checks of an answer; an AI verb asks no repair), `src/orchestration/revision_request.cpp:475`, `fix_preview.cpp:129`, `chart_patch.cpp:268`, `coordinator.cpp:224`, `critique_iteration.cpp:337`, `revision_arms.cpp:63, 123`, `plan_report.cpp:53`, `fullsong_records.cpp` | track names | checks of an answer, local records and views | Safe: not model-bound |

## R7. Shared names cut before the person's redaction (FR-011, lead addition 2026-12-25)

- Confirmed in code: `plainName` and `numbered` call `nameForProvider(name, PrivacyPolicy{})` and cut to 64 bytes
  (`src/ai/consent/sent_names.cpp:19-22, 26-30`); the person's policy is applied in `sanitizeRequest` after the request is
  built (`src/ai/consent/privacy.cpp:374-404`); personal terms match whole words only (`privacy.cpp:44-58`); with sharing on no
  alias replaces the cut name (`privacy.cpp:387`). With sharing off the cut name is aliased (`privacy.cpp:311-313`): safe.
- Decision: apply the policy before the cut inside the privacy layer, for cut names only, keeping today's cut. (Reviewer,
  2026-12-25, reversible: the word-boundary cut first planned here was dropped; it changed every long name's bytes without
  listed terms, against FR-011's unchanged-bytes rule and SC-003, and protected nothing that policy-first redaction leaves.)
- Rationale: only the privacy layer knows the policy; keeping `SentTrackNames` policy-free keeps the answer mapping identical
  on the request and ingestion sides.
- Alternatives: pass the policy into `SentTrackNames` at every caller (rejected: orchestration and ingestion do not have it,
  and two different sent names for one track would break the way back); word-boundary cut alone (rejected: a listed secret
  or term with a space can still be split); word-boundary cut in addition (rejected at review, see Decision).

## R6. Overlaps

- MG-4303 (private marks): owns route refusals; this feature relies on the refusal at `full_song_workflow.cpp:622-624`.
- MG-3551 (sent names) and MG-179/MG-611 (alias layer): used, not changed.
- MG-3817 (repair-turn location): its text changes; its spec folder is not edited (later change, cycle-time rule 8).
