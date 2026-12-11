# B9: engineering hand-off, making `real_validation fullsong` safe and usable for the 400 USD tools study

Date: 2026-12-10 (EST). Author: research agent B9 for the research lead. Doc-only hand-off to engineering. It proposes
behaviour and tests, not code. Nothing was built, run or sent. No sealed file is edited. No outcome figure is used.

Read: `b2-study400-tools-design.md` (rows NE1-NE7), `tool-use-pilot-feasibility.md`,
`specs/375-mg-375-full-song-workflow/` (spec, contract), and the code on `origin/chore/reserve-share-midi-quality` at
3df1337d6: `tests/tools/real_validation.cpp` (cited as `rv:LINE`), `src/orchestration/full_song_workflow.cpp` (`fsw:LINE`),
`include/midigenesis/orchestration/full_song_workflow.h`, `include/midigenesis/ai/toolloop.h`. Round 8 state read from
`origin/round8/integ` at 9de1090c7 (`.autonomy/ledger.json`, `round8-master-plan.md`). Line numbers in b2 (1967-2090) are
from an older build; on 3df1337d6 `cmdFullSong` is `rv:2026-2182`.

## 0. Summary

- The route is close to usable at its core. `fsw` already takes an optional `ComposeRequest` (`fsw:316`), already
  separates the two variants only at the send step (`fsw:391-401`), and the critique stage is offline (`fsw:446-456`).
- The paid wrapper around it is not safe. It ignores `--dry-run` and sends (`rv:2026-2182` never reads it; deviations.md
  item 25: 1.451910 USD, 2 uncertain requests). Its `--mock yes` has no scripted adapter. It has no per-song cap, no W,
  no brief input, no form option, no tool-turn bound, no checkpoint settings check, keeps no MIDI file and records a
  stale approval text.
- Proposed: keep the dry-run fix inside MG-1078 (its scope already names it), and add **three new Round 8 features** on
  one group branch in G18, after MG-1078 and MG-1079: **FS-A safe spend path (M)**, **FS-B study inputs (M-L)**,
  **FS-C records and resume (M)**. About 11-15 h in total. NE5 (oracle) and NE6 (pair driver) stay outside the route.
- Planning arithmetic from the code constants (section 5) shows arm T's worst case W at the full form with the default
  8 tool iterations is several hundred USD per song. b2's "per-song cap = arm T's W" cannot work there. A tool-turn bound
  and the form ladder are needed before any cap is set.

## 1. Route facts (file:line)

| # | Fact | Evidence |
|---|---|---|
| R1 | `fullsong` has no dry-run. A `--dry-run yes` is ignored and the run sends. | `rv:2026-2182` has no `dry-run` read; bench parses it strictly (`rv:2309`), aisong too (`rv:3013`). deviations.md item 25; v2/deviation-log.md:101; findings-backlog FB-012. This is why CLAUDE.md says "Never use real_validation fullsong --dry-run as a no-send probe". |
| R2 | The key ring is used only when `--share` is given. b2's "reads one `--key-file`" is partly out of date. | `resolveShare` sets `g_share.ring` (`rv:5054-5101`); `ChainBuilder::init` takes the ring branch (`rv:1301`); a real Claude run without `--share` is refused (`rv:1318`). |
| R3 | `--mock yes` on fullsong is not a mock. No scripted adapter is installed, so the real Claude adapter is built. With `--share` it would send a fake key to the real endpoint. Without `--share` it reads `--key-file` (first account only, `rv:1336`) and sends real requests outside the ring, against `--spend-file` (empty means 0 committed). | No `setAdapterBuilder` in `rv:2026-2182`; bench (`rv:2417`) and aisong (`rv:3178`) install one. Legacy branch `rv:1318-1340`; `spendTotal` returns 0 for a missing file (`rv:242-262`). |
| R4 | `--cap` is a cumulative share cap, not a per-song cap. | `rv:5061`, `rv:5096`; wire guard compares the share's committed total plus in-flight plus worst against it (`rv:456`). |
| R5 | No worst case W per song. The only check is per request, at send time. | Wire guard `rv:445-470`; W helpers exist (`dryCellUsd` `rv:1171`, `dryCaps` `rv:1189-1224`, `finishDryRun` `rv:1227`) but fullsong does not call them. |
| R6 | One fixed song. The wrapper always composes the MG-060 reference, and the system prompt hard-codes it. | `rv:2051` `orch::offlineReference()`; `rv:1702` "progressive trance study in D minor at 128 BPM"; `fsw:32-43` (seed 2026). The core already accepts `FullSongOptions::request` (`fsw:316`, header line 74); the wrapper never sets it. |
| R7 | The form is fixed at 7 tracks, 160 bars, about 140 eight-bar windows. Only `--windows` (`all`, `first-window-per-track`, `keys:`) narrows which windows go to the provider; the rest are filled by the native engine. | `rv:2055`, `rv:2093-2099`; `fsw:367` offline jobs. |
| R8 | Tool iterations per window attempt are not an option. The tool loop default is 8 provider calls per attempt, times (repairs + 1) attempts. | `toolloop.h:52` `maxIterations = 8`; `fsw:385`, `fsw:401` (no options passed). |
| R9 | Checkpoint and no-resend exist and work per request. The key is the window key only. There is no settings line, so a resume with other flags is not refused. | `rv:2046`; `Checkpoint` `rv:732`; `ReplayProvider` `rv:775-830` (request-hash check, `real.uncertain` at `rv:819`); `windowKeyOf` `rv:2008`. aisong's settings check: `rv:3235-3269`. |
| R10 | After any failure or refusal the wire guard halts the run: every later window fails with `real.halted`. The workflow still finishes; the exit code is 3. | Header `rv:13`; `rv:445`; `rv:2181`. |
| R11 | The two variants share the user turn and the system text. Only `--check-draft yes` adds different suffixes, and `--rich-tools yes` adds tools in T only. | User turn `fsw:169-183`; system `rv:1691-1714`; suffixes `rv:2079-2087`; rich tools `rv:2088`. |
| R12 | Arm P sees no harmony. The system and user turns carry tracks, section and bars, but no chords. Arm T can read the skeleton's chords and notes through the tools. So "tools on" also means "more information". | `rv:1691-1714`, `fsw:169-183`; tools `rv:1753-1951`, MG-374 tools `fsw:396`. |
| R13 | No song file is kept. `fullsong` never calls `g_songs.keep` and has no `--keep-copy`. | aisong keeps at `rv:3591`; bench at `rv:2486`. |
| R14 | `result.json` lacks aisong's process fields: `mock`, `note`, `cap_usd`, `committed_before_usd`, `chain_layers`, `utc`, `brief`, `seed`, kept-song paths. It records the Round 5 approval text `kApproval` (`rv:2142`). The report's cost is "illustrative: 1 micro-unit per token" (`fsw:494`) next to the real wire totals. | `rv:2140-2181` vs aisong `rv:3184-3234`, `rv:3591`. |
| R15 | Options are lenient. `--repairs`, `--critique`, `--workers`, `--max-tokens`, `--timeout` use `Args::num`, which falls back to the default on a bad value. `--check-draft`, `--rich-tools`, `--no-think` and `--windows` treat any unknown value as off or `all`. An unknown `--variant` exits 2 with no message. | `rv:874-878`, `rv:2036`, `rv:2076-2096`; strict helpers exist (`strictYesNo` `rv:980`, `strictIntOption` `rv:2882`). |
| R16 | Exit 0 does not mean the song is whole: failed or quarantined windows still give 0 if nothing halted the wire. | `rv:2181`; stage counts in the report (`fsw:203`, `fsw:282`). |

## 2. Needed changes

Each item: problem, proposed behaviour, acceptance test (planted, mock or local Qwen only; no paid call), risk. "Spy"
means the transport counters (`qt::transportCounters`, already read at `rv:2135`, `rv:2139`) or MG-1078's transport spy.

### C1. No-send dry run with worst case W (NE2)

- **Problem.** R1, R5. A dry run sends. There is no per-song W, so no cap can be set from it.
- **Behaviour.** `fullsong --dry-run yes` is strict (yes or no). It builds no chain, reads no key, writes no ledger
  line and sends nothing. It writes `<out>/dry-run.json` (`mg.real.dry_run/1`, the same writer as bench and aisong) with
  one cell per window and a run total. Each window cell prices (repairs + 1) attempts. In P an attempt is 1 request. In T
  an attempt is the tool-turn bound (C5) requests, growing as `dryCellUsd` does. The first input is the real
  system and user text of that window plus the offered tool definitions, not the fixed estimate 4000 (`rv:2092`). Cells
  for windows not sent to the provider (`--windows`) are 0. It records variant, form, brief id, seed, tool-turn bound,
  repairs, max tokens, effort and model, and applies `dryCaps` (share, combined cap, hard stop). The fix itself belongs
  to MG-1078; the W rules for fullsong are this item.
- **Acceptance.** (a) Planted: `fullsong --dry-run yes` for both variants with a mock key-ring ledger: spy counts 0,
  ledger and share spend files byte-unchanged, `dry-run.json` present, exit 0. (b) A planted ledger with too little room
  gives verdict refused, exit 3, spy 0. (c) `--dry-run maybe` exits 2, spy 0. (d) Golden: W for a 2-window form equals
  hand arithmetic from `dryRequestUsd`. (e) W of T is at least W of P for the same settings; W grows with the tool-turn
  bound and repairs. (f) Mutation: removing the dry-run branch makes (a) fail.
- **Risk.** Low. The real input text depends on the brief, so W must be computed from the same request builder the run
  uses, or W can understate. Test (d) guards that.

### C2. Real mock path and no `--key-file` on fullsong (NE1, part)

- **Problem.** R2, R3. `--mock yes` reaches a real adapter. The legacy `--key-file` route still exists for fullsong.
- **Behaviour.** `fullsong --mock yes` installs a scripted adapter (as bench and aisong do), with scripts that cover:
  valid answer, invalid answer then valid (repair), tool calls then answer, never-ending tool calls (loop limit), and
  a transport timeout after dispatch (uncertain). Mock results are labelled mock. `--key-file` on fullsong is refused
  (exit 2). A Claude run without `--share` stays refused (exit 3). A mock key-ring run needs `--key-ring-ledger` (already
  so, `rv:5078-5085`).
- **Acceptance.** (a) `--mock yes` both variants on a 2-window form: spy counts 0 real transport attempts; mock adapter
  calls equal the expected count (P: windows x attempts; T: plus tool turns). (b) `--key-file X` with any other options
  exits 2, the file is never opened (planted unreadable path), spy 0. (c) `--provider claude` without `--share` and
  without `--mock` exits 3, spy 0.
- **Risk.** Low. Removing `--key-file` from fullsong must not touch bench or aisong behaviour (byte-identical defaults).

### C3. Per-song cap and share accounting (NE1)

- **Problem.** R4. The only limit is the share's cumulative cap. A study needs a per-song limit, equal in both arms,
  so a long T song cannot drain the share.
- **Behaviour.** New strict `--song-cap-usd X`. Before each send the wire guard also checks this run's charged plus
  in-flight plus the request's worst case against X. A refusal stops the song (`real.song_cap`), recorded as a cap stop,
  not as a provider failure. The share cap, the combined cap, the hard stop and the key ring's announced rollover stay as
  they are. `result.json` records the song cap, charged, reserved and the stop reason. For a Claude run on the ring the
  song cap is required (exit 2 without it), and it must not exceed the share's room.
- **Acceptance.** (a) Mock ring run with a song cap smaller than the second request's worst case: exactly 1 mock send,
  then `real.song_cap`, nothing more sent, ledger shows 1 charge and no open reservation. (b) Two concurrent mock runs
  with the same share cannot both pass the check (reuse MG-1079's concurrent-reservation test, R8F39-AC02). (c) Missing
  `--song-cap-usd` on a ring run exits 2, spy 0.
- **Risk.** Medium. The cap stop must be distinguishable from a provider failure in the record, or the oracle (NE5)
  will mix them. Overlaps MG-1079's "per-attempt allowance"; build on its reserve rather than a second mechanism.

### C4. Brief and seed input instead of the fixed reference (NE3)

- **Problem.** R6. Every song is the same reference song with the same skeleton and prompt. A study on it is one brief
  (b2 risk 8).
- **Behaviour.** New `--brief-file PATH --brief-sha256 HEX --brief-id ID --seed N`. The brief file is a small JSON
  object with only the `ComposeRequest` fields the study needs (title, preset, tempo, key, meter, form or sections,
  roles) and an optional short free-text line. It is read once, hash-checked, and refused with exit 7 on a missing file,
  sha mismatch, unknown key, wrong type or out-of-range value (the aisong preset rules, `rv:95-101`). The wrapper passes
  it as `FullSongOptions::request` with the given seed. The system prompt is built from the request (preset name, key,
  tempo, meter, tracks, section), never from fixed text. Without `--brief-file` the run is byte-identical to today
  (reference request, same prompt). The brief and its hash are saved before the first request.
- **Acceptance.** (a) Golden: no brief gives byte-identical requests (request hashes) to the current build on a mock
  run. (b) Two planted briefs give different skeletons and different system text; the text names the brief's key and
  tempo, not "D minor at 128 BPM". (c) Same brief and seed twice: identical skeleton hash and request hashes. (d) Each
  refusal case exits 7, writes nothing, spy 0. (e) `result.json` carries brief id, hash, seed.
- **Risk.** Medium. Some presets may compose sections whose windows do not split cleanly into 8 bars; `studyWindows`
  must be checked on every form of the ladder (C5). The free-text line enters the prompt of both arms identically.

### C5. Form size and tool-turn bound

- **Problem.** R7, R8. The full form is about 140 windows, and T may use 8 calls per attempt. Section 5 shows W is far
  above any per-song budget the study can afford.
- **Behaviour.** The form comes from the brief (C4: form or sections, roles), so the NR3 ladder (160 bars 7 tracks; 3
  sections 64 bars; 4 tracks) is chosen by the brief set, not by a new flag. Add a strict `--tool-turns N` (1..8,
  default 8 = today) passed to the tool loop's `maxIterations` in T only, recorded in `result.json`, `dry-run.json` and
  the checkpoint settings. P ignores it but records it. `--windows keys:` stays for matched subsets.
- **Acceptance.** (a) Mock T run with `--tool-turns 2` and a never-ending tool script: exactly 2 calls per attempt,
  then `tool.loop_limit` (or MG-1101's final turn, C7). (b) W falls as N falls (C1 golden). (c) Each ladder form gives
  the planned tracks, bars and section counts, 0 notes outside their window, on an offline run. (d) Default build with
  no new flags: byte-identical requests.
- **Risk.** Low for the flag. The research choice of N is part of the estimand ("tools offered with at most N turns")
  and must be frozen in the protocol.

### C6. Checkpoint, resume and no resend of uncertain requests

- **Problem.** R9, R10. The per-request replay and `real.uncertain` work, but a resume with other settings is not
  refused, and the checkpoint key does not name the song. Reusing one checkpoint file for another brief or variant gives
  hash-mismatch refusals or false "uncertain" entries instead of a clear refusal.
- **Behaviour.** The first line of a fullsong checkpoint is a settings line: variant, brief id and hash, seed, form,
  tool-turn bound, repairs, critique rounds, max tokens, effort, model, check-draft, tool set, song cap. A resume with any
  difference exits 2 before anything is sent (as aisong, `rv:3235-3269`). A dispatched request with no saved answer is
  never resent: the window fails with `real.uncertain`, and the run ends with no further send (the wire guard's halt).
  The song is then "not acceptable" (b2 section 3, item 1). No automatic retry anywhere.
- **Acceptance.** (a) Mock run killed after the k-th dispatch (the existing kill hook, `rv:316`): the resume replays
  k-1 answers (spy 0 for them), records 1 `uncertain_not_resent`, sends nothing for that window, and ends. (b) Resume
  with a different `--variant`, `--brief-id`, `--tool-turns` or `--repairs`: exit 2, spy 0, checkpoint unchanged. (c)
  Replay of a saved answer whose request hash differs: `real.replay_diverged`, nothing sent (existing, keep the test).
  (d) Local Qwen run (0 USD) killed and resumed once on a 2-window form: same final hash as an uninterrupted run when no
  request was in flight at the kill.
- **Risk.** Low. MG-1079 owns the general no-resend rule; this item only binds the fullsong settings.

### C7. Matched prompts: only the tool definitions differ

- **Problem.** R11, R12. With `--check-draft yes` the two arms get different instruction text. Arm P has no harmony
  context while T can read it through tools. MG-1101 (final turn without tools at the loop limit) would change T's
  behaviour only.
- **Behaviour.** For one brief, seed and settings, every P request and the first T request of each attempt are equal
  except the `tools` list and one recorded T-only sentence. The T-only sentence and the shared check-draft text are
  constants, quoted in `result.json` (`instruction_shared`, `instruction_tools_only`). A strict `--context chords|none`
  (default none = today) adds the same chord and section summary to the system text of both arms, so research can choose
  whether tools add information or only checking (owner or research decision, section 6). The MG-1101 final turn is
  recorded as on or off in `result.json`, and the study pins one value.
- **Acceptance.** (a) Mock pair, same brief and seed: strip the `tools` field and the recorded T-only sentence; the
  remaining request hashes of P's first attempt equal T's first request of each attempt, window by window. (b) With
  `--context chords` both arms' system text contains the same chord summary; with `none` neither does. (c) A planted
  change of one character in the T system text fails (a).
- **Risk.** Medium. Repair turns differ in content because answers differ; the test compares only first requests of
  each attempt plus the repair template, not repair contents.

### C8. `result.json` aligned with aisong, and the song kept

- **Problem.** R13, R14, R16. No `.mid`, stale approval text, missing process fields, exit 0 on a broken song.
- **Behaviour.** Add to `result.json`: `mock`, `note`, `utc`, `cap_usd`, `song_cap_usd`, `committed_before_usd`,
  `chain_layers`, `brief` (id, hash), `seed`, `form`, `tool_turns`, `context`, `instruction_*`, `final_turn_without_tools`,
  per window outcome (accepted, repaired, quarantined, failed with code, cap stop, uncertain), first-attempt acceptance
  count, and `kept` (path and sha256 of the `.mid`). Replace `kApproval` with the share's approval label and the run
  record (MG-1078's `mg.auth/1`). Rename the report's illustrative cost so it cannot be read as USD. Keep every song as
  `.mid` plus `.mgproj` through `g_songs.keep` (arm = variant, unit = brief id), and support `--keep-copy` with the verify
  pass. Exit codes: 0 only when the run ended normally; a separate field says whether every window was accepted (the
  oracle decides "acceptable", not the exit code).
- **Acceptance.** (a) Mock run: every listed field present; schema check against a golden key list shared with aisong.
  (b) The kept `.mid` re-hashes to the recorded sha; `--keep-copy` verify passes; a planted byte flip fails it (exit 4).
  (c) A mock run with one quarantined window records it per window. (d) No key material or transcript in any file (F10
  scanner, MG-1080).
- **Risk.** Low. Field names must be frozen before the protocol cites them.

### C9. Strict options and no-send refusal tests (NE4)

- **Problem.** R15. Bad values fall back silently, which can change an arm without notice.
- **Behaviour.** Every fullsong option is strict: integers through `strictIntOption` with ranges (repairs 0..4,
  critique 0..3, workers 1..16, max tokens 1..128000, tool turns 1..8, timeout bounded), yes|no flags through
  `strictYesNo`, `--windows` one of `all`, `first-window-per-track`, `keys:` with known keys, `--variant` one of three
  with a message. T-only options (`--rich-tools`, `--tool-turns` other than default) given with `plan_only` are recorded
  and ignored only if the protocol says so; otherwise refused (b2 NE4 says refused). Unknown option names exit 2. Every
  refusal happens before the workspace, chain or ledger is touched.
- **Acceptance.** For each option a table-driven test: bad value exits 2, spy 0, no file written in `--out` except an
  error line, ledger unchanged. Defaults with no options: byte-identical requests to the current build on a mock run.
- **Risk.** Low. Existing recorded command lines (MG-375 real runs, X38) used some of these flags; strictness must
  accept every value they used.

### C10. Qualification runs (NE7, engineering part)

- **Problem.** None of the above counts until it is run end to end on the qualified release.
- **Behaviour.** A mock run and a local Qwen run (loopback, 0 USD) of both variants on the smallest ladder form, with
  two planted briefs, the chosen tool-turn bound, check-draft and context settings, through dry run, run, kill and
  resume, keep-copy verify. Evidence: spy counts, `dry-run.json`, `result.json`, checkpoint, kept files.
- **Acceptance.** All C1-C9 tests green in the gate; the Qwen pair completes or fails with a recorded per-window
  reason; spy shows only loopback attempts; share spend unchanged.
- **Risk.** Qwen is slow (`--timeout 900`) and may not use tools at all (MG-607 note). That is a feasibility fact, not a
  defect.

## 3. Round 8 ids that already touch this (round8/integ 9de1090c7)

| Id | Name | Overlap | Gap left |
|---|---|---|---|
| MG-1078 | F39-A Authorization record and real dry-run | Scope names "fixes cmdFullSong ignoring dry-run, real_validation :1967", transport spy, unknown keys refused, `mg.auth/1`. AC: R8F39-AC01 ("Synthetic fullsong with transport spy ... Zero transport attempts and worst-case preflight"), AC04. | The fullsong W rules (C1 cell shape, T tool turns, real input text). Put C1 here, or let FS-A extend it. |
| MG-1079 | F39-B Share cap, durable reserve, no resend, deadlines, truncation | Cumulative share cap vs per-attempt allowance, uncertain never resent (R8F39-AC02, AC03). | The per-song cap (C3) and fullsong checkpoint settings (C6). |
| MG-1081 | F39-D Paid program split into `mg_real_run` | Moves `real_validation` out of `mg_qt_tests`. | None; FS-* must land on the new target's files. |
| MG-1101 | F39-E Final turn without tools at the loop limit | Changes T's behaviour at the tool-turn bound. | Record it per run (C7); research pins on or off. |
| MG-1080 | F39-C Payload minimisation and leak checks | Leak scan of records. | Used by C8 (d). |
| MG-1043, MG-1044 | KIT-02 operation registry and modes; KIT-03 attempt lineage and replay | Zero-transport mode under mock, replay with no model call, lineage fields. | Could host the NE6 pair driver; not the route. |
| MG-1109 | Scoped paid request builder | Another paid route in the same kit. | None for fullsong. |
| Sweep item 1 | `fullsong` honours `--dry-run yes` (master plan 10.4) | Same as MG-1078. | Same. |

No ledger entry on round8/integ names a fullsong brief input, form option, tool-turn bound, per-song cap, settings check,
kept MIDI or result alignment. The highest id there is MG-1126; new ids are the lead's allocation.

## 4. Proposed features, order and estimate

One group branch in G18 (Wave 4, start X06), files `tests/tools/real_validation.*` (or the `mg_real_run` files after
MG-1081), `src/orchestration/full_song_workflow.cpp` and its header, and new mock-transport tests. No product UI.

1. **MG-1078 (existing)** takes C1's no-send branch and transport spy. FS-A adds the fullsong W cells if MG-1078 lands
   first without them.
2. **FS-A, fullsong safe spend path (M, about 4-5 h).** C1 W cells, C2, C3, C9. Predecessors MG-1078, MG-1079. Nothing
   paid may run on fullsong before FS-A passes.
3. **FS-B, fullsong study inputs (M-L, about 4-6 h).** C4, C5, C7. Predecessor FS-A (shares the option parser and the
   dry-run request builder). Split C7's `--context` out if FS-B runs over 3 h (cycle-time rule 7).
4. **FS-C, fullsong records and resume (M, about 3-4 h).** C6, C8. Predecessor FS-B (the settings line names brief,
   form and tool turns). C10 qualification runs at the end of FS-C on the qualified release.

Total about 11-15 h after MG-1078 and MG-1079. Outside the route: NE5 (song acceptability oracle, `mg_evidence`) and NE6
(order file and pair driver; MG-1043/1044 area) can start in parallel on fixtures, since they read only the frozen
`result.json` field list from C8.

## 5. Planning arithmetic for W (not a measurement)

From the code constants only: opus 5.5 price (`rv:215-218`: input 4, cache write 5, output 20 USD per million tokens),
the wire guard's worst case (input estimate + 400 at the higher input rate, plus max tokens at the output rate), the
dry-run growth rule (each later request adds max tokens + 4096, `rv:1157-1175`), first input 4400 tokens (the wrapper's
estimate 4000 + 400), max tokens 3000, repairs 2 (3 attempts per window, each attempt a fresh request in `fsw:385-390`).

| Form (windows) | P per song | T, 8 tool turns | T, 4 | T, 2 |
|---|---|---|---|---|
| 160 bars, 7 tracks (140) | 34.4 USD | 692.8 USD | 227.2 USD | 83.8 USD |
| 64 bars, 7 tracks (56) | 13.8 USD | 277.1 USD | 90.9 USD | 33.5 USD |
| 64 bars, 4 tracks (32) | 7.9 USD | 158.3 USD | 51.9 USD | 19.2 USD |

These are reservation ceilings, not expected spend. Real input text with the schema and tools can be larger than 4400
tokens, which raises them. Reading: with the default 8 tool turns no ladder form has a per-song W that the 400 USD study
can use as a cap. Research needs to choose a tool-turn bound and a smaller form together, and may need a per-song cap
below W, with cap stops counted as "not acceptable" (b2 risk 3). The only cost observation is the accidental X38 run
(deviations.md item 25: about 1.31 USD charged for 42 results), which is feasibility input only.

## 6. Decisions this hand-off leaves to research or the owner

- Information asymmetry (R12): tools add information, or `--context chords` for both arms so tools add only checking.
- The check-draft T-only sentence (C7), and whether critique rounds are 0 (b2 recommends 0; the wrapper default is 1).
- MG-1101 final turn on or off for the study build.
- Tool-turn bound N and form from the NR3 ladder, frozen from the C1 dry run before the pilot.
- Per-song cap rule: W of T if it fits, otherwise a fixed cap with cap stops counted against the arm.
- T-only options with `plan_only`: refuse (b2 NE4) or record and ignore.

## 7. Boundaries

Doc-only. No code, build, binary, token, paid call or ledger change. No sealed file edited. No RC1 or pilot outcome was
read. Engineering decides ids, file layout and exact option names; the tests above are the acceptance this research
lane will check before it signs NE1-NE4 and NE7 as ready.
