# MG-4227 layer 2: resume notes (handover, 23 December 2026, a4f4)

Branch fix/mg-4227-layer2 (from batch Q 2545c2dbc6 + layer 1 a38c25e91e + MG-2335's 617a242b51, f61e12defd, 175093e9b0).
Tip 20d2c0292f plus this file. Tasks T021-T034 are open (tasks.md, Phase 8). Box state of checklists/offline.md: leave as is.

## Built and run so far
- Build tree: slot-2b, branch build/q-4227 = fix/q-follow-up 661704bdfd + this branch (merge 158c9838c0); build/q-4227 is
  a build branch only, never merged. See the run notes appended below when the runs finish.

## Next (lead, 23 December, reader C: MidiGenesis-tmp/rechecks/round2-read-c.md, heading MG-4227; verdict NOT YET)
1. A complete answer is kept when Offline comes at the same moment: src/qt/factory_cli_route.cpp (after send) writes
   net.offline only when the answer is not ok and its code is cli.cancelled. Red test: the stand-in writes a whole answer
   and then hangs (FAKE_CLAUDE_MODE hang with a full fixture), Offline, the answer must be kept.
2. A factory song stopped after Claude Code had started is "uncertain" and says it may be charged (state uncertain, as the
   time limit; src/ai/factory/factory_run.cpp:243-244 classify); Rerun then asks (src/gui/factory_run_page.cpp:411). Correct
   FR-008 and SC-007 ("reported net.offline" -> uncertain for a started program and net.uncertain_delivery for HTTP).
   factoryRunningProgramEndedByOffline expects this.
3. Hole: a running single Claude Code send and a running usage reading stop when another window stores Offline or the
   settings become unreadable: the same watch in CliStudioRoute::send (src/qt/cli_studio_route.cpp:469) and the usage read
   (:1255). A complete answer is kept there too; a stopped one is reported as possibly charged. Red test each.
4. Smaller: a batch pauses at the first send refused net.offline instead of marking the remaining songs failed (nothing was
   sent; it goes on only by the person's click); one more live check after the name lookup in guardedPostJson (src/qt/llm.cpp);
   governance.connection_sites checks that a value is set (not only the text `hr.liveNetwork =`), finds request variables not
   named hr and chains without o.liveNetwork, and lists src/qt/localserver.cpp with its reason (its product caller,
   AiConnectionWiring::localCheck, is this computer only); `midigenesis_ws studio critique` with a local model follows the
   stored Offline like the studio (src/cli_ws/studio_host.cpp:652-660; loopback stays allowed only where MG-589 allows it).
5. offline.md CHK002, 007, 008, 009: fix only the spec. converge.md: FR-008, FR-009, SC-007, SC-008 rows (T017) and the
   branch name (fix/mg-4227-layer2, not fix/mg-4227-live-network; also T009).
6. Plants (patches only, never committed): MidiGenesis-tmp/spec-handover/planted-4227-layer2.patch (MG_PLANT_4227_RUNNING_OPEN)
   and planted-4227-unreadable.patch (MG_PLANT_4227_UNREADABLE_OPEN): apply in the slot, build, run red, restore src.
