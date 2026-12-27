# Research: MG-4283

## R1: is each fault real?

Read on main 8e4407646f. "Run" means tried with a build of commit 62e1f66360, which has the same texts.

| No | Evidence |
|----|----------|
| 1 | `src/cli/main.cpp:232`. Run: unknown preset, strategy, role, key and instrument end with 5; an unknown weights profile ends with 2. Code 1 is used by `export-guided` (:3153, :3169), `additive-compare` (:3350) and `review-stdio` |
| 2 | `src/cli_ws/ws_cli.cpp:177` and :211; `src/cli_ws/main.cpp:3`. `src/cli_ws/factory_host.cpp` starts Claude Code; `src/cli/studio/studio_critique.cpp:64` and `studio_critique_s5a.cpp:204` ask a local server; `compose --time-limit` returns 9 (:2191) |
| 3 | `src/cli_ws/mcp_main.cpp:43`. Run: the server lists 8 song tools with both options, the help names 6 |
| 4 | `src/ai/provider/resilience.cpp:123`. The studio sets the number of retries after a rate limit to 0. No product code shows this advice today |
| 5 | `src/gui/mainwindow.cpp:2949`. Nothing in `src/` ever connects the dialog to a song |
| 6 | `src/mcp/tools/edit_tools.cpp:24`. The candidate lives in the memory of the server's session |
| 7 | `src/mgl/chart_reader.cpp:812` says it for every SOUND line; `src/mgl/chart_expand.cpp` writes the program with `--sound-programs` |
| 8 | `src/cli/mgl_cli.cpp:66` leaves them out; `compile` reads them at :593 to :604. Run: the old usage has none of the three |
| 9 | `src/workspace/archive_import.cpp:128`, one line after the check that lets DEFLATE (method 8) pass; the same words in `src/workspace/archive_container.cpp:462` and :507 |
| 10 | `src/mcp/workspace.cpp:256`, :362 and :472; proposals count at each place, and only `workspace.commit_song` or the end of the session removes one |

## R2: the exit codes

- **Decision**: change the text, not the codes.
- **Rationale**: scripts use the codes. The text was the wrong part.
- **Alternatives considered**: end with 2 for every unknown name (changes behaviour, and other features pin 5).

## R3: left out, with the reason

- The exit-code tables for `studio` in `src/cli/studio/studio_core.cpp:54` lack 1 and 7 for `midigenesis` and 9 for `midigenesis_ws`. They are not
  printed. `core.r6_exit_table_unified` ties them to two tables in `docs/cli/README.md`, so both must change together.
- `workspace.create_song` does not say that guarded notes were changed. The place is being changed by MG-4274 and MG-4275.

## R4: other copies of the same wrong claims, for the lead

- "Applying is a user action in the studio", sent to an AI and pinned, therefore not changed (the two tool descriptions with the same claim are
  text 12 now):
  - the composer guide (`src/mcp/resources.cpp:49`) and the prompt `compose_with_midigenesis` (:426): their full text in
    `tests/fixtures/mcp/interop/resources_2026-07-28.expected.jsonl`.
- The same claim in documents: `docs/mcp/README.md:854` and `docs/architecture/threat-register.json:55`, with its generated copy
  `tests/resources/generated/engineering/security/threat-model.md:102`.
- "180,000 bytes" without the word that `export.midi` holds the file twice: `docs/mcp/README.md`, table of limits, line "outputs" (on main also
  :874), and `docs/architecture/threat-register.json:43` with its generated copy `threat-model.md:91`.
- "`project.mutate` can never be granted", "no built-in tool uses it": on main `docs/mcp/README.md:181`, :337 and :893. Repaired by the joined
  branch acc3e44409; the page now names the workspace server.
- Became untrue with this feature, because the joined guides quote the old message of Tools > Transcripts: `docs/guides/ai-composer.md:455` and
  :1292, `docs/guides/privacy-security.md:245` and :445. The new sentence for all four: "*Tools > Transcripts* answers that a song keeps no AI
  transcripts and names the Provider studio panel".
- "SOUND writes nothing": on main `docs/mgl/chart.md:286`, repaired by the same branch. No song sheet or request text holds the sentence. The program's warnings can reach an AI in one
  way: a check of its reply lists the problems of the chart it wrote (`src/ai/verb_reply.cpp:280`, `src/mcp/tools/mgl_tools.cpp:1073`).
- The search text of the settings page for Tools > Transcripts (`src/shell/settings_catalog.cpp:52`) promises that transcripts can be kept and
  deleted there.

## R5: texts 11 to 22

Read on main c5a5429958 by the research lead (page `docs/lab/research-review-audit/what-each-mcp-tool-gives.md` on `research/paper`) and again on
this branch. Nothing was run.

| No | Evidence |
|----|----------|
| 11, 20 | `src/mcp/tools/song_workspace_tools.cpp:289`: the checks are the branch, the token and the conflicts; nobody is asked, and the version is the person's |
| 12 | `src/mcp/tools/export_tools.cpp:92` to :118: the first file is in the answer twice as base64; two copies fit into 262,144 bytes up to 98,304 bytes of MIDI |
| 13 | `src/mcp/tools/workspace_tools.cpp:106`: the session goes with its songs |
| 14 | `src/mcp/tools/mgl_tools.cpp:613`: the kept text comes back byte for byte |
| 15 | `src/workspace/commands.cpp:267`: scope, time, engine version and build are in each version |
| 16 | `src/mcp/tools/workspace_tools.cpp:119` |
| 17 | `src/workspace/title_memory.cpp:64` |
| 18 | `src/mcp/protocol/server.cpp:45`: one introduction for both servers, without a rule on song text |
| 19 | `src/mcp/protocol/server.cpp:313`; `src/cli_ws/mcp_main.cpp:211` grants it |
| 21 | `src/ai/factory/factory_run.cpp:223`, :232; a rerun sends the frozen request text. The advice after a safety stop (:989) was already right |
| 22 | `src/ai/factory/factory_run.cpp:807` counts from zero at each start |

- **Decision**: the wordings of the research page, made to fit each text.
- The recorded introduction in three files under `tests/fixtures/mcp/interop/` is changed with it. The list of tool hashes there
  (`tools.catalog.txt`) is made anew at the merge by `cmake/goldens_update.cmake`, class `mcp`.
- A second recorded list holds a hash of each description: `tests/cli/studio/toolsafety/census.golden.json`, compared by `cli.r6_toolsafety_audit`
  and `governance.r6_role_subset_census`. The class `mcp` does not write it. Its command is in [quickstart.md](quickstart.md), step 2. In both
  lists nine descriptions change: `song.merge`, `song.promote`, `export.midi`, `edit.apply`, `workspace.close_session`, `chart.from_score`,
  `song.history`, `workspace.list_projects` and `memory.check`.
- Not changed, for the lead: `song.export` promises 180,000 bytes, but a long plan text can take that room (row L3 of the page).

## R6: the texts that the studio's own roles are sent

- `src/mcp/tools/role_tools.cpp:228` copies the description of a tool into a role's request. Two roles would have got a new text: the lead composer
  `chart.from_score`, the independent critic `song.history`. Only `studio role run` builds such a request today, with recorded or made-up answers.
- **Decision** (lead): the requests do not change. The function keeps the two old texts, as it already does for two other tools.
- **Rationale**: a request to a model changes only on purpose. Text 14 would also be wrong there: a role gets the chart text without comments.
- **Check**: the list of 94 hashes was made from the sources of main 8e4407646f and from its recorded `census.golden.json`, not from a run of the
  changed program.
- **Alternatives considered**: accept the change and say so in FR-008.
