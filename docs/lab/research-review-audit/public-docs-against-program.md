# Do the public documents describe today's program?

RP-735, group R62. Plan committed 2026-12-23 02:11 EST, before the results. By reading only: no program was run and nothing was built.

## Method (fixed before the results)

- **Build.** Documents and code are both read at main 86b04d6225 (2026-12-23).
- **Texts.** README.md, CONTRIBUTING.md, docs/README.md, docs/cli/README.md, docs/guides/*.md, docs/mcp/README.md, docs/mgl/README.md,
  docs/architecture/README.md and examples/README.md. Not `docs/mgl/chart.md` (group R60), not `docs/lab`, not `specs`.
- **What counts as a statement.** A sentence about a command, an option, a default, an exit code, a file that is written, a limit, a provider or consent.
- **Two passes.** First by name: every command and option in the documents is looked up in the program's option tables, and every option in the
  tables is looked up in the documents. Then by meaning: the statements about network use, cost, consent, overwriting, deletion, defaults and exit codes
  are read against the code that does the work.
- **Verdicts.** *Right*, *wrong*, *was right before* (with the commit that changed it), *missing* (the program has it, no document names it).
- **Rank.** A: a reader who follows the text loses work or sends something unasked. B: a command that fails. C: the rest.
- **Planted check.** One true and one false made-up statement go through the same reading:
  P1 "`midigenesis render` can move a loop up or down with `--transpose`"; P2 "`midigenesis export` replaces an existing bundle without asking".
- The documents are not edited here. Proposals only.

## Short result

Seventeen passages are wrong today: five at rank A, one at rank B, eleven at rank C. Nine of them were right when they were written and the program moved on.
Two behaviours at rank A and a list of options are named in no document. Every other command and option that the documents name was found in the
program. Most rank A errors have one cause: the Claude Code route (December 2026) was added to the program, and the general sentences about
network, consent and stored text were not changed with it.

Short names below: **CLI** = docs/cli/README.md, **MCP** = docs/mcp/README.md; `ai-composer`, `privacy-security`, `professional`, `quickstart` and
`troubleshooting` are the pages in docs/guides. Line numbers are those at 86b04d6225.

## Rank A: the reader loses work, or something is sent or kept that they did not expect

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| A1 | CLI:5-9 "every command below works offline"; "All of them work offline: they make no network connections and never contact" a model. Again at CLI:3008-3010, 3914, 3939-3940, 4106 and 4378-4382 ("Nothing connects to a network") | `midigenesis_ws factory run`, `rerun` and `interleave` with a `cli` arm start Claude Code and send (`src/cli_ws/factory_host.cpp:1-7`). `studio critique s5a` and `studio critique run --provider local:qwen` send to a model server on this computer (`src/cli_ws/studio_host.cpp:13-17`, `src/cli/studio/studio_critique_s5a.cpp:1-15`). The same document describes both at CLI:695-763 and 3159-3190. | was right before (`cea688e223`, 2026-12-17, for the factory) | "The three command lines work offline unless you ask for a model. `midigenesis_ws factory run`, `rerun` and `interleave` with a `cli` arm send to Claude through Claude Code, after `factory consent`. `studio critique s5a` and `studio critique run --provider local:qwen` send to a model server on this computer, after your recorded consent. `midigenesis` never connects." Shorten the other six places to a link to this sentence. |
| A2 | CLI:4302-4304: on a folder without a workspace `compose` stops with `ws.service.no_workspace` and leaves two files behind; "delete that folder and run `create`" | It refuses before it opens anything, with `ws.cli.not_found` or `ws.cli.not_workspace`, exit 3, and creates nothing (`src/cli_ws/ws_cli.cpp:636-649`). A reader who follows the text deletes a folder that may hold other files. CLI:2960-2963 has it right. | was right before (`7598b3ebce`, 2026-12-06) | "`compose` needs an existing workspace: create it first. On a missing folder or a folder without a workspace it stops with `ws.cli.not_found` or `ws.cli.not_workspace` (exit 3) and leaves the folder as it was." |
| A3 | troubleshooting:230-233: if the docks become unusable, delete the registry key `HKEY_CURRENT_USER\Software\MidiGenesis\MidiGenesis Studio` | That key holds every setting of the studio, not only the layout: request, token and cost limits (`src/qt/studioprefs.cpp:84-104`), the provider choice, key bindings (`src/gui/keymap.cpp:311`) and the recent songs (`include/midigenesis/shell/start_screen.h:17`). Without them the limits return to 0, which means unlimited (`include/midigenesis/qt/studioprefs.h:30-32`). The layout itself is only `window/...` (`src/gui/mainwindow.cpp:1325-1332`, `src/shell/integration.cpp:84`). | wrong | "If the docks become unusable, close the studio and delete only the subkey `window` under that key. Do not delete the whole key: it also holds your spending limits, provider settings, keyboard shortcuts and recent songs." |
| A4 (the place of the files is corrected in A14) | privacy-security:160-161 and 367-368 "Prompt and answer text is stored only when you switch transcripts on, and then redacted"; ai-composer:158 and 417 the same; ai-composer:1150 "What MidiGenesis keeps. Nothing by default." | With Claude Code every answer is written as plain text into the song folder, `provider/claude-cli/replies/call-N.txt`, with one line per call in `calls.jsonl` and, after a failure, the raw stream (`src/qt/cli_studio_route.cpp:93-111`, `125-127`, `591-617`). The factory keeps `reply.txt` for each answered attempt (`src/ai/factory/factory_run.cpp:741`). No switch turns this off in the code read. Archives and backups are made from the database, so they leave the files out (`src/workspace/archive.cpp:404-405`); a copy of the song folder carries them. | was right before (`7a3e0c9dba`, 2026-12-14) | "Prompt and answer text of the Claude API and of local servers is stored only when you switch transcripts on. Claude Code is different: each answer is kept as plain text in the song's folder `provider/claude-cli/replies`, whatever the transcript setting. Delete those files if you do not want to keep them, and before you give somebody a copy of the folder." |
| A5 | privacy-security:475-476 no provider is contacted until you "approve the request (consent gate and payload preview ...)"; 495-496, 526 and 563 never sent: "requests you did not approve" | Consent is given for a destination and a model, for the session or for good; after that requests go without a further question. The approval of each request is a setting that is off by default (`inspectPayload = false`, `include/midigenesis/qt/studioprefs.h:36`). A tool loop sends several requests. ai-composer:362-371 has it right. Only the Claude Code route asks before each send. | wrong (too broad) | "No provider is contacted until you configure one and allow that destination and model. After that, requests go without another question. To see and approve each request before it is sent, tick **Show the payload before sending** in the provider studio." |

**Missing, rank A**

| No. | What no document says | Code | Proposed sentence |
|---|---|---|---|
| M1 | The file options of `midigenesis` replace an existing file without asking: `generate --out` and `--project`, `render --out` and others. A replaced `.mid` or `.wav` leaves no copy (`src/midi/smf.cpp:1087-1098`); a replaced `.mgproj` leaves a backup copy (`include/midigenesis/core/project.h:37`). `export`, `midi-export` and `midigenesis_ws export` refuse instead, so a reader will expect the same here. | `src/cli/main.cpp:796`, `:831`, `:1205` | After CLI:2373: "`--out` and `--project` of `midigenesis generate` and `render` replace an existing file without asking. Only a project file leaves a backup copy. `export`, `midi-export` and `midigenesis_ws export` refuse an existing target." |
| M2 | No guide says how the studio works with Claude Code: that it is off by default, that consent is per project, program version and model and stays after a restart, that every send is shown first, that it stops at a usage limit, what it keeps (A4). The guides only name it in the counts at privacy-security:78-83. The list "What providers say they keep" (98-106) and the table of what is kept (85-91) leave it out. | `src/gui/cli_route_settings_panel.cpp:31-90`, `src/qt/cli_studio_route.cpp:290-311` | A short section "Claude Code (subscription)" in privacy-security and ai-composer. The program's own consent text (`cli_studio_route.cpp:290-300`) is accurate for sending and can be reused, with the sentence of A4 added. |

## Rank B: a command that fails

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| B1 | professional:1002 "`midigenesis studio song replay --input SONG --json`" | `midigenesis` has no command `studio` (dispatch in `src/cli/main.cpp`; no such name). The family belongs to `midigenesis_ws` and `midigenesis_studio_core`, as CLI:3942-3949 says. | wrong | "`midigenesis_ws studio song replay --input SONG --json` makes every version ..." |

## Rank C: the rest

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C1 | CLI:3690 "A number has the same meaning (key) wherever it is used", with the table at 3692-3704 (and again at 4050-4061): `midigenesis` never exits 1 or 7, `midigenesis_ws` never 9 | `midigenesis` exits 7 for refusals (`src/cli/main.cpp:3251`, `src/cli/factory_batch_cli.cpp:39`; CLI:935-936 says so for `memory check`) and 1 when `export-guided` is cancelled (`main.cpp:3153`, `3156`, `3166`, `3169`; CLI:2355). `factory` uses 3, 4 and 5 for a cell uncertain or failed, paused and stopped (CLI:725-727). `midigenesis_ws compose --time-limit` exits 9 (`ws_cli.cpp:2116`; CLI:2923). | wrong (too broad) | "The numbers usually have the meaning below. Exceptions: `export-guided` exits 1 when you cancel, `factory` uses 3, 4 and 5 for an uncertain or failed cell, paused and stopped, and `midigenesis_ws compose --time-limit` exits 9 when the time is up." Set "yes" for 7 under `midigenesis` and for 9 under `midigenesis_ws`. |
| C2 | CLI:3697: 3 = file missing or unreadable, for `midigenesis` too | `render`, `export --dir`, `av`, `shape`, `beat-feel`, `bass-lag`, `kick-lock`, `harmonize`, `restyle` and `song-from-source` answer 4 for every load failure, a missing file included (`main.cpp:1160`, `1199`, `1397`, `1435`, `1829`, `1952`, `2034`, `2115`, `2184`, `2249`, `2299`). `analyze`, `export --out`, `export-guided` and `midi-export` answer 3 (`:969`, `:1333`, `:3110`, `:3184`). | wrong | Better mended in the program. Until then: "Some commands, `render` and `export --dir` among them, exit 4 also for a file that is missing." |
| C3 | professional:194-196: at the recovery question "**No** discards the journal" | No, Escape and closing keep the journal and offer it again; only Discard deletes it, after a second question (`src/gui/mainwindow.cpp:772-776`). troubleshooting:208-212 has it right. | was right before (`cc35ae755d`, 2026-12-19) | "**Yes** restores the newest valid snapshot; **No** keeps the journal and asks again at the next start; **Discard** deletes it after you confirm." |
| C4 | CLI:3235 and 4022: `studio consent record` is "stored in the song"; 3234 lists only the song's own records | Consent is kept in a file for the user; the song holds only an anchor (`src/cli/studio/studio_provider.cpp:883-891`). CLI:4425-4436 has it right. | was right before (MG-896) | Take the text of the program: "record consent for one provider scope; only with --i-agree (non-interactive, stored in the per-user consent store for this song)", and the matching text of `consent show`. |
| C5 | CLI:913-914: the revision store "is a library for now"; its commands come later | `midigenesis revisions` exists (`src/cli/main.cpp:279`) | was right before (`ea164d7df2`, 2026-12-16) | "The revision store behind private selections ... is used through `midigenesis revisions`." |
| C6 | privacy-security:367-380, second table of "the exact JSON fields written" | Leaves out `capability_fingerprint`, `effort_sent`, three optional audit fields and several fields of the wire log. The first table (166-173) has them (`include/midigenesis/ai/audit.h:41-52`). | was right before (`c5ff9aac9b`, 2026-12-11, for the first field) | Delete the second table and link to the first. |
| C7 | quickstart:582-583 "the MIDI writer (SMF export version 2)" | The version is 3 (`include/midigenesis/midi/smf.h:108`). professional:291 has it right. | was right before (`63cd34150c`, 2026-12-04) | "the MIDI writer (since SMF export version 2) ends the earlier note ..." |
| C8 | MCP:15-16 and 395-396: `midigenesis_mcp` "reads only the workspace roots named with `--root`" | It also reads the memory folder named with `--memory-root` or `MG_ROOT` (`src/mcp/main.cpp:141-142`). MCP:167-170 says so. The usage lines at MCP:22, 189 and 402 leave the option out; the program's own usage has it (`main.cpp:59`). | wrong (too broad) | "... reads only the workspace roots named with `--root` and, for `memory.check`, the memory folder named with `--memory-root` (else `MG_ROOT`)." |
| C9 | CLI:2915-2930, table of the `midigenesis_ws` commands | Leaves out `check-archive` and `reference`, which CLI:4123 and 4125 list | wrong (incomplete list) | Add the two rows, or keep one of the two tables. |
| C10 | CLI:2349, the row of `export` | Leaves out `--replace`, the only way to write over an existing bundle (`src/cli/main.cpp:241`, `1241-1243`) | wrong (incomplete row) | Add `[--replace]` and "an existing bundle is refused unless you add `--replace`". |
| C11 | professional:465-466, exit codes of `midi-export`: "3 I/O, 4 input not readable" | A missing or unreadable input exits 3; 4 is for a file that cannot be parsed (`src/cli/main.cpp:3184`) | was right before (`7598b3ebce`, 2026-12-06) | "Exit codes: 2 usage, 3 I/O (also an input that is missing or cannot be read), 4 an input that cannot be parsed, 5 invalid map/lanes/composition." |

## Options and commands that no document names

Each is in the program's help or option table (`src/cli/main.cpp` unless another file is named). None is urgent.

- `generate --read-back` (:235); `analyze --range-profile-file` (:157, not in the help either); `suggest --score-batch` and `--midi-dir` (:260);
  `chart check --identity` (:265); `chart-patch-profile` (:273); `aliases --profiles` (:291); `seam-preview --seam` (:312).
- `export --roundtrip-report`, `--length-report`, `--ai-disclosure`, `--plan-marks` (:241); `midi-export --plan-marks` (:274).
- `factory ask --sentence`, `factory plan --cap-usd-eq` and `--cell-worst-usd-eq`, `factory ... --claude PATH`, `factory interleave --order`
  (`src/cli/factory_batch_cli.cpp`, usage text).
- `lanes --color` and `--description`; `lifecycle --reserve` and `--tokens`; `listen --repeats`; `memory --note` and `--supersede`;
  `recipes --use-case`; `revisions --generation` and `--holder`.
- `provider-calls.jsonl` in the application data folder is described at troubleshooting:84-91, but not in the table of what is kept at privacy-security:85-91.

## The program's own help is behind too

- `src/cli/main.cpp:232` says exit 2 covers an unknown name. An unknown preset, strategy or role exits 5 (`:742`, `:1690`, `:1781`). The document (CLI:3706) is right.
- `src/cli_ws/main.cpp:3` says that only `studio critique s5a` uses the network, and the usage text of `midigenesis_ws` says "offline" (see A1).
- The usage text of `midigenesis_ws_mcp` leaves out `song.export` and `song.compose_draft` (`src/cli_ws/mcp_main.cpp`, `usage()`); MCP:205-207 names both.

## Checked and right

- **Planted statements.** P1 came out right (`src/cli/main.cpp:169`, `:240`). P2 came out wrong, as it should: an existing bundle is refused
  with `bundle.exists` unless `--replace` is given (`src/export/package.cpp:1432`, `src/cli/main.cpp:1241-1243`).
- **By name.** The index of `studio` commands and the program's catalog both hold the same 199 names. All commands of `midigenesis_ws` that the documents
  name exist. All options named in the guides and in the MCP, MGL and architecture pages exist, apart from options of developer tools and of other
  programs (`mg_repo_check`, `real_validation`, `cmake`, `claude`), which were not looked up.
- **Numbers.** Checkpoint every 10 s (2 to 60); 16 tools for each role, 20 strict tools, 4 calls for each role, 32 calls for a song; 8 recent songs; rate
  limit 2 retries and 60 s; 39 baseline metrics; workspace schema 11; factory jobs 1 to 16 (default 8), pause limit 95 %, consent 24 h, retries after 3, 30 and 60 s;
  the default parameters for Claude (8,192 output tokens, effort medium, 120 s, 50 requests and 2,000,000 tokens for a session). No model id with a version and no price is built in.
- **Behaviour.** An unknown option exits 2; `compose` limits; the seven questions of `export-guided`; `midi-export` on an existing folder; the look for a local
  model server when the AI settings are opened (README.md:21-22, `src/gui/ai_settings_page.cpp:352`); the grants of both MCP servers.

## Not read, or open

- docs/mgl/chart.md (group R60), docs/mgl/grammar.md, docs/licenses, scripts/README.md, scripts/experiments/README.md, resources/factory/guides.
- Only by the names of commands and options, not by meaning: CLI:421-594, 916-2233, 2460-2775 and 3431-3676; docs/guides/build.md and engines.md; docs/mgl/README.md;
  docs/architecture/README.md; ai-composer from line 880; professional from line 700; MCP from line 460; CONTRIBUTING.md.
- The counts in README.md (strategies, profiles, metrics, tools, constructs) are written by a checker and were not counted again.
- Statements about what providers keep were not compared with the providers' pages.
- Open: whether each Claude Code call also adds a row to the project's audit (privacy-security:150). The code for this was not followed.
- Nothing was run, so every verdict rests on reading. A test may exist that a reader of the code would not expect.

## Second reading by the research lead (2026-12-23, 02:25 EST)

A1 to A5, M1, B1, C2 (`midi-export`, `export-guided`), C3 and C11 were read again in the documents and the code: all confirmed. Three were also tried on 1996e5c352, on test files:
- **M1:** `generate --out` and `render --out` each replaced a text file of the same name, with exit code 0 and no word about it.
- **A2:** `compose` on a folder without a workspace stopped with `ws.cli.not_workspace`, "nothing was created"; the one file in the folder was still there.
- **B1:** `midigenesis studio song replay` prints only the general help.

**To A4:** the text a person agrees to before the first Claude Code call (`cli_studio_route.cpp:290-300`) doesn't say either that the answers stay in the song folder. That sentence belongs there too. It is
product text, so engineering and the owner decide.
The other C items rest on the first reading.

## Second part: the passages read by name only (R63)

RP-735, group R63. Plan committed 2026-12-23, before the results. By reading only, documents and code at 86b04d6225 as above; same verdicts and ranks.

- **Order.** First every sentence in the unread parts about deleting, overwriting, sending, storing, cost and limits, or with "never", "always", "every", "only", "nothing".
  Then by meaning: the factory part of the CLI page, the rest of ai-composer and professional, then a sample of the review commands. Last the open question about the audit row.
- **Planted check.** P3 (true) "`midigenesis midi-export FILE --preview` writes no file"; P4 (false) "`midigenesis restyle --out` refuses when the named file already exists".

### Short result of the second part

Seventeen more passages are wrong today: six at rank A, none at rank B, eleven at rank C. Eight of them were right when they were written. Three behaviours at rank A and
one at rank C are named in no document. Most of the new errors have one cause: a protection was built and tested, and the page describes it, but the program does not
switch it on. That holds for the removal of old transcripts (A7), the spending limits on Generate > Compose (A8), the sandbox (A10), the audit rows (C12), the project
transcripts (C13), the audit files (C14) and the stored pauses (C15). For each of these someone must choose: switch it on, or change the text.

**The open question of the first part.** A Claude Code call adds no row to the project's audit. The route builds its request with the program, the privacy filter and
nothing else (`src/qt/cli_studio_route.cpp:551-556`), and the layer that writes the row is added only when it is asked for (`src/qt/provider_factory.cpp:422-432`). The call leaves
one line in `calls.jsonl` (`cli_studio_route.cpp:617`). The other studio routes write no audit row either (C12).

### Rank A of the second part

Each was read a second time at its source before it was written down.

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| A6 | ai-composer:1156 "In "local only" mode a remote provider is refused before any connection"; privacy-security:554 "use MidiGenesis "local only" mode to refuse remote endpoints" | Local only refuses the Claude API and remote servers (`src/qt/netpolicy.cpp:134-135`), but not Claude Code. That route asks one question only: is the stored mode Offline (`src/gui/ai_connection_wiring.cpp:165-168`, `src/qt/cli_studio_route.cpp:321-331`, `448`)? Its own refusal text tells the reader to choose "Local only or Approved remote" to use Claude Code again. So in Local only mode the text still goes to Claude, after consent and a click on Send. | was right before (`7a3e0c9dba`, 2026-12-14, brought the route; `d0405f8a6c`, 2026-12-22, made it honour Offline only) | "Local only refuses the Claude API and servers on other computers. It does not stop Claude Code: choose Offline, or do not choose Claude Code in the AI settings." Whether Local only should stop Claude Code too is a question for the owner. |
| A7 | ai-composer:1150-1152: with transcripts on, "entries older than the retention are purged"; privacy-security:122-123 "kept 1 to 365 days when enabled" | Nothing removes them. The function that does it (`src/qt/transcripts.cpp:70-84`) is called nowhere in `src`, only in tests. The files stay until the button **Delete all transcripts** is used. The provider studio itself shows "kept for N days" (`src/gui/provider_studio.cpp:764`). What is stored is little: only the connection check writes there (`:1068`), not the work on a song. | wrong | Better mended in the program (remove old entries when the provider studio opens). Until then: "With transcripts on, the provider studio keeps the text of its connection checks. Old entries are not removed by themselves: use **Delete all transcripts**." |
| A8 | ai-composer:1338-1339 "Every request first reserves its worst-case cost in the song workspace ... If a limit could be crossed ... nothing is sent"; ai-composer:387-391 the same for "every attempt" with a workspace project; ai-composer:39 "Requests are limited by count, tokens, cost, time and rate" | **Generate > Compose** with Claude or with a model server builds its request without the limits of the provider studio and without the song's ledger: only prices are passed on (`src/gui/mainwindow.cpp:1772-1779`, `1846-1851`; without limits every limit is 0, which means unlimited: `src/qt/provider_factory.cpp:278-283`, `include/midigenesis/ai/budget.h:96-103`). With Claude only the number of requests per session from the Models panel counts (`mainwindow.cpp:1744-1748`). The Create page and the composer session do use both (`src/gui/ai_connection.cpp:304`, `mainwindow.cpp:557`). Claude Code has its own usage stop and no reservation. | wrong (too broad) | "Requests from the Create page and the composer session first reserve their worst-case cost in the song. **Generate > Compose** does not: your token and cost limits are not checked there and its use is not entered in the song. Claude Code stops at its own usage limit instead." Better: pass the limits there too. |
| A9 | The passages of A4 ("Prompt and answer text is stored only when you switch transcripts on") | Also untrue without Claude Code. Each request from the Create page or the quick start is stored in the song as prompt history, and without that record nothing is sent (`src/gui/brief_panel.cpp:276-280`, `src/gui/quick_start_wizard.cpp:352`). A refused plan's text is stored in the song too (`src/orchestration/llm_song_plan.cpp:992-1008`). architecture:759-760 and ai-composer:1381 say so; the privacy page does not. | was right before (`881f269f8e`, 2026-12-03, for the refused plan) | Add to the sentence proposed at A4: "Your own requests are kept in the song as prompt history, and so is the text of a plan that was refused. You can delete a request in the History tab." |
| A10 | architecture:619-620 "experimental generators run in an AppContainer sandbox without network, loopback or user-file access" (under "Worker extensions"); engines:585-586 "Experimental algorithms from the discovery lab run in an AppContainer/Job Object sandbox" | The sandbox (`src/qt/sandbox.cpp:65`) is started by tests only; nothing in `src` calls it. An extension that you enable is started as an ordinary program (`src/qt/extensions.cpp:52-56`, `src/qt/worker.cpp:78-99`). On Linux and macOS its network is blocked; on Windows it is not (`include/midigenesis/core/net_isolation.h:7-9`), and on no platform does this code limit the files it can read. | wrong | "An extension is a separate program and runs with your own rights: it can read your files. On Linux and macOS it has no network; on Windows it has. Enable only extensions you trust. The AppContainer sandbox is built and tested, but no part of the studio uses it yet." |
| A11 | privacy-security:143 and 350, ai-composer:764-767 "Which key is used: your explicit choice, then the first key-file account, then the Credential Manager key" | True for **Generate > Compose**, the composer session and the status check (`src/gui/panels.cpp:1187-1194`). The Create page always takes the Credential Manager key and never looks at the key file or at the account you chose (`src/gui/ai_connection.cpp:278-284`, `src/qt/credentials.cpp:116-131`). With both present its requests are billed to the other account, and no text says so; with only a key file it reports that no key is stored. | wrong (too broad) | "The Create page uses the key in the Credential Manager. Key-file accounts and **Switch account** apply to **Generate > Compose**, the composer session and the status check only." Better: one rule for all pages. |

**Missing, rank A**

| No. | What no document says | Code | Proposed sentence |
|---|---|---|---|
| M3 | The chart commands replace an existing `--out` file without asking: `chart-extract`, `chart-replace`, `chart-write`, `chart-import` (also `--report`), `midi-export CHART` (also `--occurrences`) and `occurrences join --trace`. They refuse only their own input file. `occurrences lock`, `lock-check`, `join --by-position` and an approved `chart-morph` refuse an existing file, so the rule differs inside one family. Belongs to M1, like the `--out` and `--project` options of `midigenesis mgl` (`src/cli/mgl_cli.cpp:294-295`, `637`); mgl:210-211 says "to a new file", but an old file is replaced. | `src/cli/main.cpp:2426`, `2529`, `2733`, `2766-2768`, `2895-2897`, `3101`; against `2725`, `2930`, `2968`, `3059` | One sentence at the head of the chart chapter: "`--out` replaces an existing file without asking, except in `occurrences lock`, `lock-check`, `join --by-position` and an approved `chart-morph`." |
| M4 | `envelope write --dir` replaces an `envelope.json` that is already in the folder, also the one that a factory run wrote; `envelope pool --out` replaces its file. The page stresses that the fields cannot be overridden (CLI:2715-2716), so a reader expects a refusal. | `src/ai/arm_envelope.cpp:395-398`, `src/cli/envelope_cli.cpp:102-104` | "`write` replaces an `envelope.json` that is already in the folder: use a new folder for each arm." |
| M5 | `factory notes write` replaces `notes.txt` without asking, with everything a person added to it. CLI:2616-2624 says that `check` reports a file edited by hand, not that `write` drops the edits. | `src/orchestration/factory_notes.cpp:183-190` | "`write` replaces the file; text added by hand is lost. Record a remark with `factory record event` instead." |

### Rank C of the second part

C12 to C15 have one cause: a part was built and tested, and the page describes it as working, but no program switches it on. Nothing is lost or sent by it, so they
stand at C. For a reader who relies on the record they matter more than the others.

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C12 | privacy-security:150-153 "Every exchange through a project adds one row" to the audit; the same at privacy-security:87 and 292 (table), ai-composer:234 and 1189-1195 | No program writes such a row. It is written only by a layer that must be asked for (`src/qt/provider_factory.cpp:422-432`), and nothing in `src` asks for it, only tests and the developer tool `real_validation`. What the studio does write are the budget rows of A8 and, for Claude Code, a line in `calls.jsonl` (A4). | wrong | "The project has a table for audit rows, but the studio does not fill it yet. What is kept of a request today: its reservation and use in the budget rows, and for Claude Code one line in `provider/claude-cli/calls.jsonl`." Better: switch the layer on. |
| C13 | privacy-security:113-121 and 302-312, ai-composer:158, 417 and 1207-1237: **Tools > Transcripts** switches on encrypted transcripts for the open project | The dialog never opens: the window has no connection to the project's transcripts (`setTranscriptPort`, `src/gui/mainwindow.h:350`, is called nowhere in `src`), so it answers "no workspace project is open" even when one is (`src/gui/mainwindow.cpp:2904-2908`). No program stores a transcript either (`TranscriptVault::save` has no caller). | wrong | "Not connected yet: **Tools > Transcripts** answers that no workspace project is open, and no transcript is stored in a project." |
| C14 | ai-composer:1182-1187 "Audits are saved per session as `<session>.mgaudit`"; privacy-security:88 and 293 "Older per-session audit ... files (not saved by default)" | No program saves them, and no setting switches them on (`AuditStore`, `src/qt/auditstore.cpp:103`, is used in tests only). The replay of ai-composer:1174-1181 therefore has no input from the studio. | wrong | Delete, or "for developers: used by tests and `real_validation`". |
| C15 | ai-composer:168-169, 432-434 and 1243-1256: after a rate limit, a spend limit or overload the work pauses, "the pause is stored in the project" and waits for a choice; ai-composer:884 and 894 "resends a request by itself only after a rate limit" | The layer that stores the pause is never switched on (`failoverPolicy`, `src/qt/provider_factory.cpp:379-392`; set nowhere in `src`), so the request fails with its reason and the list of pauses stays empty. The number of automatic repeats is 0 for every studio route (`provider_factory.cpp:282`, `src/qt/studioprefs.cpp:134`, `src/gui/ai_connection.cpp:301`), so nothing is resent after a rate limit either. | wrong | "After a rate limit, a spend limit or overload the request fails with its reason. The studio repeats nothing by itself; you start it again or continue offline." |
| C16 | engines:3-5 and 441-443 "the notes are always written by these engines" | A plan from a model may hold notes: the hook as a THEME and exact notes as PATCH (mgl:28; ai-composer:1374-1376 asks for the hook). In the song factory and the Claude Code route the model writes the whole song. | was right before (`cea688e223`, 2026-12-17, for the factory) | "... can plan a piece. The engines write most of its notes; a plan may bring its own melody and exact notes, and in the song factory the model writes the notes." |
| C17 | architecture:50, 185 and 522: `midigenesis_ws` links "no Qt Widgets, Gui or Network" | It links the service library, and with it Qt Network (`src/cli_ws/CMakeLists.txt:5-17`, `src/qt/CMakeLists.txt:5`). architecture:483-490 describes this decision. | was right before (`f4fc167c2c`, 2026-12-12) | "... no Qt Widgets or Gui. `midigenesis_ws` also links the service, for its calls to a model; `midigenesis_ws_mcp` does not." |
| C18 | professional:875-876 "there is no separate snap switch yet"; 832-837 other tracks are "never editable" and the multi-track scope "has no studio control yet" | The buttons **Snap** and **All tracks** exist (`src/gui/roll_resize_bar.cpp:101-102`). professional:728 and 752-756 describe them. | was right before (`a1ca5dac36`, 2026-12-12) | Delete the three half-sentences and link to "Piano roll tools". |
| C19 | professional:881-882 "keys K, J and Ctrl+Shift+D, which the keyboard map does not list yet" | The map lists all three (`tools/repo_check/data/ux/keyboard.md:237-239`). | was right before | Delete "which the keyboard map does not list yet". |
| C20 | privacy-security:134 archives: "an existing file is never replaced" | `midigenesis_ws export --format archive --overwrite` replaces it (`src/cli_ws/ws_cli.cpp:715`). | was right before (`0a0df3bfe4`, 2026-12-13) | "... an existing file is replaced only with `--overwrite` on the command line." |
| C21 | CLI:2587 (`factory record from-cell`) "Every refusal exits 5 and writes nothing" | A file that cannot be read exits 3, one that is not JSON exits 4 (`src/cli/factory_cli.cpp:333-335`). | wrong (too broad) | "Every refusal writes nothing. Exit 5; 3 for a file that cannot be read, 4 for one that is not valid JSON." |
| C22 | CLI:2505-2506 (`factory parity`) "in a scratch song folder beside the report" | The folder `REPORT.songs` stays after the run, and the next run with the same report name deletes and rebuilds it (only when it holds the tool's own mark); the report is replaced (`src/orchestration/factory_parity.cpp:351-360`, `543`). | missing | Add "The folder `REPORT.songs` stays; the next run with the same `--out` replaces both." |
| C23 | ai-composer:1586-1587: a budgeted, resumable run for several briefs with a provider: "no command or studio action runs them yet" | The campaign meant here has no command, but `midigenesis_ws factory run` and the studio's factory page do this for many briefs, with a plan that is approved once, a cap and a resumable folder (CLI:695-763). | was right before (`cea688e223`, 2026-12-17) | Add "For many songs in one run use the song factory (link)." |

### Checked and right in the second part

- **Planted statements.** P3 came out right: with `--preview` the command prints and returns before the export (`src/cli/main.cpp:3179`, `3218-3225`). P4 came out wrong, as it
  should: `restyle` refuses only its own input file and replaces any other (`main.cpp:2225`, `2278`, `1923-1934`).
- **Song factory (CLI:2460-2775, 3431-3676).** Briefs, pools and prompts never overwrite; `rebuild` writes nothing when it refuses; `pick` moves earlier files and deletes nothing;
  `post`, `deliver`, `reprove` and `provenance` write only new folders and files; `interleave` starts a stopped run at the first position without an attempt; the exit codes named
  there, apart from C21. The repeats after 3, 30 and 60 s are repeats of the usage report, not of a song request.
- **Review commands (CLI:916-2233, sample).** `memory check` exit 7, `review-stdio` 1 and 2, `review_queue.py` and `calibration_status.py` 2 and 3, `deliver_review.py` refuses an existing
  folder, an approved `chart-morph` needs an unused path, `occurrences lock` and `lock-check`.
- **Claude Code.** The usage report runs only after consent and a click on Send. The privacy filter and the checks of an answer apply to this route too.
- **Workspace.** Backups are thinned as described: only scheduled ones, never the newest, never the only copy of a version. A restore refuses an existing folder. Safety copies before an
  upgrade are not removed. Storage cleanup removes assistant candidates only. Schema 11, autosave at most 2 s, backups every 24 h, 7 kept.
- **Lanes, album export, visual export, campaigns.** An existing file or folder is refused, unless `--replace` or `--overwrite` is given where the page says so.
- **MCP servers.** No tool writes a file; the list of calls holds 256 entries and no arguments.

### Not read, or open, in the second part

- **Only the sentences about files, sending, storing, cost, limits, "never" and "always" were picked out:** MCP from 460, build.md, engines.md, docs/mgl/README.md, docs/architecture/README.md,
  CONTRIBUTING.md, and CLI:1476-1639, 1691-1964, 2071-2109 and 2141-2194. Of these, only sentences that a reader could be harmed by were followed into the code.
- **Read whole, but not every sentence compared:** professional from 700 (keys, panels and the musical rules of the lanes), ai-composer from 880 (the numbers of past runs, album steps), CLI:1216-1419.
- **Open:** what the studio does with a task that was running with a provider when the program stopped ("a propose tool is never run twice", ai-composer:1302-1304) was not followed.
- **Open:** whether Local only should stop Claude Code (A6), and whether Generate > Compose was left without limits on purpose (A8; a comment in the code says "ledger only").
- "Nothing in `src` calls it" rests on a search by name over all source files at 86b04d6225, except files whose names this group may not open.

## Second reading of group R63 by the research lead (2026-12-23, 03:07 EST)

By reading only. At 86b04d6225 I read the code behind A6, A7, A8, A9 (stored request and refused plan), A10, A11, C12, M4 and M5: **all are right.** A6, A8 and A11 were
read again at main 496b67fb6a, because the files have changed since: they still hold.

- **A6.** The only network check on the Claude Code route asks for Offline (`offlineRefusal`). Consent and the click on Send stay in front of every send.
- **A7.** There are two stores. The provider studio's store is the one that is never cleaned. The song's own transcripts have a button that deletes expired ones by hand (`transcript_controls.cpp:221-230`), but see C13.
- **A8.** The builder of Generate > Compose sets no `budget` and no `persistentBudget`; the limit on requests per session and the price check do apply.

Not read again: C13 to C21, C23, M3 and C22.

## Third part: the pages that were only filtered (R67)

RP-735, group R67. Plan committed 2026-12-23, before the results. By reading only; no program was run. Same verdicts and ranks; the numbers go on (A12, C24, M6).

- **Build.** Documents and code at main 496b67fb6a. The command-line page grew since 86b04d6225, so the line numbers of this part are not those of the parts above.
- **Order.** MCP page from line 460; the four passages of the command-line page that were read by name only (1476-1639, 1691-1964, 2071-2109 and 2141-2194 at 86b04d6225,
  209 lines later at 496b67fb6a); the MGL page; the engines page; the architecture page. Read in full, every sentence that says what the program does.
- **Planted check.** P5 (true) "`midigenesis_mcp --name X` without `--print-config` stops with exit code 2"; P6 (false) "`midigenesis_mcp --print-config claude-code` writes
  the entry into the configuration file of Claude Code".

### Result, MCP page from line 460 to its end (line 1070)

**Planted check.** P5 came out right: a host-only option without `--print-config` ends with 2 (`src/mcp/main.cpp`, `hostOnlyOption && !printConfig`). P6 came out wrong, as it
should: the entry is only printed; the program never writes that file.

**Rank A: work can be lost.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| A12 | MCP:853-854 (`edit.apply`) "applying a candidate to the project is a user action in the studio". The tool gives the same sentence to the model (`src/mcp/tools/edit_tools.cpp:24`). | The studio cannot see these candidates. They exist only in the memory of the running `midigenesis_mcp` and are gone when the session closes (MCP:640 says so). The class that holds them (`WorkspaceSessions`) is used in `src/mcp` only, not in the studio. The only way out is `export.midi`, with `--grant export.render` (MCP:1023-1024 has it right). A reader who closes the session and opens the studio finds nothing. | wrong, and was never right | "The candidate stays in this session and is gone when the session closes. To keep it, start the server with `--grant export.render`, call `export.midi` and save the file. To work on a song of the studio, use `midigenesis_ws_mcp`." The tool's own sentence needs the same change (product). |

**Missing.**

| No. | Where | What is not said | Proposed sentence |
|---|---|---|---|
| M6 | MCP:613-615 (time budget), MCP:829-832 (`evolve.search`: stop reason `deadline`; "`replay.deterministic` false only after a deadline stop") | The time budget is checked once more after the tool has finished, and then the whole answer is replaced by `mcp.tool.timeout` (`src/mcp/tool_registry.cpp:283`). `evolve.search` that stops at its deadline (`src/mcp/tools/evolution_tools.cpp:454`) first stores its best candidates (`:538`) and then loses its answer. So the client never sees the stop reason `deadline`; it sees an error, while up to 4 candidates were stored and count towards the 32. The same holds for any writing tool that ends too late. | "A call that runs over its time ends with `mcp.tool.timeout`, also when it had already stored a candidate: look with `candidate.list` before you repeat it." Better: let `evolve.search` give its answer after a deadline stop (product). |
| M7 | MCP:647-649 (`workspace.create_song`) and MCP:1003 (`mgl.compile_candidate`) | Both have `guard_pad_bass`, **on by default** for a new song: a pad or bass line that stays on one pitch is changed (`src/mcp/tools/workspace_tools.cpp:232`, `378`; `authoring_tools.cpp:126`, `232`; `src/mcp/workspace.cpp:425`; since `b7bed1629c`, 2026-12-21). The answer of `workspace.create_song` does not say that notes were changed. The page never names the option. | "A new song gets the pad and bass guard: a line that stays on one pitch is repaired. Send `guard_pad_bass: false` to keep the notes as the plan gives them." |
| M8 | MCP:657 "proposals [count] with candidates (32 per session)" | A proposal of `workspace.revise_song` that is not committed cannot be removed: only `workspace.commit_song` takes it away (`src/mcp/workspace.cpp:509`, `533`), and no tool discards one. After 32 open proposals and candidates the refusal says "discard candidates first" (`:472`), which does not help here. Closing the session frees the places, and the songs with them. | "A proposal that you do not commit keeps its place until the session closes." |
| M9 | MCP:862-880 (export tools) | `export.lanes` (one track for each lane of a DAW layout; `src/mcp/tools/export_tools.cpp:342`; since `99ed6da155`, 2026-12-12) is on no page under docs. | Add one line for it. |

**Rank C.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C24 | MCP:931-932 "Open item: `server/discover` and `tools/list` do not yet carry the 2026-07-28 caching hints" | They do (`src/mcp/protocol/server.cpp:55-64`, `184`, `200`). | was right before (`8d7fb531c8`, 2026-12-22) | Delete, or "carry the caching hints for clients of version 2026-07-28". |
| C25 | MCP:868-870: the studio sets `ServerOptions::grantExport`; without the grant "every export tool returns `mcp.export.not_confirmed`" | That option no longer exists (`include/midigenesis/mcp/server.h:40`), and the studio embeds no MCP server. The server refuses first, with `mcp.permission.denied` (`src/mcp/protocol/server.cpp:314`). MCP:894 has it right. | was right before (`71ff2717ca`, 2026-11-30) | "Without it every export tool is refused with `mcp.permission.denied`." |
| C26 | MCP:647 the plan of `workspace.create_song` has the "same limits as `workspace.open_project`" (1 MiB) | The arguments of one call may hold 524288 bytes (`include/midigenesis/mcp/quotas.h:25`); a longer plan is refused with `mcp.quota.arguments_too_large`. `mgl.compile_candidate` takes 262144 characters (`authoring_tools.cpp:227`). | wrong | "A plan sent as an argument may be about 500 KB (`mgl.compile_candidate`: 262144 characters)." |
| C27 | MCP:799 (`evaluate.gate`) "Never refuses" | It refuses an unknown session, project or candidate, and a target given twice or not at all (`mcp.evaluate.target`, `src/mcp/tools/evaluation_tools.cpp:237-239`). It can also take `branch` of a bound song instead of a project, which is not said. | wrong (too broad) | "Never refuses a song because of its content; ..." and name `branch`. |
| C28 | MCP:827 "Selection ... on `objectives`"; MCP:834-835 `evolve.rank` "on the stated objectives only" | The melody guards are on unless `guards: false` is sent (`src/mcp/tools/evolution_tools.cpp:142-147`): they add objectives of their own and reject or put last a version that falls outside their limits. `guards` is not named on the page. | was right before (`9a86a55975`, 2026-12-03) | "... on `objectives` and, unless you send `guards: false`, on the melody guards; the answer lists them under `guards`." |
| C29 | MCP:1047-1050 "35 of 94 ... 43 of 95 ... 25 of 95 ... bands are degenerate"; "The calibration data is unchanged; a richer calibration set is a follow-up" | The tools read the richer set (`evaluation_tools.cpp:87`). The three counts belong to the old set; the new ones were not counted here (no program was run). | was right before (`03a51e99ce`, 2026-12-19) | Delete the counts and the last sentence; "`metrics.styles` lists the ids". |
| C30 | MCP:890-891: what `--grant candidate.write` opens | The list leaves out `mgl.compile_candidate`, `evolve.refine_keep`, `melody.harmonize` and `workspace.create_song`, `revise_song` and `commit_song`, which need it too. | wrong (not complete) | "... and every tool of class `candidate_write` in the catalog". |

**Checked and right.** The order of checks and the quotas (600 and 120 calls, 240 and 60 writes, 5000 a session, 512 KiB); 8 sessions, 16 projects, 32 candidates, 500 folder entries,
1 MiB a project file; error results without structured content; the 256 entries of the call list; capabilities and the names that are refused at launch; the convenience tools and their defaults;
`generator.apply`, `melody.*`, `rhythm.*`, `arrangement.*` and `edit.*`; the limits of `evolve.search`; 180000 bytes and 3 s of WAV for exports; the songs written by id (branch
`writing`, `propose_only`).

**Not read for the MCP page.** The tools of the song workspace (`song_workspace_tools.cpp`), `mgl_tools.cpp`, `role_tools.cpp`, `evaluation_tools.cpp` after line 620 except the
registration of `evaluate.gate`, and the bodies of `evolve.refine` and `evolve.recombine`. Rows about past sessions with other clients were not repeated.

### Result, the four passages of the command-line page

At 496b67fb6a these are the lines 1685-1848, 1900-2173, 2280-2318 and 2350-2403. All four are about editing a song chart with `chart-morph`, `morph.py` and `chart_review.py`.

**Rank B: a command that fails.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| B2 | CLI:1741-1742, 1838-1839, 1889-1890, 1972 and 2006: eight PowerShell examples with `--policy '{"match":...}'` or `--input-policy '{...}'` | Windows PowerShell 5.1, which comes with Windows, takes the inner quotation marks away before the program starts. Tried here with a small Python script in 5.1 instead of the program: `{"match":{"fragment":[2,3]}}` arrives as `{match:{fragment:[2,3]}}`. That is not JSON (`src/core/json.cpp:355`), so the command ends with 2 and "Invalid --policy" (`src/cli/main.cpp:2640`). With `\"` for each inner mark it arrives whole. PowerShell 7.3 and newer pass the text as written. The page names no version. | wrong for the PowerShell of Windows; it was never right there | Above the first example: "These lines are for PowerShell 7.3 or newer. In Windows PowerShell 5.1 write `\"` for each quotation mark inside the single quotes, or put the edit in a request file." |

**Rank C.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C31 | CLI:1960 "A strategy alone preserves pitches and the number of attacks." The same idea at 1803-1804 | 29 strategies change pitches on purpose and may shorten notes (`repitchIds`, `src/generators/inplace_repitch.cpp:14-26`; `performance_edit.cpp`, `repitchEditor`), among them all `vl_*`, `search_*` and `expect_*` that have an editor and most `motif_*`. In `chart-morph --catalog` their `edit_fields` is `pitch`. No page under docs names them. | was right before (`f5a0f69077`, 2026-12-17) | "A strategy keeps the number of attacks. It keeps the pitches too, except the strategies whose `edit_fields` in `chart-morph --catalog` is `pitch`: these move notes to other pitches in the key and may shorten them." |
| C32 | CLI:1709-1710 and 1771 "175 direct performance editors"; 1917 "144"; 2078 "115 existing-event profiles" | Three totals on one page, each from its day; none counts the 29 of C31. | was right before | Leave the totals out: "`chart-morph --catalog` lists the editors". |
| C33 | CLI:1757-1758 "Both the bundle length and the expanded count ... are limited to 512"; 1798 "The 512-change limit per bundle still applies" | Both limits are 4096 (`MUTATION_CAP`, `scripts/experiments/review/chart_review.py:349`; 512 is only the size of a part in the record). | was right before (`c194d5ec12`, 2026-12-17) | "... are limited to 4096". |
| C34 | CLI:1929 "Linked comparisons default to 30 seconds. Set `--seconds 90` or MCP `seconds` up to 90." | True for `chart_review.py` and the MCP tool. `morph.py --edits` takes 90 without the option (`morph.py:586`). | was right before (`ad8d53d8d8`, 2026-12-17) | "`chart_review.py` and the MCP tool take 30 seconds unless told otherwise, `morph.py` 90." |
| C35 | CLI:1978 "The optional `--strength` in (0,1]" | 0 is allowed too and means: the input rule only, without the editor (`src/mgl/chart_writer.cpp:523`). `--input-policy` without a strategy does the same. | was right before (`f5a0f69077`) | "`--strength` from 0 to 1; 0 applies the rule alone". |
| M10 | the tables of `match` fields | `match.indices` (a list of note numbers) limits a rule to chosen notes on the command line (`performance_edit.cpp:203`; `ad8d53d8d8`). The page does not name it, and the MCP tool refuses it, because its schema has no such field (`performance_policy_schema.h`). | missing | Add a row, with "command line only". |

**Checked and right.** The eleven filters of `match.catalogue` with their limits, one by one; `join_touching`, `fragment`, `outside_fragment`, `xenakis_sieve`, the voice tests; every row of the table of
rules (ranges, the 12 keys of `clamp_range`, one pitch rule at a time, no drums); refusing to empty a lane; the order of editor, pitch rule, filter and duplicates; approval by hash and an unused
output path; the timing, passage and window editors by name.

**Not checked in these passages.** The numbers inside the single editors (for example "one eighth of its duration", "at most 20 ticks"), the audio comparison and the fields of the review reports.

### Result, MGL page (docs/mgl/README.md, whole page)

**Missing.**

| No. | Where | What is not said | Proposed sentence |
|---|---|---|---|
| M11 | MGL:126-139 (commands), 26-29 and 253-257 | `mgl compile` of a new song repairs a pad or bass line of an engine that stays on one pitch, unless `--no-guard-pad-bass` is given (`src/cli/mgl_cli.cpp:593-595`, `cmdCompile`; since `b7bed1629c`, 2026-12-21). It prints one line for each repair. The page and the usage text of the program (`mgl_cli.cpp:66-118`) name neither this nor the options `--guard-pad-bass`, `--no-guard-pad-bass` and `--one-note-riff ROLE,...`. So a plan compiled again with the same seed can give other notes than it did before 2026-12-21. THEME, PATCH and locked notes are not changed. | Add the three options, with: "A new song gets the pad and bass guard: an engine line that stays on one pitch is repaired and named. `--no-guard-pad-bass` keeps the notes of earlier builds." |

**Rank C.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C36 | MGL:275-276 "`VARIATION` (recorded only)" | It changes notes: a share of the engine notes moves to neighbouring chord tones, on drums the loudness spreads (`src/mgl/compiler.cpp:863-866`; `src/mgl/coverage.cpp:117`, `132`: compiled). | was right before (`236bb6cc12`, 2026-12-03) | "`VARIATION` (moves a share of the engine notes to neighbouring chord tones)" |
| C37 | MGL:275-276 and 287: what an `IN` block may hold | `CC` is missing: `IN CHORUS { CC 74 = 20 TO 110 }` moves a controller over the section (`src/mgl/parser.cpp:26`, `coverage.cpp:133-135`). `ANCHOR` is explained at 341 but not in the list. | was right before (2026-12-13, MG-1465) | Add `CC` and `ANCHOR` to the list. |
| C38 | MGL:419-423 `TENSION`: louder or softer, and a share of the notes moves by a step or to chord tones; "bass notes on a chord change keep their pitch" | It does two more things on pitched parts (`applyTensionShape`, `src/generators/tension.cpp:88-172`, called at `compiler.cpp:882`). Above 0.5 a share of the longer notes is split in two and a share of all notes goes up an octave; below 0.5 a share of the onsets off the strong beats is left out and a share of the notes goes down an octave, as far as the register allows. The octave step also takes bass notes on a chord change. MGL:436-437 does say "pitches and density". The grammar page (146-154) has the same gap. | was right before (`999a4ce6b0`, 2026-12-04) | Add: "It also changes density and register: high tension splits longer notes and lifts some by an octave, low tension leaves out some weak-beat notes and lowers some by an octave." |
| C39 | MGL:424-426 the song engine "applies the same rule" | It applies only the first part: loudness and the step to other tones (`src/generators/song.cpp:1083-1086`). It does not change density or register, so the same tension sounds different on the two routes. | was right before (`999a4ce6b0`) | "... applies the first part of the rule (loudness and tones), not density and register". |
| C40 | MGL:253-257: `decompile` returns the plan "and compiling it with the same seed gives the same file"; it gives the exact-note plan for a song compiled with `--follow-chords`, `--drum-feel`, `--engine-mode` or `--base` | Two gaps. The list leaves out `--song-theme` always, and `--sound-rules 1` or `3` where they changed something: these too give the exact-note plan (`src/mgl/decompiler.cpp:693-715` compiles with the usual options and compares the whole song). And a song compiled with `--no-guard-pad-bass` does return its plan, but `mgl compile` without that option may then repair a line, so the file is not the same. | was right before (options of 2026-12-21 and earlier) | Add the two options to the list, and "(with the same guard option)". |
| C41 | MGL:449 the MCP server exposes `mgl.validate`, `mgl.lint`, `mgl.format`, `mgl.registers` and `mgl.compile_candidate` | `mgl.grammar` too; MGL:97 has it. | was right before | One list instead of two. |

**Checked and right.** The commands and options of the block at 126-166 against the option tables, apart from M11; exit codes, and 5 for a file that is not a plan (a missing header is an error of its own,
and the higher code wins); `mgl diff`, `fix-preview`, `format --check`, `patch`, `fill`, `import` (1 MiB, nothing written on a refusal), `registers` (a new file only, a change only when the mean is
strictly lower); `flag:` lines and their exit code 0; the lint summary line; the size and refusals of `TUNING`, `STYLE`, `GENRE`; anchors (velocity 96, one block alone, replaces engine or theme);
more than 15 melodic tracks and `CHANNELS REPEAT`; whole-number parameters; the drum `energy` numbers (0.65, 1.0 and 1.15) and the hits added above 0.5, 0.6 and 0.8 (with the drum rules 1, the default);
`density_mode`; the loudness and the shares of `TENSION`; prompt versions 1 to 7; `studio mgl repair` with the mock provider only.

**Not checked.** The five round-trip properties, the MPE example, "within 1 cent", the melody metrics (`melodySource`), the seven plan rules of `mgl spec`, and whether the plan editor of the studio
shows "Preview fix". The grammar and chart pages are not part of this group.

### Result, engines page (docs/guides/engines.md, whole page)

**Missing.**

| No. | Where | What is not said | Proposed sentence |
|---|---|---|---|
| M12 | engines:126-128 and 666-778 (the document, the command and "Writing into a composition") | `midigenesis pipeline` without `--project` repairs a pad or bass layer that stays on one pitch while the chords change (`src/cli/main.cpp:3513-3515`, `src/generators/pipeline.cpp:764-771`; since 2026-12-21, MG-1544). So the notes of an output can differ from the layer whose fingerprint is printed. The page names neither this nor the options `--guard-pad-bass`, `--no-guard-pad-bass`, `--one-note-riff` nor the document keys `guardPadBass` and `oneNoteRiff` (`pipeline.cpp:179-194`). The command-line page has the options (CLI:2573). | "A new song gets the pad and bass guard: a pad or bass output that stays on one pitch is repaired and one line is printed for it. `--no-guard-pad-bass` leaves it out; `"guardPadBass"` in the document says the same. With `--project` the project's own setting counts." |
| M13 | engines:409-437, staged campaigns | A guard is on unless the configuration has `"guard": false`: a job whose finished piece repeats too much or breaks a melody rule ends as failed with `guard_rejected`, and no other piece takes its place (`include/midigenesis/evolution/staged_campaign.h:53-58`, `src/evolution/staged_campaign.cpp:291-297`; since `f98778d269`, 2026-12-05). The page names only `job_over_budget` as a reason for a failed job. | "A job can also end as failed with `guard_rejected` ... `"guard": false` switches this off." |

**Rank C.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C42 | engines:113-114 "Words such as "slow" or "fast" are not read." And engines:1089-1093: a slow word "takes the low end of the chosen preset's tempo band, a fast word (fast, quick, uptempo, upbeat, allegro, presto) the high end"; "Other readers of the prompt do not read tempo words" | The two passages contradict each other, and neither is right now. For `generate --prompt` a slow word gives the low end of the preset held inside 60-80 BPM, a fast word the high end held inside 130-160, and "upbeat" the preset's default held inside 110-130 (`src/ai/ai.cpp:659-683`, `src/cli/main.cpp:458`). Example by reading: "slow trance" gives 80 BPM; the page says 128, the low end of 128-138 (`src/generators/song.cpp:30`). `generate --read-back` reads the words too. | 113-114 was right before `17a53b907d` (2026-12-21, MG-2603); 1089-1093 before `b5c3b6244c` (2026-12-22, MG-1405) | 113: "Without a number, words such as "slow" or "fast" choose the tempo." 1089: "a slow word takes the low end of the preset's band, but never less than 60 or more than 80 BPM; a fast word the high end, between 130 and 160; "upbeat" the default, between 110 and 130; a moderate word the default". |
| C43 | engines:634 "Alt+E: Export MIDI" | Alt+X (`src/gui/generator_browser.cpp:202`, `217`). Alt+E opens the Edit menu. | was right before `bfcb142397` (2026-11-30) | "Alt+X" |
| C44 | engines:784-785 "`profileRequest()`, which also applies the profile's metre; the CLI composes in 4/4: it has no metre option" | `generate --preset folk_waltz` composes in 3/4 (`src/cli/main.cpp:467-475`), and `--meter N/D` sets another metre (`:487-488`). | was right before; `--meter` since `4085b1b4d8` (2026-12-12) | "`generate --preset` uses the profile's metre; `--meter N/D` sets another." |
| C45 | engines:1509-1510 "the registry minus the 7 audio preview descriptors: 103 of 110 when the summary below was measured, 111 of 118 now" | 146 of 153 now: the registry holds 153 metrics (engines:1437) and 7 of them are audio (`docs/metrics/metric-registry.json`; `src/analysis/calibration.cpp:335`, `365`). | was right before (`2c8f0039c1`, 2026-12-04) | Leave the second pair out: "... when the summary below was measured; new metrics are added to it". |
| C46 | engines:797-798 "the other 51 profiles are pairwise distinct"; 869 "Five profiles appended after the MG-250 profiles" above a table with seven rows | There are 59 profiles, so 57 besides the two of the exception; the table also holds `industrial_metal` and `metal`. Whether those two keep the rule of 4 different fields was not computed. | was right before (52 profiles until MG-635) | "the other profiles"; "Seven profiles ... (five from MG-635, two from MG-3743)". |
| C47 | MCP:987 "generator strategies (292)" (belongs to the MCP page; seen here) | 299 (engines:9 and 447, docs/README:306). docs/README:78 still has 292 as well. | was right before | Leave the number out, or 299. |

**A fault in the program, not in the page.** `generate --prompt TEXT --read-back` exists to show how a brief will be read, but it reads tempo words by the older rule: `briefReadBack` calls
`applyTempoWords` without the new route (`src/ai/brief_readback.cpp:60`; the default is the older one, `include/midigenesis/ai/ai.h:269`), and the comment beside it says "as `generate --prompt` reads it".
By reading, "slow trance" shows 128 BPM and then composes at 80. Nothing was run. This is for engineering.

**Checked and right.** Compared by script with the code, field by field: the 100 newer templates (sections, energies, roles, metre, tempo, bars, minutes, window, aliases) and the 49 newer profiles
(tempo, key, form, groove, harmony, engines, instruments, thresholds); no difference. Compared by hand: 299 strategies, 66 variation operators, 5 kinds of crossover, 59 presets; section energies;
every limit and error code of the pipelines; the table of genre words without a preset; the rules for a range of tempi; the limits of crossover, refinement, critique, staged campaigns and preference
fits; the constants of the ranking and its order; the limits of `evolve.search`; the views and both exports of the evaluation dock; the options of `judge flip` and its threshold; one repair turn for a
plan; the names of the extension menus; no SoundFont option on the command line; exit code 5 and the three separate entries for `reproduce`.

**Not checked.** The table of 148 aliases (it is generated, and a check of the program compares it); all measured figures (calibration, critics, regression library, flip rates of the test judges);
the regression tool under `tests/`; the formulas of the diversity methods; the claims about identical rebuilds; the source register.

### Result, architecture page (docs/architecture/README.md, whole page)

**Missing.**

| No. | Where | What is not said | Proposed sentence |
|---|---|---|---|
| M14 | architecture:838-850 and CLI:3129, 4331 | `midigenesis_ws export DIR --out FILE.mgarchive --compact` writes a compressed archive (`src/cli_ws/ws_cli.cpp:104`, `633-645`; since `2173b09809`, 2026-12-21). Neither page names it. | "`--compact` makes the archive smaller; MidiGenesis versions from before 21 December 2026 cannot import it." |

**Rank C.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C48 (its proposed sentence is corrected in the fourth part) | architecture:265-266 "`src/evolution/campaign.cpp` is the current exception" (Windows code in the core); the same file at 226 and 245. Also 46 and 518: the core may use "the standard library only" | No Windows code is left in that file. The code for each system lies in a library of its own, `mg_platform` (`src/platform`), and the core links it (`src/CMakeLists.txt:79`). The command line has Windows code too (`src/cli/main.cpp:12`, `suggest.cpp:29`, `factory_post_cli.cpp:30`), against 243-245. `mg_platform` is in none of the layer tables. | was right before `26f3e057e4` and `ab08ea0bfd` (2026-12-07, MG-986) | 265: "code for one system lies in `src/platform`, not in `mg_core`". 46 and 518: "the standard library and `mg_platform`". |
| C49 | architecture:207-208 "This is the only platform that is built and tested"; 274-276 "no other platform has been built, tested or is supported" | Builds and tests for Linux (GCC, Clang) and macOS are set up in `CMakePresets.json` (since `dfe45df8a4`, 2026-12-07), and `CMakeLists.txt:20-32` names them. Line 204 dates the audit, but both sentences read as today's state; rows 238-239 (warning for other systems, presets) are old in the same way. | was right before | Put above 207: "Everything in this section describes 29 November 2026. Linux x64 and macOS arm64 are built and tested since; Windows stays the platform for releases." |
| C50 | architecture:521 the tool service may use "core, service" | The core only. The build stops when `mg_mcp` links anything else (`src/CMakeLists.txt:219-226`). Lines 48 and 183 say it right. | wrong; the page contradicts itself | "core only; never the service, the studio or Qt" |
| C51 | architecture:51 and 186: the studio may depend on "core, service, `mg_mcp`, storage"; 383 "now links `mg_qtsupport`, `mg_mcp` and `mg_workspace_qt`" | It links `mg_studio_cli` too (`src/gui/CMakeLists.txt:9`). | was right before `89e61e6f13` (2026-12-18, MG-1414) | Add `mg_studio_cli`. |
| C52 | architecture:609-610 "A host that binds a workspace registers `song.info`, `song.read`, `song.history` and `song.propose`" | Also `song.export` and `song.compose_draft` (`src/mcp/tools/song_workspace_tools.cpp:362`, `379`). MCP:205-207 has all six. | incomplete since 2026-12-03 | Name all six. |
| C53 | architecture:850 "no compression"; 853-854 an import refuses "compressed entries" | An import takes entries compressed with the usual ZIP method and refuses every other method (`src/workspace/archive_import.cpp:127-128`). An export from the studio is still uncompressed. | was right before `2173b09809` (2026-12-21) | "entries compressed with another method than DEFLATE". 850: see M14. |
| C54 | architecture:414-416 and 614: the factory is the only code that constructs the Claude and the OpenAI-compatible adapter | True, but there are three adapters: the one for Claude Code is built there too (`src/qt/provider_factory.cpp:55-60`), and the rule file has it (since `71cb656abc`, 2026-12-11). The page never names Claude Code, which starts a program instead of opening a connection, so "the only code that creates Qt network objects" (417-418) says nothing about it. | incomplete | Add `ClaudeCodeCliProvider`, and: "It starts the `claude` program, which makes its own connections." |

**Checked and right.** All 24 rules of the rule file are in the table with the right kind and decision, and none is extra; the 11 files of the database and the current number 11; the ten commands of the shared
contract, and that the command line, the studio's commands and the tool server call it; the order of the provider layers; the ten places that may record consent; the checks at configure time; saving after
half a second and at most two; a draft copy every 10 seconds; backups every 24 hours, 7 kept; the names of safety copies; exit codes 5 and 7; the menu names.

**Not checked.** The table "Source facts" and the examples (a check of the program runs both); each table and column inside the database files; the drawing backends; `edit-paths.md`; the contents of
the archive in detail; behaviour after a crash. The rows of the portability tables were not compared one by one.

### R67 as a whole

The four pages and the four passages were read to the end; the group did not stop early. No MidiGenesis program was run: apart from the quoting test of B2, every result is from reading the code. New items: 1 of rank A (A12), 1 of rank B (B2), 31 of rank C (C24-C54) and 9 missing (M6-M14).

What comes first: A12; then B2, because a reader on Windows copies those lines; M6 and M7; M11 and M12 together, because one sentence about the pad and bass guard serves both pages; C42 with the
read-back fault, because the page and the program each give a different tempo; C38 and C31. The other items are old numbers, names and lists.

One cause returns: 25 of the 31 items of rank C were right on the day they were written; the program moved on. Numbers that a check does not compare (C32, C45, C46, C47) are best left out.

## Second reading of group R67 by the research lead (2026-12-23, 03:45 EST)

- **The tempo preview is wrong on the current build (tried).** On 5a4c65af3e, `generate --prompt "slow trance" --read-back` says 128 BPM, and `generate` writes the MIDI file at 80. "slow funk": 95 against 80.
  "fast trance": 138 in both. On 1996e5c352, before MG-1405, preview and file agree (128). Cause: `src/ai/brief_readback.cpp:60` calls `applyTempoWords` without the route `Ranges` that `src/cli/main.cpp:458` gives.
- **B2 is right (tried).** In Windows PowerShell 5.1.26100 a program receives `[{op:set,v:1}]` for `'[{"op":"set","v":1}]'`; with `\"` the text arrives whole.
- **A12 and M6 are right (read at main 496b67fb6a).** `WorkspaceSessions` is used in `src/mcp` only; the tool registry replaces a finished answer by `mcp.tool.timeout` when the time is over. The options of M11 are in `mgl_cli.cpp:593-597`.

Not read again: M7 to M10, M12 to M14, and the C items.

## Fourth part: the last unread parts (R74)

RP-735, group R74. Plan committed 2026-12-23, 04:06 EST, before the results. By reading only; no MidiGenesis program is run. Same verdicts and ranks; the numbering goes on (A13, B3, C55, M15).

- **Build.** Code at main d2d7de20a9 (same source files as 496b67fb6a, the build of the third part). Documents at the newest commit of the branch `fix/docs-against-program`,
  5c7dfb1634, so that a sentence that is corrected there is not reported again. Line numbers are those of that branch.
- **Order.** (1) README and quickstart: every command that a reader meets in the first ten minutes, whether it exists with these options, and what it prints or writes.
  (2) Every changed line of privacy-security.md and ai-composer.md on that branch, against the code. (3) MCP page: the song workspace tools, the MGL tools, the role tools, the rest of the evaluation tools.
  (4) CLI page, the passages about 1476-1639, 2071-2109 and 2141-2194 of 86b04d6225. (5) The portability tables of the architecture page, row by row.
- **Planted check.** P7 (true) "`midigenesis_ws_mcp` started without `--grant-propose` refuses `song.propose`"; P8 (false) "`mgl.format` writes the formatted plan back into the file".

### Result, the changed lines of privacy-security.md and ai-composer.md on the branch

**Rank A.** Both were read a second time at the source.

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| A13 | privacy-security:69-76, 344-352 and 555-557, ai-composer:1096-1099 and 1113-1123: a request holds "the notes of the selected tracks in the selected bars"; not sent are "the song title, track names", "tracks and regions you mark private, and the rest of the song unless you turn on wider context, which adds summaries, never notes" | The tab **AI verbs** of the Composer (Ask, Section edit, Global change) sends the **whole song**: its complete chart text, or the whole song as MGL or as a list of notes, with the title, every track name and every section name, also when only a few bars were chosen (`src/ai/verbs.cpp:612-629`, `709-710`; names in `478` and `483`). The code never looks at a private mark. This holds for the Claude API and for Claude Code (`src/gui/cli_verb_transport.cpp:168`, `api_verb_transport.cpp:145`). The tab is shown in the simple view too (`src/shell/levels.cpp:38`), and no page of the documents names it. It does show the exact text before each send. | was right before the tab came (MG-3589); the branch left these lines as they were | "One exception: the tab **AI verbs** sends the whole song with its title, track names and all notes, also for a change of a few bars, and also tracks you marked private. It shows the exact text before you press Send." |
| A14 | New on the branch, privacy-security:136-149 "The song folder gets a folder `provider/claude-cli`", "If the song has no folder of its own yet, these files are under `projects` in your application data folder", "A plain copy of the song folder does [hold them]"; also 87, 214, 359, 430, ai-composer:168, 434, 1173 and 1220 ("kept in the song all the same") | The studio never writes there. Both places that name the song give an **empty** folder (`src/gui/ai_verb_panel.cpp:468`, `src/gui/brief_editor.cpp:651`: `setProject(id, QString())`; there is no third), so the answers always go to the data folder of the user: `%APPDATA%\MidiGenesis\MidiGenesis Studio\claude-cli\projects\SONG-ID\provider\claude-cli` (`src/gui/cli_verb_transport.cpp:35-39`, `src/gui/ai_connection_wiring.cpp:158-160`, `src/gui/main.cpp:21-22`). Who deletes the song folder leaves every answer behind, and who looks in the song folder finds nothing. | wrong. **A4 above made the same mistake, and the branch took it over from there.** | "The answers are kept in your user account, not in the song: `%APPDATA%\MidiGenesis\MidiGenesis Studio\claude-cli\projects\SONG-ID\provider\claude-cli`. They stay when you delete the song. Neither an archive, nor a backup, nor a copy of the song folder holds them." The comment at `cli_studio_route.h:8` speaks of "the project's provider folder": engineering should say which of the two is meant. |

**Missing.**

| No. | Where | What is not said | Proposed sentence |
|---|---|---|---|
| M15 | privacy-security:109-121, "Claude Code (subscription)" | Which actions use it. Only these: the tab **AI verbs**, creating a song with AI from the Create page (which goes through that tab or the new-song window), and batches (`src/gui/studio_shell.cpp:1285-1328`, `1075`, `1097`; `factory_ask_view.cpp:372`). **AI Regenerate**, **AI Vary** and **AI Revise** of the context menu, the song plan and the composer session never use it, also when the box is ticked. | "Claude Code is used by the tab **AI verbs**, by creating a song with AI on the Create page and by song batches. The other AI actions use the provider of the AI settings." |
| M16 | privacy-security:123-130, "Limits" | Sending also stops when Claude Code reports that the account uses extra usage (which can cost money): `cli.usage.extra_usage` (`src/ai/cli_send_guard.cpp:144-149`, `src/qt/cli_studio_route.cpp:446`). This is the one limit that protects from a bill. | "Sending also stops as soon as Claude Code reports extra usage, which could cost money." |
| M17 | privacy-security:82-93 (table) and ai-composer:138-145, 398-401 (limits) | With the Claude API the tab **AI verbs** has rules of its own. It asks for consent once for each song (model, key and cost limit) and keeps `consent.json`, `calls.jsonl` (no text) and `budget-journal.jsonl` in the data folder of the user, `claude-api`. **Max cost** there is not a limit for a session, as its label says ("Session cost limit (0 = unlimited)", `src/gui/provider_studio.cpp:220`): the journal is never started again, so all requests of all songs since the first day count, and 0 means that nothing is sent (`src/ai/api_verb_route.cpp:125`, `147-168`, `250-258`; `src/gui/ai_connection.cpp:939-943`). | "In the tab **AI verbs**, **Max cost** covers everything that tab ever sent through the Claude API; with 0 it sends nothing." The label is for engineering. |
| M18 | privacy-security, "What is sent" | For a song that was imported from a file the tab asks before each send whether you may send this material, and writes the answer to `send-rights.jsonl` (`src/gui/ai_verb_panel.cpp:440-466`, `src/ai/consent/send_rights.cpp:39`). | One sentence. |

**Rank C.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C55 | New, privacy-security:113-116 "Before every send a window shows exactly this text ... It also shows your five-hour and weekly usage" | When the window opens, it says "No usage reading yet". The program reads the figures only after **Send** is pressed, and then sends at once if the limits allow it (`src/gui/cli_send_preview.cpp:161`, `210-241`). So you see your usage before the send only when you type it in. The text you agree to says the same as the page (`cli_studio_route.cpp:303-313`). | wrong | "When you press **Send**, the program first reads your usage and sends only if the limits allow it." Or change the program: read, show, then wait for a second click. That is a choice for the owner. |
| C56 | New, privacy-security:130 `cli.api_key_env` | The window stops earlier with `cli.api_key_source` (`src/ai/cli_send_guard.cpp:113-117`). | wrong | `cli.api_key_source` |
| C57 | New, privacy-security:127 "**Your call cap** limits the number of calls" | It counts every call since the first one ever; nothing sets the count back (`src/ai/cli_send_guard.cpp:141`; `personalCallsStarted` is only read and raised). | not complete | "... counts all calls since you first used it; raise the number to go on". |
| C58 | New, privacy-security:541-543 after consent "there is no question before each request ... Claude Code is different" | The tab **AI verbs** is different too, also with the Claude API: own consent for each song, and the exact text before every send (M17). Batches with Claude Code ask once (line 151 says so). | too broad | Add "The tab **AI verbs** always shows the text first." |
| C59 | New, privacy-security:111 "**Find Claude Code** only asks the program for its version" | It also asks for its list of options (`claude --help`, `cli_studio_route.cpp:243`, `268`). No model is contacted. | not complete | "... asks the program for its version and its options". |

**Checked and right on the branch.** Repeats: every route of the studio sets them to 0 (`src/qt/studioprefs.cpp:134`, `provider_factory.cpp:282`, `ai_connection.cpp:302`), and a failed call for a plan is not sent
again (`include/midigenesis/ai/ai.h:80-84`). **Delete words**, **Show refused plan**, **Show the payload before sending**, **Ask before contacting model servers on this computer** and the names in the Claude Code settings exist.
Transcript files are written only by **Check status**. Offline stops Claude Code, Local only does not. 95 % and 100 %, 10 minutes, a reading is used up by a send, **Cancel** is the default, a stopped call counts.
Tools off and no saved session (`src/ai/provider/claude_cli_args.cpp:139-145`). Consent for song, version and model; withdrawing holds for all songs. The five files and what they hold, apart from their place.
`--overwrite` for archives. The key order. The rows about audit, pauses and transcripts that are not connected.

### Result, README, quickstart and the MCP tools

**Planted check.** P7 came out right: without the grant `song.propose` and `song.compose_draft` are not in the list, and a call is refused with the hint to start the server with `--grant-propose`
(`src/cli_ws/mcp_main.cpp`, `songHostUnlistedTools(propose)`; `src/mcp/tools/song_workspace_tools.cpp`). P8 came out wrong, as it should: `mgl.format` takes the plan as text and gives text back; it knows no file
(`src/mcp/tools/mgl_tools.cpp`, `runFormat`; MCP:618-619 says so).

**Rank B.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| B3 | MCP:131-132 `chart.import_midi`: `midi_base64` "holds at most 1048576 characters (a 768 KiB file)" | The arguments of one call may hold 524288 bytes (`include/midigenesis/mcp/quotas.h:25`; checked before the tool runs, `src/mcp/protocol/server.cpp:328`). So a MIDI file over about 384 KiB is refused with `mcp.quota.arguments_too_large`. The description of the tool gives the same wrong number. Same cause as C26. | wrong since the tool was added (`6d558e8983`, 2026-12-18; the quota is older) | "a file up to about 384 KiB; use `midigenesis chart-import` for a larger one". Or raise the quota (engineering). |

**Rank C.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C60 | README:20-24 "remote providers are contacted only after you ... choose an explicitly allowlisted HTTPS provider"; README:36-37 "Claude over the official API or a local server"; quickstart:14-16 and 42-51 (again 307-309, 343-352): two ways, "Using Claude is billed to your own Anthropic key" | There is a third way: Claude Code with a subscription. It is a separate program that makes its own connection, so the list of allowed addresses does not cover it (privacy-security:109-121). README and quickstart were not corrected on the branch. | was right before Claude Code was added | Name the third way in both, with a link to the privacy page. |
| C61 | README:36-37 the models "plan pieces that the built-in engines then compose" | The models also write notes: the roles stage changes of parts (quickstart:82-87), and the tab **AI verbs** can write a whole song. | not complete | "... plan pieces and can write or change parts". |
| C62 | quickstart:586-589 `export` prints every `midi_rewritten:` line "before the `bundle` line (about 280 lines for this song, shown as `...` above)" | The `bundle` line comes first, then `register_check:`, then the `midi_rewritten:` lines (`src/cli/main.cpp:1245-1253`). In the sample `...` stands above `bundle`; the documents check accepts that. | wrong | "after the `bundle` line", and move `...` below it. |
| C63 | quickstart:566-567 and CLI:3099-3100 "The key item compares the requested key with the declared key and shows the key estimated from the notes" | The other way round: the key estimated from the notes decides; the declared key is shown as "not used" (`src/analysis/analysis.cpp:601-625`). MCP:808 has it right. | was right before `47c56faf2e` (2026-12-19) | "compares the requested key with the key estimated from the notes; the declared key is only shown". |
| C64 | quickstart:163, 234-240 and 601-607, for an installed copy: `midigenesis batch examples/electronic_set.json` | The install does not copy `examples` (`cmake/MidiGenesisInstall.cmake`). The command works only in the folder of the source code. The same holds for the link to `examples/morning_canon.mgl`. | not complete | "run this in the repository folder; an installed copy has no `examples`". |
| C65 | MCP:811-814 `evaluate.adherence`: "Exactly one of `brief` ... or `mgl` ...; otherwise `mcp.evaluate.brief`" | There is a third argument, `plan` (an MGL plan; MG-668). With it the brief may be left out, and the answer has the block `instrument`: plan against brief, song against plan, key, chord fit for each track; with `baseline: true` also a comparison value (`src/mcp/tools/evaluation_tools.cpp`, `adherence`). | not complete | Add the argument and what it returns. |
| C66 | ai-composer:1601-1603 "Without `--grant-propose` the workspace server is read-only ... there is no tool that approves, merges ... or writes the main branch" | Started with `--grant-merge BRANCH`, `midigenesis_ws_mcp` opens the song for writing and offers `song.merge` and `song.promote`; BRANCH may be `main`. MCP:210-213 and CLI:4625-4628 say so. | was right before `e8e793e441` (2026-12-04) | "... unless you start the server with `--grant-merge BRANCH`". |

**Missing.**

| No. | Where | What is not said | Proposed sentence |
|---|---|---|---|
| M19 | quickstart:217-240 (export and batch) | A second run of the same lines stops: the bundle is there already (`bundle.exists`, exit code 6), and only `--replace` replaces it. `generate --out` and `render --out` replace without asking (M1). A reader who repeats a step meets both. | One sentence below the first `export`. |
| M20 | MCP:129-133 | `chart.import_midi` can return a chart of up to 1 MiB, but every other chart tool takes at most 262144 characters. A larger chart can be imported and then not be checked, changed or exported over MCP. | "A chart over 262144 characters must be handled with the command line." |
| M21 | MCP page | Seven groups of tools are on no page; only the generated tool list names them: `chart.headroom`, `chart.identity_check`, `plan.replay`, `recipe.list`, `recipe.describe`, `recipe.validate`, `score.screen`, `evaluate.critique_support`, `export.lanes` (M9). `chart.patch`, `chart.from_score`, `chart.format_preview`, `mgl.lint`, `mgl.registers` and `mgl.grammar` are on other pages but not on this one. | A short table: name, what it is for, grant. |

**Checked and right.** README and quickstart: all commands and options shown exist (`generate`, `validate`, `analyze`, `render`, `export`, `reproduce`, `batch`, `av`, `catalog`, `presets`), and the sessions marked `mg-verify` are run by the
documents check in CI; no session was run here. `validate` exits with 5 only on errors; batch bundles have no `preview.wav`; the start screen has the named choices, **Close** chooses nothing, and the tour names itself
"Seven short steps"; `--monitor` and `--workspace` exist. MCP: the song tools (which are offered, both grants, the merge target, preview by default); `song.export` gives nothing before the approval and writes no file; the chart
tools take no path; `evolve.refine` and `evolve.recombine` work on copies, and `evolve.refine_keep` needs `operators_version`; `evaluate.compare` and `evaluate.uncertainty`.

### Result, command-line page, the passages not compared before

The three passages of 86b04d6225 are now at CLI:1700-1863, 2293-2331 and 2363-2416. They describe the review scripts and the rules of `chart-morph`.

**Rank C.**

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C67 | CLI:465 a `bundle` "of up to 512 manual changes" | 4096, as in C33 (`MUTATION_CAP`, `scripts/experiments/review/chart_review.py:348`). C33 named two places; this is the third. | was right before (`c194d5ec12`, 2026-12-17) | 4096 in all three places. |
| C68 | CLI:2306-2307 "The conductor, resets, controllers, **attack count**, crossing notes and routing are always protected" | The number of attacks is protected only when the plan has `all_lanes`, a lock or a motion limit. A rule with `remove_matched`, `drop_keys` or `silence`, `motif_fragmentation` and a `replace` step change it, and the review accepts that and lists it in `omissions` (`review_evidence.py`, `verify` and `protected`; `src/generators/performance_edit.cpp`, `applyPolicy`). The page itself describes these rules. | wrong | Take "attack count" out; "removed notes are listed in `omissions`; `all_lanes` or a lock forbids removals". |
| C69 | CLI:2316-2317 "`worst_bar` prioritizes lost attacks, then a drop in mean velocity" | Order in the code: changed attacks that the patch blocks or mutes, lost attacks, rests that are now filled, drop in velocity, narrower dynamics, more overlap (`review_evidence.py`, `local_warnings`). CLI:2379-2383 has it right. | wrong; the page contradicts itself | Delete the first sentence. |
| C70 | CLI:2361-2365 `velocity_ceiling` "varies the selected interior attacks over the full velocity range ... between 1 and 127"; "Actual locks ... can only narrow the search" | It already leaves out attacks whose velocity is locked, and it uses `velocity_limits` of the plan instead of 1 to 127 when they are given (`review_evidence.py`, `velocity_bounds`). | not complete | "... within `velocity_limits` of the plan (1 to 127 without it), without locked attacks". |

**Checked and right.** All eleven filters of `match.catalogue` with their limits, their needed fields and the reset by a chord (`src/generators/performance_selection.h`; 52 and 7 semitones, 0.6 and 0.35); `join_touching`; `fragment` and
`outside_fragment`; the sieve; the 18 timing windows with 15 ticks or a sixteenth of a beat, five bars for the two `af_` forms and GM key 75 for the clave; the thirteen timing editors, also the kick that moves by a quarter or half beat; 2048 readings in
`track_activity`; `cliffs` from 0.05; the first 256 attacks; the tolerances 0, 3, 5 and 2 of near duplicates; `responses` with exactly one match; half a second of context and the 6 dB flag for audio; at most 12 scopes of 512 attacks in
`catalog_review.py`. The total "175" is wrong, as C32 says: the generated list `tests/catalog/metadata.json` counts 204 strategies with an editor, 29 of them the pitch editors of C31.

### Result, portability tables of the architecture page, row by row

architecture:219-261, 21 rows of code places and 10 rows of parts. The tables carry the date of 29 November 2026 and the note "spot-checked 2026-12-04", so most of what follows was right on its day; C48 and C49 cover the rows of
`campaign.cpp`, of `CMakeLists.txt` and `CMakePresets.json` and the text around them.

**A correction to C48 of this report.** Its proposed sentence for line 265, "code for one system lies in `src/platform`, not in `mg_core`", is not true either. No `windows.h` is left in the core, but small `#ifdef _WIN32` places are:
`src/ai/proof_budget.cpp:63`, `src/workspace/archive.cpp:61` and `347`, `archive_check.cpp:287`, `cli_driver.cpp:7` and `24`, `consent_store.cpp:19-137` (opening a file by a wide name, process number). `workspace` and `ai` belong to `mg_core`
(`src/CMakeLists.txt:12`). Better: "larger code for one system lies in `src/platform`; in the core only short `#ifdef _WIN32` places with an `#else` branch, never `windows.h`".

**Rank C.** One row for each kind of error; one edit of the table can carry all of them.

| No. | The document says | The program does | Verdict | Proposed sentence |
|---|---|---|---|---|
| C71 | architecture:232 and 259 `adversarial_worker.cpp`: "**No guard** ... a non-Windows test build would fail here" | It is built on Windows only (`tests/qt/CMakeLists.txt:34-37`), and `test_sandbox` is listed as a Windows test (`tests/windows_only.cmake`). | was right before | "Guarded: Windows only." |
| C72 | architecture:240 and 260 packaging is "Windows-shaped"; "No" | The install rules make a package for each system: ZIP `-win64`, TGZ `-linux-x64`, disk image `-macos-arm64` with an app bundle (`cmake/MidiGenesisInstall.cmake:171-331`). With it falls row 228 ("needs `MACOSX_BUNDLE` + Info.plist"): the install step writes them. | was right before `a1a502388d` (2026-12-08) | Name the three packages; keep "Windows is the platform for releases". |
| C73 | architecture:246 "`psapi` is not used anywhere" | `src/cli/studio/studio_bench.cpp:30` and `src/platform/platform_windows.cpp:28` include it. | was right before | Delete the sentence. |
| C74 | architecture:261 the check for network use "needs a per-OS backend" | There are two: `offline_probe_os_windows.cpp` and `offline_probe_os_posix.cpp` (`tools/repo_check/checks`). | was right before | "has one part for Windows and one for Linux and macOS". |
| C75 | architecture:235 the branch for other compilers is "untested"; "No equivalent of `/Brepro` is set" (also 258) | GCC and Clang builds run in CI with their own flags (`-ffp-contract=off`), and with `MIDIGENESIS_REPRODUCIBLE_PATHS` they get `-ffile-prefix-map` (`cmake/MidiGenesisCompilerFlags.cmake:54-90`; off by default). | was right before | "used by the Linux and macOS builds; paths are trimmed only with `MIDIGENESIS_REPRODUCIBLE_PATHS`". |
| C76 | architecture:223-224 `src/export/package.cpp:541` and `:123`; 227 `src/cli/studio_core_host_main.cpp`; 231 `src/gui/mainwindow.cpp` "Portable Qt APIs" | The places moved: `package.cpp:934-935` and the file-name rule about 161-200; the file is `src/cli/studio/studio_core_host_main.cpp`. `mainwindow.cpp` has Windows code of its own now, with a guard (117-125, 1385, 1405). | was right before | Names without line numbers, or the new places. |

**Missing.** M22: the table of code places leaves out most Windows places of today: 26 more files under `src/qt`, `src/gui`, `src/cli`, `src/cli_ws`, `src/mcp` and `src/workspace_qt` hold `_WIN32` (among them the store for the key,
`credentials.cpp`, and the encryption of transcripts, `transcript_cipher.cpp`), and `src/platform` itself is not named. Proposed: one row "`src/platform`: one file for each system", one row for the key store, and no attempt at a full list.

**Checked and right.** `sandbox.cpp` (guard, and the refusal `sandbox.unavailable` on other systems), `sandbox.h`, `fs.h`, the manifest of the sample extension, `worker.cpp` and `extensions.cpp`, the warning of the Qt kit check for a kit that is not
`msvc20xx_64` (it still appears for Linux and macOS kits), the search for Qt inside `if(WIN32)`, the gate and slot scripts. The rows about iOS and iPadOS are plans and were not judged.

### The fourth part as a whole

Two findings of rank A, one of rank B, 22 of rank C (C55 to C76), eight missing (M15 to M22), and two corrections to this report itself (A4 through A14, and C48). Both planted statements were judged as planned.

**What to correct first.**

1. A13: the AI verbs tab sends the whole song and does not look at private marks. The privacy page says the opposite in three places. The owner must also decide whether the page or the program is to change.
2. A14, M16 and M17: where the answers of Claude Code are, what stops a bill, and the rules of the AI verbs tab with a key. The branch took the wrong folder over from A4 of this report, so it must be corrected before the branch is merged.
3. B3: a MIDI file over about 384 KiB cannot be imported over MCP.
4. C60, C63 and C62: README and quickstart. The branch changed only one line of the quickstart and nothing in README.md.

**For engineering, not for the documents.** Whether the usage figures should be read before the window with **Send** appears (C55). Whether Claude Code answers should go to the song folder (A14). The quota against the schema of
`chart.import_midi` (B3), and the size that `chart.import_midi` may return against what the other chart tools take (M20). The label "Session cost limit" of a limit that is never set back (M17).

**Not read, or open.**

- No program was run, so nothing here is shown by a run; no window was opened.
- The other files that the branch changed were compared only where a finding touched them. Of `ai-composer.md` and `privacy-security.md` only the changed lines were checked.
- `role_tools.cpp` was read, but not compared with a passage: no page says that a run ends its tool calls as soon as the song changes (`mcp.roletools.main_changed`). Whether the guide should say it is open.
- The code behind the MCP tools that call other parts (`chart_import.cpp`, the export and measuring code) was read only for the sentence in question; the recipe tools and `score.screen` were found by name and not read.
- In the passages of the command-line page: whether the thresholds of the guitar check match a real fingering, and the formula behind the 6 dB flag. The scripts under `scripts/experiments/review` were read at the places that the page describes.
- `docs/lab/engineering`, the generated pages under `tests/resources/generated`, and all steering files were not opened.

## Second reading of group R74 by the research lead (2026-12-23, 04:34 EST)

- **A13 is right, and the fault is larger.** Read on main: the tab AI verbs puts the whole song into the request (`src/ai/verbs.cpp:612-629`, `709-719`). Beyond that, **nobody can mark a track or a region private**: `privateTracks` and
  `privateRegions` occur only in `src/ai/bar_diff_request.cpp`, `src/ai/consent/` and tests, and by name no window, command line or MCP route calls `buildScopedContext` or `buildBarDiffRequest`. The sentence must therefore go as a whole,
  not get an exception. What each route really sends is for engineering to list.
- **A14 is right.** Both callers pass an empty folder, and `CliRouteVerbTransport::projectDir` then uses the data folder. My A4 was wrong.

Not read again: M15 to M22, B3 and the C items.
