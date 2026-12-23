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

## R2: the exit codes

- **Decision**: change the text, not the codes.
- **Rationale**: scripts use the codes. The text was the wrong part.
- **Alternatives considered**: end with 2 for every unknown name (changes behaviour, and other features pin 5).

## R3: left out, with the reason

- The exit-code tables for `studio` in `src/cli/studio/studio_core.cpp:54` lack 1 and 7 for `midigenesis` and 9 for `midigenesis_ws`. They are not
  printed. `core.r6_exit_table_unified` ties them to two tables in `docs/cli/README.md`, so both must change together.
- `workspace.create_song` does not say that guarded notes were changed. The place is being changed by MG-4274 and MG-4275.

## R4: other copies of the same wrong claims, for the lead

- "Applying is a user action in the studio": the description of `edit.apply` (`src/mcp/tools/edit_tools.cpp`, near :254), the description of
  `export.midi` (`src/mcp/tools/export_tools.cpp:318`), the composer guide and a prompt (`src/mcp/resources.cpp`). These are texts for an AI, and
  recorded answers pin them. Also `docs/mcp/README.md:854`.
- "SOUND writes nothing": `docs/mgl/chart.md:286`. No song sheet or request text holds the sentence. The program's warnings can reach an AI in one
  way: a check of its reply lists the problems of the chart it wrote (`src/ai/verb_reply.cpp:280`, `src/mcp/tools/mgl_tools.cpp:1073`).
- The search text of the settings page for Tools > Transcripts (`src/shell/settings_catalog.cpp:52`) promises that transcripts can be kept and
  deleted there.
