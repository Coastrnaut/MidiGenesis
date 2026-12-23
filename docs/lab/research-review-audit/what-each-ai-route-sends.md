# What each AI route really sends

Group R77. Plan committed 2026-12-23, 04:50 EST, before the results. By reading only: no MidiGenesis program is run and no provider is asked.

## Plan

- Product: `main` at `c5a5429958`. Guides: the same commit, and the local branch `fix/docs-against-program` at `829b11cde3`.
- Question: the privacy page says that a request holds "only the notes of the selected tracks in the selected bars" and that private tracks stay out. Is this true for each route?
- Method: find every place that calls a model connection (send, generate, tool loop, Claude Code process), and go back from there to the window, command or MCP call that starts it. Then read the function that builds the text.
- For each route: entry point, builder, content, what later turns or tools add, whether the exact text is shown first, how often consent is asked, and whether a limit on tracks or bars has any effect.
- What would prove the earlier finding wrong: a call of `buildScopedContext` or `buildBarDiffRequest` from any route, or a control that sets a private mark.
- Then: each sentence of the two guides that is wrong or missing, with a replacement; and the limiting code that no route calls.
- Words used: **read** = seen in the code; **by name** = found by a search for the name only; **inferred** = concluded, not seen.

## What the reading shows

Written before the table of the docs agent (`0e26e3bcd3`) was opened. Line numbers are those of `main` at `c5a5429958`. Everything here was read in the code. No request was made. Only the arithmetic of the 20,000 limit was repeated, on made-up text (`what_each_ai_route_sends_cut.py`).

**The answer in short.** The promise "only the notes of the selected tracks in the selected bars" is true for one group of routes: **AI Regenerate, Vary and Revise**. It is false for the tab **AI verbs** and for the roles with tools. Nobody can mark anything private.

1. **The text shown is not the text sent (AI verbs with the Claude API).** Confirmed. The panel shows the whole request (`src/gui/ai_verb_panel.cpp:412-414`). The route then sends it through a connection that is built without a privacy setting of its own (`src/gui/ai_connection.cpp:276-316`), so the usual limit of 20,000 bytes for each message counts (`include/midigenesis/ai/privacy.h:23`, `src/qt/provider_factory.cpp:413`, `src/ai/consent/privacy.cpp:57-64`, `379`).
   - The rules for the answer stand at the end of the request (`src/ai/verbs.cpp:717`). For a request over 20,000 bytes the end of the song **and these rules** are lost. The request is still sent and paid for.
   - The panel allows 400,000 bytes and says that "nothing is cut" (`include/midigenesis/ai/verbs.h:38`, `verbs.cpp:718-720`). The consent box says "Each request is shown before it is sent" (`src/gui/api_verb_transport.cpp:45`).
   - The record is wrong too: `calls.jsonl` holds the fingerprint of the uncut text (`src/ai/api_verb_route.cpp:275`), and so does the kept candidate (`ai_verb_panel.cpp:555`).
   - The person is not told at the send. Only the provider window counts later "Text cut to fit: MODEL 1 of 3 requests" (`src/ai/consent/send_report.cpp:103-107`). That count is gone after a restart.
   - Replacements (paths, addresses, user name) are also made after the text was shown, so a shorter request can differ from the shown text as well.
   - Claude Code does not have this fault: the limit is raised to the size limit of the route and the window shows the text after the filter (`src/qt/cli_studio_route.cpp:42-49`, `357-364`).
2. **AI Regenerate, Vary and Revise send the real track names.** Confirmed. The names are written into the request (`src/orchestration/region_instructions.cpp:168-169`, `197`). The filter can hide names only when it is given the song's tracks, and this route does not give them (`src/gui/ai_connection.cpp:450-458`; `src/ai/consent/privacy.cpp:366`). **The same is true for AI verbs** on both connections (`verbs.cpp:478`, `483`).
3. **New: the same three actions are cut at 20,000 bytes as well.** One note takes about 124 bytes, so about 160 notes fill the message. A track of a normal song is often longer. The rest is cut in the middle of the data. The words of the person come after the notes, so they are lost first. The window shows the byte count and the fingerprint of the **uncut** text (`src/orchestration/contextual_actions.cpp:487`), and it never shows the text itself.
4. **New: "Share the title" and "Share track names" do nothing for a song.** The two switches are read only for the connection check of the provider window (`src/gui/provider_studio.cpp:972-974`), and that check holds no song. Every request about a song uses the fixed setting "do not share". So the roles never send a track name even if the switch is on, and AI verbs always send them even if it is off.
5. **New: "Show the payload before sending" also works only for that check** and for the batch of the same check (`provider_studio.cpp:602`, `1014-1016`; no other place sets `payloadApproval`). The guides describe it as a protection for every request.
6. **New: a role with tools can read the whole song.** The first text of a role holds findings, no notes. But most roles are offered `song.notes` (any track, any bars, 200 notes for each call) and `song.plan` (the plan of the whole song, with its **title**, `src/mgl/format.cpp:35`), and the lead composer also `chart.read` (the whole chart). See `src/orchestration/roles/role_tools.cpp:41-101`. A choice of tracks or bars does not limit these. The title in the plan is not hidden by the filter, which knows track names only.
7. **New: the text in the settings is wrong.** It says "Sent: a musical summary of the song ..." and "Not sent: the song title ... track names" (`src/ai/consent/privacy_summary.cpp:49-60`). The function that makes this summary, `minimalScoreContext`, is called by no route. The consent text of the provider ("A symbolic summary of the composition (sections, chords, notes; no audio)", `src/qt/consent.cpp:20`) does not name the whole song either.

## The routes

Eleven routes send text to a model, and MCP returns text to an assistant. "Cut" is the limit of 20,000 bytes for each message. "Told" means told before or at the send.

| No. | Route and entry | Built by | What goes out | Added later | Exact text shown first | Consent | Cut at 20,000, and told? |
|---|---|---|---|---|---|---|---|
| 1 | Tab **AI verbs**, Claude API: `src/gui/ai_verb_panel.cpp:360`, `436` | `buildVerbRequest`, `src/ai/verbs.cpp:586` | The person's words; tempo, metre; every section and track name; the whole song as chart text (with its title and comment lines) or as plan or notes; locks; a loaded critique | Nothing | The text **before** the filter and the cut | Once for each song, model and cost limit | **Yes. Not told** |
| 2 | Tab **AI verbs**, Claude Code: `src/qt/cli_studio_route.cpp:337`, `560` | The same | The same | Nothing | Yes, after the filter | Once for each song; every send is shown | No. Too long is refused |
| 3 | **New song with AI** and the Brief tab: `src/gui/ai_new_song_window.cpp:63`, `src/gui/brief_editor.cpp:556` | The same, verb Create | The sentence and the brief | At most 2 repair requests with the AI's own chart and the errors | Yes for the first text; a repair shows its text under "Show details" | As 1 or 2; each repair is asked | As 1 or 2 |
| 4 | **Compose with AI** (Create page): `src/gui/ai_song_flow.cpp:161` | `llmPlanRequest`, `src/orchestration/llm_song_plan.cpp` | Prompt, genre, mood, key, tempo, metre, length, instruments, planned sections | One repair with the refused plan, or one continuation | No | For the session, or always | Yes. Not told |
| 5 | *Generate > Compose...*: `src/gui/mainwindow.cpp:1733` | `requestPlan`, `src/ai/ai.cpp:266` | The prompt and the list of engines | A second try with the error | No | For the session, or always | Yes. Not told |
| 6 | **AI Regenerate**, **Vary**, **Revise**: `src/gui/context_action_dialog.cpp:183` | `src/orchestration/contextual_actions.cpp:600`, `region_instructions.cpp:153` | The person's words; **real names** of the chosen tracks; their notes in the chosen bars, and notes that sound into them; chords, key, tempo, metre, constraints | Up to 8 equal requests | No: bars, tracks, note count, size and fingerprint only | For the session, or always | Yes. Not told |
| 7 | Roles of the Composer: `src/gui/mainwindow.cpp:522`, `src/orchestration/coordinator.cpp:482` | `askProvider`, `src/orchestration/roles/role.cpp:424` | Findings or a summary: bars, chords, section names. Track names are replaced | With tools: notes of any track, the plan with the title, the chart (lead composer) | No | For the session, or always | Yes, for the first text. A tool result is cut earlier, at 16,000 bytes (`include/midigenesis/ai/toolloop.h:70`). Not told |
| 8 | `midigenesis_ws studio critique run --provider local:...`: `src/cli/studio/studio_critique.cpp:150` | `src/orchestration/independent_critic.cpp:217` | Findings with real track names | Nothing found | No | "Always allow" recorded before | Yes. Not told. This computer only |
| 9 | `midigenesis_ws studio critique s5a`: `src/cli/studio/studio_critique_s5a.cpp:102` | The same file | The whole plan file and measured facts | Nothing found | Kept in `prompt.json` before the send | As 8 | No: limit raised (`src/cli_ws/studio_host.cpp:672-679`). This computer only |
| 10 | Song batches, window and `midigenesis_ws factory run`: `src/qt/factory_cli_route.cpp:33` | `src/ai/factory/factory_run.cpp:67` | Brief, instructions, example chart; no song of the person | Repeats not read in full | Readable for each song; the plan is approved once | Once for the plan | No: limit raised to 1 MiB |
| 11 | Connection check and its batch: `src/gui/provider_studio.cpp:577` | The same file | One fixed sentence | Nothing | Yes, when the box is ticked | For the session, or always | Has no effect |
| 12 | MCP servers: `src/mcp/tools/`, for example `song_workspace_tools.cpp:104` | Each tool | What the assistant asks for: title, real track names, section names, notes, the whole score | Every further call | No | None in MidiGenesis; the assistant's own program asks | No shared filter and no cut at 20,000. Paths and addresses are replaced in names (`src/ai/consent/sent_names.cpp:78`). The whole score of `song.read` goes out unchanged, with all project fields such as author and comments (`song_workspace_tools.cpp:104`, `src/core/score.cpp:206`) |

A choice of tracks or bars limits the notes only on route 6. On routes 1 and 2 it names the target, and the whole song goes anyway.

**What the records say about a cut.** Nothing. The record of each exchange takes its fingerprint before the filter (`src/ai/consent/audit.cpp:371`; the order is in `src/qt/provider_factory.cpp:416-440`), so it can differ from what was sent. Only the count in the provider window shows a cut, and only until a restart. It does not cover the command line.

**No route found:** album, templates, extension, workbench and the other `studio` commands (by name: no send call; the `studio` commands accept only offline, mock and replay, `src/cli/studio/studio_provider.cpp:317-327`).

## The table of the docs agent, row by row

Checked: `docs/guides/privacy-security.md` at `0e26e3bcd3`, and the newer branch head `e98d2f80de`, where the table is the same.

| Row or sentence | Verdict | Why, and the replacement |
|---|---|---|
| "You cannot mark tracks or bars as private" | Right | No control sets a mark |
| **AI verbs**: Ask, Section edit, Global change: what is sent | Right, not complete | Comment lines of the chart go too (`verbs.cpp:617`), and a loaded critique. Add: "also the comments in its chart text and a critique that you loaded" |
| The same row: "Yes, always" | **Wrong for the Claude API** | Replace: "With Claude Code: yes, exactly. With the Claude API: you see the text before replacements and before the cut at 20,000 bytes" |
| **AI verbs** Create, **New song with AI** | Right, not complete | Add: "If the chart has errors, at most two repair requests with the AI's own chart. You are asked before each" |
| **Compose with AI**, *Generate > Compose...* | Right, not complete | Add: "and, after a refused answer, one more request with the reasons. For **Compose with AI** it also holds the refused plan" |
| **AI Regenerate**, **Vary**, **Revise** | Right, not complete | Add: "The names are the real names, also when **Share track names** is off. Notes that sound into the chosen bars are sent too. A request over 20,000 bytes is cut, about 160 notes; you are not told" |
| Roles of the Composer | Right, not complete | Add: "The lead composer can read the whole chart, without its comments" |
| "Do not use the tab **AI verbs** for a song that you do not want to share" | Not complete | Add: "and clear **Let the AI use musical tools**, or keep the roles offline" |
| "With Claude Code, the text in the last window ... is exactly what goes out" | Right | `cli_studio_route.cpp:357-364`. Batches are approved once for the plan, as the page says later |
| "a text over 20000 characters is cut there. The model then does not get the end of a long song" | **Not complete** | Replace: "a text over 20,000 bytes is cut there. The model then gets neither the end of the song nor the rules for its answer, which stand last. The request still costs money. The tab does not tell you. The same limit holds for **Compose with AI**, *Generate > Compose...*, **AI Regenerate**, **Vary**, **Revise** and the roles" |
| "Not sent by any of these actions: ... project details such as author and comments" | **Wrong for chart comments** | Replace: "the project's author and comment fields. Comments inside a chart text are sent by **AI verbs**" |
| Missing: song batches | Missing | "Song batches: the brief, the instructions and an example chart; no song of yours. You approve the plan once and can read each text" |
| Missing: the two critique commands | Missing | "`midigenesis_ws studio critique run` and `studio critique s5a` with a local model: findings with track names, or the whole plan file. They go only to this computer" |
| Missing: MCP | Missing | "An assistant that you connect over MCP can read titles, track names, all notes and the whole score. MidiGenesis does not ask you first and does not show you the text. It replaces file paths and e-mail addresses only in names. When the assistant asks `song.read` for the whole score, everything goes out unchanged, also the author and comment fields. What the assistant sends on is decided by its own program" |
| Missing: the switches | Missing | "**Share the title** and **Share track names** in the provider studio act only on **Check status** and the test batch, which hold no song" |

Count of the 15 rows: 2 right, 5 right but not complete, 2 not complete, 2 wrong, 4 missing.

## Sentences on `main` to correct

Most are already replaced on the branch; the column says so.

| Place on `main` | Fault | On the branch |
|---|---|---|
| `privacy-security.md:48-49` ("you see the exact bytes") | True only for the check and its batch | Corrected |
| `privacy-security.md:70-76`, `278-286` (Sent, Not sent) | True only for route 6, and there the track names are sent | Corrected, with the gaps above |
| `ai-composer.md:128`, `372` (Seeing the payload) | As the first row | Corrected |
| `ai-composer.md:576` ("each turn is capped") | Does not say that the person is not told | Open. "each turn is cut at 20,000 bytes, except with Claude Code and in song batches; you are not told at the send" |
| `ai-composer.md:1079-1081` (minimal summary) | No route sends it | Corrected |
| `ai-composer.md:1093-1106` (`buildScopedContext`, wider context, private) | No route uses it | Corrected |
| `ai-composer.md:1291-1297` ("What is sent and to whom") | The text in the program is wrong | Corrected, but it names only **AI verbs**. Add: "**AI Regenerate**, **Vary** and **Revise** send track names and notes, and roles with tools can read notes and the title" |
| `ai-composer.md`, "Claude Code over MCP" and `docs/mcp/README.md` | Nothing says that song content leaves through the assistant | Open. Use the MCP text above |

## Limiting code that no route uses

| Code | What it would do | Who calls it |
|---|---|---|
| `buildScopedContext`, `src/ai/consent/context_scope.cpp:64` | Only the chosen bars and tracks; private marks | `buildBarDiffRequest` and `excludedBars` only |
| `buildBarDiffRequest`, `src/ai/bar_diff_request.cpp` | Only the changed bars | Nobody |
| `excludedBars`, `src/ai/consent/excluded_bars.cpp:32` | Lists the bars kept back | Nobody |
| `minimalScoreContext`, `src/ai/consent/privacy.cpp:133` | Summary without title and names | Nobody outside its own folder |
| `buildTaskContextFor`, called in `src/orchestration/provider_handoff.cpp:85` | Context for one task | The hand-over preview; it is not sent as far as read |
| Statistics-only tools, `src/orchestration/roles/role_tools.cpp` | Roles see numbers, no notes | No window control; only a `studio` command that cannot send |
| `criticDiffRequest`, `src/orchestration/prompt_kit.cpp:793` | The plan of the song for the critic | The critic, but no product path fills in the plan |

## Proposals for engineering

Each is a proposal. The lead decides.

1. **Never cut in silence.** On routes 1 and 3 to 8 (route 3 only with the Claude API), refuse a text over the limit before the send, or raise the limit as routes 2, 9 and 10 do. Test: a chart song of 30,000 bytes over the Claude API is either refused with a code and no booking, or the adapter gets the FORMAT part.
2. **Show what is sent.** On routes 1 and 3, make the preview after the filter, as Claude Code does. Test: a song with an e-mail address in its title shows `[email]` in the preview, and the preview equals the text at the adapter.
3. **Fingerprint what is sent.** Keep the fingerprint of the filtered text beside the present one. Test: the two differ for that same song.
4. **Honour the two switches, or remove them.** Give routes 1, 2 and 6 the song's tracks, and give the saved setting to every connection. Editing needs names that can be mapped back, so the answer must be translated too. Test: with the switch off, a track called "Anna demo" is not in the text at the adapter on any route.
5. **Hide the title in `song.plan` and `chart.read`** when the title is not shared. Test: the tool result does not hold the title.
6. **Clean the whole score of `song.read`** in the same way as the short answers, or say in the tool text that it is unchanged. Test: a project whose author field holds an e-mail address does not show it in the answer.
7. **Correct the text in AI settings and in the consent question** for each route. Test: the text for the tab **AI verbs** names title, track names and notes.

## Checks and limits

- Read in the code at `c5a5429958`: routes 1 to 11 and the MCP tools named. By name only: that no other place sends, and that MCP has no shared filter.
- Not run: no program, no provider, no test. The cut was repeated with a small script on made-up text only. Whether a real request over the limit fails in practice is **open**.
- Not read in full: repeats in song batches, every MCP tool, and the developer program `tests/tools/real_validation.cpp`, which is not shipped.
- How often a real song passes 20,000 bytes is **open**. Of 85 chart-like files on `main`, 6 are over 19,000 bytes, but many are only parts of songs.

## Second reading by the research lead (2026-12-23, 05:22 EST)

Read again in the code of main c5a5429958 and confirmed: the cut without a message at the send (points 1 and 3), the real names in AI Regenerate, Vary and Revise and in **AI verbs** (2), the two switches that only the connection check reads (4), the tools of the roles (6), and the whole score of `song.read` (route 12).

- The switches exist a second time in the window that shows the check's text (`src/gui/payload_inspector.cpp`). That is the same check, so point 4 stands.
- **A correction of my own:** I had told engineering that nothing reports a cut. The provider window does count cut texts (`send_report.cpp:103-107`), until the program is closed. At the send there is no message, and the stored records say nothing.
- **Papers:** AI Regenerate, Vary and Revise sent real names at the pin f30c9b8d and in the frozen build 3190b5597e too. The technical report (two places) and the manuscript (one place) now say so.
- Not read again: the row for song batches, points 5 and 7, and the row by row check of the guide.

## Ruling: what may change in `song.read` and in the text of Regenerate, Vary and Revise (MG-4322, MG-4315, MG-4323)

Research lead, 2026-12-23, 05:28 EST. Question from engineering. Read in the code of main and in the tests; nothing was run.

**Which records use them?**

- `song.read` with `include_score`: only experiment E06 (`scripts/experiments/e06/analysis.py:64`). Its result comes from the frozen build and has its own files; the papers cite it. E35 names the tool but stores no answer. The runs of R7 ask without the score.
- The text of Regenerate, Vary and Revise: no experiment and no pinned output found.
- So no recorded result changes. The stored files of E06 stay as they are.

**A danger in MG-4322.** An assistant reads the whole score, changes it and sends the whole score back. `song.propose` stores what it gets, with the project fields (`song_workspace_tools.cpp:120-140`, `score.cpp:419`). If `song.read` leaves out or replaces the author, a comment or a name, the candidate loses the real one, and the song loses it when the person accepts. A chart song also keeps its chart text and the hash of it in these fields (`chart_project.cpp:123-125`); a changed comment would no longer fit the hash.

**Rules for `song.read`**

1. Reading and sending back without a change gives a candidate with the same content hash as its base. Test with a song that has an author, a comment with an e-mail address, a track with a private name, and with a chart song. Plant: one replaced field.
2. First step: the score stays as it is, and the tool text and the guide say what it holds.
3. If fields are left out later, they are left out as whole fields and named in a list. `song.propose` then takes the missing ones from the base version. No text inside the score is ever replaced by a placeholder.
4. For a song without such fields the answer stays the same, byte for byte (E06).

**Rules for Regenerate, Vary and Revise**

5. Replace the names at the send, as the roles do (attach the song's tracks to the request), not where the text is built. A saved request compares its fingerprint with the text built now (`revision_request.cpp:407`). A change there would make every saved, unsent request invalid.
6. The old fingerprint keeps its meaning. The fingerprint of the sent text gets a field of its own.
7. The answer's names are translated back before the check. Test with two tracks of the same role, and with a track that is really called "bass 1".
