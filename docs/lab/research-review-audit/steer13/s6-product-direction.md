# Steer 13 input S6: product direction

Research input for steer.md section 13 ("Steering round 3"), 2026-12-10. Doc-only; nothing was built or run.
Sources are at research/paper ec5c4bf0a and main 64c2a9900 unless a commit is named. Sections 11-12 of steer.md are
read from 3294afcef (`docs/lab/engineering/steer.md`), because the rewrite at 597bcf918 keeps only a short current
version.

## 1. Where the product stands for a songwriter

- **The working loop is offline and plan-first.** `docs/lab/songwriter-guide.md` (reviewed against the freeze build
  3190b5597): write an MGL plan, compile with a seed, check guards with `analyze`, revise the plan (at most 3 rounds,
  then another seed), and hand the .mid or a render to the person. The same loop runs over the CLI, the stdio MCP
  server (projects by id, `candidate.write` grant) or in-app Claude/Qwen with propose-only role tools.
- **What the guide can and cannot say.** Every rule rests on metric values only; "nobody has listened to the trial
  songs" (guide, header). Known traps it documents: `generate --prompt` is the offline planner, not a model; the key
  check reads a pitchless song as C major; "composite" names two different rankers (C_W and C_F). The engine
  avoid-list and the `phrase_bars = 3` fix are not re-measured on the freeze build.
- **The guide is due for one update.** Protocol O amendment O3 item 5
  (`docs/lab/research-review-audit/midi-frozen-vs-optimised-draft.md`, fd0d99f20) adds a "how to make the best MIDI
  files" section after the MIDI lane ends, each recommendation tied to its record and marked exploratory.

## 2. DAW handoff under the owner's rules

**Owner rules in force.**
- No manual DAW steps: "i dont want any manual steps in ableton" (22:25 EST Dec 9, cited in
  `steer12-opp-10-18.md`, OPP-14).
- REAPER is the automated host. The owner approved the download on 12-10 09:28 EST ("Approve download now"; "Lua
  (Recommended)"). REAPER 7.86 x64 is installed with an evaluation licence; the installer and exe sha256 are recorded
  in `docs/lab/engineering/backlog.md` (49a4e4fcc).
- No "tested in Ableton Live" claim. Ableton stays "standard SMF, follows Ableton's documented import rules, not
  tested" (`steer12-opp-01-09.md`, OPP-04 variant; 12.4 Q5).
- ReaSynth renders are inspection audio only, never listening evidence. The REAPER version, installer sha256 and each
  Lua script's sha256 are recorded before any render is cited (49a4e4fcc, research conditions).

**What exists** (3294afcef 12.3.4):
- `cmake/owner/reaper_import.cmake` launches REAPER once, with a timeout of at most 300 s, a done marker and exit 4
  when REAPER is absent.
- `owner-tools/daw/reaper_import_check.lua` imports each file and reports notes through `MIDI_GetNote`.
- `mg_repo_check daw-reaper-reports` compares those reports with the independent SMF reader.
- 41 files were recorded on REAPER 7.86 on Dec 1.
- MG-1090 Part A, the host-free delta program, is implemented. Part B, the host round trip, is open "for the owner
  REAPER run" (937eea273, 7735f8e3d).

**What still blocks a fully scripted loop.**
1. **Sandbox first.** IDEA-12 must come before any REAPER launch, because `clear_project` deletes every track in the
   open project (reaper_import_check.lua:68-75) and the runner does no instance check (reaper_import.cmake:84-85).
   This is the first hard rule of 12.6.3.
2. **The import prompt.** The one-time multi-track import prompt must be preset in an isolated portable profile. The
   exact `reaper.ini` key is unverified (12.4 Q2).
3. **Export.** "Export project MIDI" is a dialog action with no API. The edited file is therefore read back as host
   state or written by a native C++ writer labelled export_not_host, never counted as a host export (12.4 Q3).
4. **Plan text that contradicts the rule.** R8F22-AC01..04 ("Manual/human task where applicable"), MG-1091's Ableton
   manual checklist, and POP-05/POP-06 ("actual host export/edit/reimport", "assign instruments in REAPER and edit
   one note") still assume manual steps (round8-master-plan.md §3.3/§3.5; OPP-04, OPP-07, OPP-14 reviews).
5. **The Lua exception.** It is approved as a planning choice (12.4 Q4). CLAUDE.md on main does not yet name it: a
   grep for "lua" finds nothing.

## 3. Offline-first and consent (CLAUDE.md, "Offline default")

- Zero outbound connections until the person enables a provider. The only permitted endpoints are Claude HTTPS,
  approved compatible HTTPS LLM endpoints, and localhost HTTP (LM Studio/Qwen).
- Every connection requires TLS, host and redirect allowlists, recorded consent, a minimized payload, a secure
  credential store, redacted logs, rate/time/token/cost limits and cancellation.
- The studio offers AI first (MG-585), but contacts nothing before acceptance. The offline fallback is always
  announced.
- None of the following is allowed: a silent switch between remote providers, an automatic resend of an uncertain
  request, telemetry, automatic downloads, or unauthorized spending. Mocks never count as real models.
- Two shortcuts are allowed: pasting a Claude key may connect with the newest Opus (MG-587/588), and a running
  loopback LM Studio model may be offered (MG-589).

**Consequence for direction.** Every item below must run with zero sends by default. The REAPER loop is local
`cmake -P` on the owner's machine only, never in CI (12.3.4 limits).

## 4. What users should get next

The order follows 12.4 Q6 ("FIRST ten, then the pop slice, then section-form editing and the album workflow") and
the 12.6.3 dependency order.

1. **Trustworthy saving and no silent spending.** These come first because they break trust before any MIDI reaches
   a DAW.
   - OPP-20 recovery and progress (MG-1074..1077, MG-1092): `document.cpp:162-166` blocks the UI while a store is in
     flight, so a stalled disk needs a bounded wait (`steer12-opp-19-27-and-sources.md`).
   - OPP-01 fail-closed dry run (MG-1078/1079/1081): mock-spy tests before X06.
   - Correct worst-case pricing: the aisong dry run overstates the cost about 20x (46.70 worst case against 0.14-0.67
     charged, backlog note 49a4e4fcc).
2. **The pop slice, end to end (POP-01..06, OD-R8-11).** Hook spark, first 8 bars, then an 80-bar arrangement,
   delivered as a producer pack.
   - Groove/kick-bass coordination ranks first among the user-facing items (OPP-13, MG-1063..1068). Every existing
     strategy must stay byte-identical when the guide is absent.
   - Motif-to-song follows (OPP-15).
   - The 60 s first-preview target is measured, not promised.
3. **The automated REAPER qualification (MG-1088..1091)** proves that a delivered song opens with the same notes.
   - One scripted loop compares four files with the C++ oracle: the original, the MidiGenesis edit, the REAPER
     read-back, and the REAPER edit (OPP-14 variant).
   - A missing host is recorded as not_run, never as pass.
4. **MIDI quality from the optimised build.** Protocol O compares 40 paired frozen (F) and optimised (O) songs within
   a 300 USD cap (O2).
   - The O preset is maximum plan/role tokens, 32 tool turns and 5 repairs.
   - The primary measure is paired completion. 9 of the 11 failures in M3 hit the 8192 plan-token limit (O1).
   - The owner's blind A/B preferences are the only quality signal.
   - If O wins on completion, the product default for plan tokens and repairs is the obvious follow-up. It is a
     Round 8 product change, not a claim.
5. **Later.** Section-form editing, then the album workflow (E32: auto album saves an mg.album/1 revision, 49a4e4fcc).
   FluidSynth bundling stays a rights study only, after X06 (12.4 Q7).

## Open questions for ChatGPT

1. Should MG-1090 Part B, "the owner REAPER run", become a fully unattended scripted run? It would launch in the
   IDEA-12 sandbox profile and record a missing host or a dialog as not_run. Or does any one-time owner action (for
   example, accepting the evaluation-licence nag) count as a manual step that disqualifies the host?
2. Read-back of host state through `MIDI_GetAllEvts` versus a C++ writer labelled export_not_host: which gives a
   musician the more honest evidence that "the file survives a DAW", given that neither is a host export?
3. If protocol O shows higher completion, which settings should become product defaults? The candidates are plan
   tokens, repairs and tool turns. How should the default trade completion against the worst-case spend a user sees
   in the dry run?
4. Should POP-06's "owner listens and decides" stay a single owner session (no participant study), with time, kept
   material and next improvement recorded? Or should it shrink to a keep/change decision per pair, as research
   proposed for OPP-07?
5. Ableton is the target user's DAW but cannot be claimed. Is "standard SMF, follows Ableton's documented import
   rules, untested" enough for the producer pack's README? Or should the pack also ship a REAPER-qualified receipt
   per song?
