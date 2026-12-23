# Faults known only from reading the code, second half: do they happen? (group R40)

Protocol written 2026-12-22, 20:04 EST, before any of the commands below was run on a test case. Until then only help
texts, the ledgers and the source at `c1605ffea8` had been read. Exploratory. No provider, no network, no paid call, no audio.

## Protocol

**Question.** Twelve research items hold a fault that was found by reading. Does each one happen in the running program?

**Programs.** Copy of `build-proto-c1605ffea8` (121 files, all equal to its SHA256SUMS). Used: `midigenesis_ws.exe`,
`midigenesis.exe`, `mg_evidence.exe`. The only "model" is the program's own scripted mock (`--provider mock:FILE`) or the
factory's mock arm, with replies that I wrote. The person's consent file, settings folders and home are pointed at the work
folder, so nothing of the owner's is read or changed. Every key variable is removed from the environment.
`mg_real_run.exe` and the studio window are not started.

**Verdicts.** *Happens*; *does not happen*; *fixed since*; *cannot be reached* (no shipped command leads there without the
studio window or a build). A case counts only if its control comes out the other way. Each case runs twice in fresh folders;
different answers void it.

| Item | Claim | Smallest input | Happens if | Control |
|---|---|---|---|---|
| RP-742 a | an export says no model took part although one wrote the notes | mock model writes the plan (`song create`), person approves; mock role proposes a bass, person accepts | `--ai-provenance` gives `no_model_written_version` | a song made by the person only: not marked |
| RP-742 b | offline work is marked as AI | `auto run --provider offline`; accepted `part add` proposal | the export is marked | same control |
| RP-524 | an imported mark is lost on the next export | marked MIDI and MusicXML imported, exported again with the option | no mark in the new file | the first export has the mark; an unmarked file stays unmarked |
| RP-522 | written rests and notes have the wrong length | note of 1.25 quarters, empty 7/8 bars | value and dots differ from `<duration>` | a plain 4/4 plan: 0 differences |
| RP-553 | a JSON plan in a code fence is a failed plan | one valid plan sent bare, fenced, and with prose | bare accepted, fenced refused | a broken plan is refused in every wrapping |
| RP-434 | a call never sent counts as a fast call | call record with one refusal before sending (0 ms) and one answer of 900 ms | the summary counts 2 known times | the refusal without a time: counts 1 |
| RP-468 | a plan cut at the output limit is not continued | mock plan reply with stop reason `max_tokens`, second half ready as reply 2 | one call, no plan | the same text with a normal stop |
| RP-470 | the last message does not say that a role fell back | mock role reply cut at the limit | the result does not name the cut | the same reply with a normal stop |
| RP-593 | a cut-off or empty reply is shown as a full answer | mock reply cut, and empty | outcome "ok" without a word on the cut | a normal reply |
| RP-665 | stored MIDI hashes have no writer version | records of the factory post step, the chart check and `lab arm` | hash present, no version field | the song export manifest, which has one |
| RP-671 | no field says which sections are model-written | song from a mock plan | no per-section field in result, history or sections | none possible: absence only |
| RP-681 | the settings page says less than what is sent | mock role asks for the notes tool | notes are returned to the "model"; the page text names only counts and ranges | statistics-only mode: no notes |
| RP-717 | a quoted approval time in the future, a wrong zone or a missing range is not refused | `mg_evidence attempt-ledger append --now` with a future time and a local time; mock factory plan of 3 cells run with a cap of 1 | accepted or "complete" | a malformed time is refused; the full run is complete |

For RP-434, RP-470, RP-593 and RP-681 the claim is about the studio window. There the command shows only the part that the
command line shares with the window; the rest is marked "code only".

**Changes to this table after a first look** are listed under "Results", with the reason.

**Scripts and inputs** (written after trial runs t1 to t4, before the counted runs a and b). `run40.py` c76bbbb6740b96cb… in
`C:/GIT/MidiGenesis-tmp/research-r/runs-40/`; every command line is in `commands.jsonl` there. Inputs, first 16 digits:
*brief01.json d311408302b75e0a, *funk.mgchart a855f5084e582d59, *main-01.mgl e3a35045d87c76d5, *main-07.mgl 959dc91b6e9d148a, *max-pitch.json fa65b70af6a2743d, *planted.mgl 6c684ddeca818f26.
Small public files of the repository at `c1605ffea8`, except `planted.mgl`, which is the planted plan of
`rp522-rp629-rp357-runs.md`.

**Changes made during the trials, with the reason**

1. RP-742 and part proposals: a song that still has its plan refuses every proposal (`plan_not_merged`, known, MG-4112).
   These cases use the same song imported as MIDI, so without a plan.
2. RP-742 b: `auto run --arm single` stores no agent version, so `auto revise` was added. Both are reported.
3. RP-470 uses `role run`; RP-593 uses `provider send`. No command prints the studio window's own last message.
4. RP-553: the research comparison's reader has no shipped command. The same three wrappings were sent to `song create`.
5. RP-717: the control (a malformed time is refused) already failed in the trial; the case is kept as it is.
6. RP-524: the workspace program cannot read MusicXML, so the classic program was added.

## Results

Counted runs a and b, 2026-12-22, 20:12 to 20:14 EST; 17 cases, each twice in fresh folders. After random ids and clock
times are taken out, 16 cases are equal line by line. The 17th (`provider send`) differs only in the hash of a file that
holds a random attempt id; the files are equal without that id. The owner's own consent file was not touched (last
changed 18:53, before this work). Text written 20:15 EST.

All commands start with `midigenesis_ws studio` unless another program is named. `P` is a song folder made by
`midigenesis_ws import main-01.mgl --into P --seed 1`. Mock cases need `consent record --scope mock --i-agree` and
`budget set --session studio --max-requests 20` first.

| Item | Verdict | Shown by | Owner |
|---|---|---|---|
| RP-742 a, model wrote the plan | **happens** | `song create --project P --brief brief01.json --provider mock:plan.mock.json --until approve --approve --seed 7`, then `export --project P --branch song-e07910f0b9b7 --format mid --ai-provenance --out X`: `marked: false, no_model_written_version`, although the plan's source is `model` | MG-3997 (pending) |
| RP-742 a, accepted role proposal | does not happen on the command line | `role run bass_specialist`, `proposals accept`, the same export: marked | the studio's own route: MG-3998, MG-4146 (code only) |
| RP-742 b, offline work marked | **happens** | `auto revise --project P --plan main-01.mgl --constraint max-pitch.json --arm located-repair --rounds 4 --seed 1` and `part add --role pad` with `proposals accept`: both export as "AI-assisted; models=unknown model". `auto run --arm single` is not marked | MG-3997 |
| RP-524 | **happens** | `export --input song.mid --format mid --ai-provenance` on a marked file: `no_model_written_version`, mark gone. Also `midigenesis export song.mid --out O.mid`, `midigenesis midi-export song.mid --dir D`, and both from a marked MusicXML file. No warning. The imported project still holds the text; the exporter does not use it | MG-4000 (pending) |
| RP-522 | **happens** | `export --format musicxml`: planted song 3 of 5 rests and 1 of 13 notes wrong (a rest of 3.5 quarters is written as a half rest); main-07: 71 of 730 rests, 0 of 1,579 notes; control main-01: 0 of 1,545. The MIDI export names no lost plan data | MG-4003, MG-4004, MG-4005 (pending) |
| RP-553 | in the comparison tool: **cannot be reached**; the same fault **happens** in `song create` | `song create ... --until plan`: bare JSON accepted; fenced, with prose, and both: exit 10 `studio.provider.malformed_reply`. A broken plan is refused bare and fenced, but only the bare one gets the plan's own error and a repair turn | MG-3966 for the comparison tool; none for `song create` |
| RP-434 | **happens** in the summary; that the studio stores 0 ms is code only | `audit export with0.json --out O`: one refusal before sending (0 ms) and one answer (900 ms) give 2 known times; without the time: 1 | MG-3995 AC-3 (pending) |
| RP-468 | **happens** | `song create` with a plan cut at `max_tokens` and the rest ready as reply 2: 1 call, exit 10, "not a JSON object". Nothing says that the reply was cut | none for the continuation; MG-2979 (pending) for the words |
| RP-470 | **cannot be reached** (studio window) | the command line is clear: `role run` with a cut reply gives exit 7 and `tool.truncated ... cut off (max_tokens)` | MG-4002 (pending) |
| RP-593 | AI panel: **cannot be reached**; the same fault **happens** in `provider send` | cut reply that is still whole JSON: exit 0, outcome `sent`, no stop reason in result or run file. Empty reply: refused, but called "not a JSON object" | MG-3996 for the panel; none for the command line |
| RP-665 | **happens** in two of three places | `midigenesis midi-export funk.mgchart --dialect funk --reader-check` and `midigenesis factory post reply.txt --dialect funk --song S --json`: hash, no writer version in the answer or the five stored files. `lab arm --arm A0 --prompt P01 --seed 1` does name it (`midi_hash_basis: smf_v1`) | MG-3967 (pending) |
| RP-671 | **happens** (a missing field) | the result of `song create`, `history list` and `song sections` for the RP-742 a song: source and fallback for the whole song, nothing per section | none; MG-2187 asks only for a label on the song |
| RP-681 | tool side **happens**; page side read from the program file | `role run melody_specialist --task "work on the lead only" --content-scope literal-notes --events`, mock asks for the notes of KEYS: `executed: true`. The page text in `midigenesis_studio.exe` names a "musical summary ... note count and pitch range". With `statistics-only` the call is refused | MG-3991 (text), MG-3993 (limit), both pending |
| RP-717, times | **happens**, wider than claimed | `mg_evidence attempt-ledger append --run-dir D --stage s --cell c --attempt 1 --status started --backend none --now yesterday`: exit 0, stored as `"utc": "yesterday"`. Also a time in 2031, a time without a zone and one with -05:00 | MG-2110 AC-5 (pending) asks for a zone at start; none for a future or unreadable time |
| RP-717, range | does not happen in the factory | `midigenesis_ws factory run ... --cap-cells 1` with 3 planned: exit 4, "delivered 1 of 3", envelope `open` | n/a |

### Faults not in the claims

- **A cut plan can pass as a finished one.** `song create` with a whole plan text and stop reason `max_tokens`: exit 0,
  source `model`, no word about the cut. `dispatchProvider` (`src/cli/studio/studio_provider.cpp:441-474`) hands on
  the text and drops the stop reason; so RP-468, RP-593 and this have one cause on the command line. Only the mock and
  replay run there, so no paid call is affected. No MG id found.
- `attempt-ledger append --now` takes any text (above). This record is used by paid lines.

### Limits

- The model is always the mock. That a real Claude plan is also left unmarked follows from the code (the rule reads only
  author and provider), not from a run. MG-3997 says that the mock should *not* count, so its test needs another source.
- **Not tested:** anything in the studio window: the AI panel (RP-593), the last session message (RP-470), the applied
  candidate (RP-742), what the studio stores for a refused call (RP-434), and the settings page as shown (RP-681). That
  the studio never turns on the plan continuation was seen by a search only (`setContinuation` has no caller in `src/`).
- For RP-681 the program says that the notes tool ran. The text that the "model" got back was not seen.
- RP-717: approval times quoted in documents against commit times, and the missing report hash, have no command to test.
- One small song per case; the counts for RP-522 agree with `rp522-rp629-rp357-runs.md` (main-07: 71) on an older program.

### Sentences in the papers

None is contradicted. `manuscript.md:415` ("in the frozen build ... no provenance") speaks of the frozen build. A sentence
about the current program must not say that the mark is reliable: it is missing for a model's plan and set for offline work.
