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
   - The record is wrong too: `calls.jsonl` holds the fingerprint of the uncut text (`src/ai/api_verb_route.cpp:269`), and so does the kept candidate (`ai_verb_panel.cpp:555`).
   - The person is not told at the send. Only the provider window counts later "Text cut to fit: MODEL 1 of 3 requests" (`src/ai/consent/send_report.cpp:103-107`). That count is gone after a restart.
   - Replacements (paths, addresses, user name) are also made after the text was shown, so a shorter request can differ from the shown text as well.
   - Claude Code does not have this fault: the limit is raised to the size limit of the route and the window shows the text after the filter (`src/qt/cli_studio_route.cpp:42-49`, `357-364`).
2. **AI Regenerate, Vary and Revise send the real track names.** Confirmed. The names are written into the request (`src/orchestration/region_instructions.cpp:168-169`, `197`). The filter can hide names only when it is given the song's tracks, and this route does not give them (`src/gui/ai_connection.cpp:450-458`; `src/ai/consent/privacy.cpp:366`). **The same is true for AI verbs** on both connections (`verbs.cpp:478`, `483`).
3. **New: the same three actions are cut at 20,000 bytes as well.** One note takes about 124 bytes, so about 160 notes fill the message. A track of a normal song is often longer. The rest is cut in the middle of the data. The words of the person come after the notes, so they are lost first. The window shows the byte count and the fingerprint of the **uncut** text (`src/orchestration/contextual_actions.cpp:487`), and it never shows the text itself.
4. **New: "Share the title" and "Share track names" do nothing for a song.** The two switches are read only for the connection check of the provider window (`src/gui/provider_studio.cpp:972-974`), and that check holds no song. Every request about a song uses the fixed setting "do not share". So the roles never send a track name even if the switch is on, and AI verbs always send them even if it is off.
5. **New: "Show the payload before sending" also works only for that check** and for the batch of the same check (`provider_studio.cpp:602`, `1014-1016`; no other place sets `payloadApproval`). The guides describe it as a protection for every request.
6. **New: a role with tools can read the whole song.** The first text of a role holds findings, no notes. But most roles are offered `song.notes` (any track, any bars, 200 notes for each call) and `song.plan` (the plan of the whole song, with its **title**, `src/mgl/format.cpp:35`), and the lead composer also `chart.read` (the whole chart). See `src/orchestration/roles/role_tools.cpp:41-101`. A choice of tracks or bars does not limit these. The title in the plan is not hidden by the filter, which knows track names only.
7. **New: the text in the settings is wrong.** It says "Sent: a musical summary of the song ..." and "Not sent: the song title ... track names" (`src/ai/consent/privacy_summary.cpp:49-60`). The function that makes this summary, `minimalScoreContext`, is called by no route. The consent text of the provider ("A symbolic summary of the composition (sections, chords, notes; no audio)", `src/qt/consent.cpp:20`) does not name the whole song either.
