# Contract: the new texts

1. `midigenesis`, one line:
   `exit codes: 0 ok, 2 bad argument (unknown option or value, unknown lane or weights profile), 3 file not readable or writable, 4 input not understood, 5 refused by a rule (also an unknown preset, strategy, role, key or instrument), 6 export or write failed, 7 unknown (chart check) or refused, 1 nothing written (export-guided), not as stated (additive-compare) or wrong use (review-stdio)`
2. `midigenesis_ws`, the first lines and the end:
   `midigenesis_ws VERSION - song workspace command line`
   `Works without a network, with two exceptions: factory can start Claude Code; studio critique run and studio critique s5a can ask a`
   `model server on this computer.`
   ... `7 refused (in use, stale, locked, read-only, busy, existing target), 9 time limit reached (compose --time-limit)`
3. `midigenesis_ws_mcp`:
   `Local stdio MCP server bound to one song workspace. Song tools: song.info, song.read, song.history and song.export (approved`
   `versions only); song.propose and song.compose_draft with --grant-propose; song.merge and song.promote only into BRANCH with`
   `--grant-merge BRANCH. The general music tools are offered too. Approval stays in the studio.`
   `Exit 2 usage, 3 cannot open, 7 workspace in use.`
4. Rate limit: `The provider is limiting requests. Try again later or lower the pace.`
5. Tools > Transcripts: `A song keeps no AI transcripts. The transcript settings and the deletion are in View > Panels > Provider studio, under "Transcripts and sharing".`
6. `approval` of `edit.apply`: `The candidate is temporary: it lives only in this session, is gone when the session closes, and the MidiGenesis studio cannot see it. To keep the music, call export.midi before the session closes; that needs the permission export.render, which the person gives when starting the server; or work in a song workspace with the server midigenesis_ws_mcp. The project and its file are unchanged.`
7. SOUND in a CHART 3 chart, code `chart.directive.no_effect`:
   - with a program number: `warning: SOUND writes nothing into the MIDI unless you export with --sound-programs (a LANE program still comes first)`
   - without one: `warning: SOUND writes nothing into the MIDI (a preview setting only)`
   - exported with the option, program number not used: `warning: SOUND writes nothing into the MIDI here (another LANE or SOUND line gives this track's program)`
   - exported with the option, program number written: no warning.
8. `midigenesis mgl`, after the options of `compile`, and the same lines in `docs/mgl/README.md`:
   `[--guard-pad-bass | --no-guard-pad-bass] [--one-note-riff ROLE[,ROLE]]`
   `--guard-pad-bass repairs a pad or bass line that stays on one pitch or one held note. It is on for a new song;`
   `with --base the setting of the base holds. --one-note-riff names the roles whose one-note line is intended`
9. Archive, code `ws.archive.method`: `entry NAME uses another compression method; only stored and DEFLATE entries are imported`. The two
   reading functions below it say `only stored and DEFLATE archive entries are supported`.
10. Full storage, code `mcp.workspace.too_many_candidates`: `storage for candidates and proposals is full; remove a candidate with
    candidate.discard or commit a proposal with workspace.commit_song; a proposal cannot be discarded, it ends with the session`.
