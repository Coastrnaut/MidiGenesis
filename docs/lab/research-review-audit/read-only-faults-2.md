# Faults known only from reading the code, second half: do they happen? (group R40)

Protocol written 2026-12-22, 20:12 EST, before any of the commands below was run on a test case. Until then only help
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
