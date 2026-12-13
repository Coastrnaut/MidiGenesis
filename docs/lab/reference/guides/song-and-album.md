# Making a full song and an album (MG-640)

This chapter walks through making one full-length song, and then an album, as MIDI with Claude, a local Qwen model
in LM Studio and the offline engines. It follows the research lead's production strategy
(`docs/lab/production-strategy.md`, stages S0 to S8) and names, for every step, the command, studio action or MCP tool
that does it today. CTest `docs.song_album_guide_mg640` checks every command, option, MCP tool, metric id and preset
named here against the live command line, both MCP servers' tool lists, the metric catalogue and the preset list of
the build, and checks the reference table at the end against them.

Three rules run through the whole chapter:

- **The models plan; the engines and the compiler write the notes; the tools measure.** A model writes the plan in
  MGL (form, harmony, registers, hook, engine choices). The compiler and the engines turn it into notes. Every
  critique quotes tool output.
- **Metrics are guards, not goals.** The gate, the lint and the metric bands catch mistakes that can be measured. They
  are descriptors and alarms, not quality scores, and the chapter never says that passing them makes music good. In
  the research lead's first listening set the metrics agreed with the owner in only 1 of 3 clear-cut pairs.
- **Only your own blind listening judges the music.** A model judge only narrows the choice, and it is asked in both
  orders.

## Before you start

- **Offline by default.** Nothing connects to any provider until you choose AI and accept. The studio starts with
  the offer to compose with AI, and composing offline is always one choice away; the
  [quickstart](../../../guides/quickstart.md) shows the start screen, the connection dialog and every menu key.
- **Consent first.** Before the first request to Claude (or any server on another computer) the studio says what will
  be sent, to whom and why, and records your answer. A local LM Studio model is found on the loopback address only.
- **Budget.** Every request first reserves its worst-case cost in the song workspace, in one save, before anything is
  sent. If a limit could be crossed, or the reservation cannot be saved, nothing is sent. Use is billed to your own
  key; enter your own prices (MidiGenesis ships none). Paid runs for this project also need the owner's spend cap.
- **No silent fallback.** When AI work fails (no key, rate limit, no local model, consent declined, budget used up),
  the studio names the cause and offers **Continue offline**; the offline fallback is announced, never silent. The
  studio never switches from one remote provider to another on its own.
- **Uncertain requests.** A request whose answer was never saved (for example after a crash) is shown as uncertain.
  It is never resent automatically: you retry it after confirming the possible duplicate charge, or abandon it.
  Reopening a workspace never contacts a provider.
- **You stay in control.** Every AI or MCP change arrives as a candidate or proposal that you approve; locked tracks,
  chords and notes are never changed; a change prepared against an older version is refused as stale.

## Who does what

| Work | Claude | Qwen (local) | Offline | You |
|---|---|---|---|---|
| Song spec and plan with hook | writes it | drafts variants | validates, lints | approve the plan |
| Accompaniment | | picks engines | engines write notes | |
| Compile and measure | | | compiler, metrics, gate | |
| Critique and revision | final pass | first pass | applies candidates, gate | approve or reject |
| Select | tie-break only | judge in both orders | | blind listening |
| Album bible and order | drafts | second opinion | sequencing, arc check | approve every change |

This is the research strategy's split. Qwen is free and local, so it gets the volume; Claude gets the few
high-leverage calls.

## One song

### S0 Brief and song spec

Describe the song: genre, mood, tempo band, key, form, length and the hook idea in words. In the studio, write it in
the Brief tab of the AI composer (**File > Compose with AI**) and choose **Ask AI for a plan**; the brief is saved
before anything is asked. To see which preset a genre word selects, run
`midigenesis aliases --resolve "lo-fi hip hop"`; an explicit preset (`midigenesis generate --preset pop --out song.mid`) always wins over a prompt.

### S1 Plan with hook

The model answers with a full plan in MGL: KEY, TEMPO, sections (8 bars or more except intro and outro), 4-bar
harmony loops, a register for every track, engines and the hook as a THEME as long as its harmony loop. Harmony and
hook are written together. The planner's prompt carries the songwriter guide and the engine avoid list. The studio
checks the plan, stores it and only then shows it in the Plan card. A TEMPO or METER that differs from your brief
does not replace it: the status names both values (stored with the proposal) and the brief's value stays unless you set
the plan's value in the Plan editor before approving; the approval record says which you chose. An invalid plan is sent back once with the
reasons; a plan that is still invalid is refused, and its text is kept as a local draft next to every reason, so you
can open it with **Show refused plan**, repair it and choose **Check again**. Nothing is resent automatically.

Without the studio, write or paste the plan into a `.mgl` file and validate it. The examples use the sample plans of
`docs/samples/` in the source tree, copied to a folder `samples/` next to where you run the commands:

```console mg-verify
$ midigenesis mgl validate samples/morning_canon.mgl
ok samples/morning_canon.mgl warnings=0 notes=0
```

Over MCP, `mgl.validate` does the same on MGL text.

### S1.5 Lint before compiling

The lint catches the deterministic mistakes before any compile and before any model is asked again: role gate ranges
and engine register minimums against the REGISTERs, one sustained harmony part per register band per section, theme
length against the loop and the section, bar sums and bar-line crossings, theme strong beats against the plan's
chords, duplicate names and the MIDI channel budget. Each finding has a fix hint. Lint errors exit 5; warnings alone
exit 0; the lint never changes the plan. The lint line comes first, followed by the `ok` line of the plain validation,
whose `warnings=` count does not include the lint warnings. A directive that cannot change the notes (for example
`ENERGY a TO a`) is reported as `lint.directive.no_effect`.

```console mg-verify
$ midigenesis mgl validate samples/morning_canon.mgl --lint
...
lint samples/morning_canon.mgl errors=... warnings=...
ok samples/morning_canon.mgl warnings=0 notes=0
```

Over MCP the same lint is `mgl.lint`.

### S3 Compile

Compile the plan with a seed. The research found that once the hook is written, the guards give the same values on
every seed, so spend variants on hook and engine options rather than seeds. When an engine cannot write a section
(for example a 2-bar intro below its minimum length), the compile uses a fallback and prints a
`warning mgl.compile.engine_fallback` line naming the section, track, engine and reason;
`midigenesis catalog ID` lists each engine's `min_section_bars=` and `min_register_span=`. Motif and phrase engines accept
`PARAM chord_snap = 1` to move off-chord strong-beat notes to chord tones (see the [MGL guide](../../../mgl/README.md)).

```console mg-verify
$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out song.mid --project song.mgproj
wrote song.mid ...
```

In the studio, **Approve plan and generate** compiles the approved plan, and the specialist roles (melody, bass,
rhythm, orchestrator, form) write their tracks as proposals. Over MCP, `mgl.compile_candidate` compiles MGL text into
a candidate (it needs the candidate-write grant), and `evaluate.gate` runs the hard gate; a failed gate lists every
reason, including every range error.

### S4 Measure

Measure the compiled song and read the numbers as alarms:

- `midigenesis analyze song.mid` prints the metrics; melody metrics read every Lead-role track merged and say which
  tracks they used.
- Melody bands from the research: `melody.stepwise_ratio` about 0.6 to 0.75 (the ceiling is a soft alarm) and
  `melody.interval_entropy` at least 0.5; `arrangement.register_collisions` low.
- Song-level guards and descriptors: `song.hook_recurrence`, `song.hook_distinctiveness`,
  `song.melody_strong_beat_chord_tones`, `song.melody_fit_section_min` (names the weakest section),
  `song.section_contrast`, `song.energy_curve_fit` and `longform.theme_recurrence` (unknown, not 0, when no theme
  notes are tagged).
- How each pitched part is played: `midigenesis analyze` and `evaluate.metrics` give `playing`, the shares of the time that a
  part sounds, rests or only plays shortened notes, then pedal presses, gate and overlaps. The border between the two kinds of silence is a convention.
- Over MCP: `evaluate.metrics` (with a track or section scope), `evaluate.diagnose` (bar and track slices),
  `score.summary` (which track plays in which section) and `metrics.styles` (the styles and their bands).
- Register collisions between tracks: `midigenesis mgl registers PLAN.mgl` suggests a register per track and prints
  the collisions before and after; in the studio **Tools > Register planner...** applies the suggestion as one undo
  step and leaves locked tracks alone; over MCP `mgl.registers`.
- Against the brief: `midigenesis adherence song.mid --brief brief.json` (or the plan `.mgl`) lists every tempo, key,
  meter, section, role and pitch-class item as met or not, with its region ([tutorial](tutorial.md)); over MCP
  `evaluate.adherence`.

### S5 Critique

A critique must quote the tool facts of S4 and come back as MGL changes, not prose. In the studio, the Review page
(**View > Workspaces > Review**) gathers the AI findings, alternatives and compare. Over MCP, an agent reads
`evaluate.diagnose` and `score.notes`, writes the changed plan and compiles it with `mgl.compile_candidate`. The
change is a candidate: it waits for your approval and never touches locked material.

### S6 Revise

Repeat S3 to S5 at most 3 times, keep the best version and stop when no check improves. Offline, without a model,
`midigenesis_ws compose DIR --rounds 3` composes a song in a workspace and runs up to 3 critique/revision rounds itself,
each kept round a draft candidate (over MCP `song.compose_draft`); see the
[workspace command line](workspace-cli.md#composing-a-song-with-revision-rounds). `evolve.refine` previews a
bounded refinement and `evolve.refine_keep` keeps its best state as a candidate; `evolve.search` and `evolve.rank`
use the melody guard bands by default and can require that the gate passes. Every revision is a candidate you
approve or reject in the Approvals tab.

### S7 Select

Narrow the choice to two versions, then listen blind:

1. Optionally let a judge compare the top versions. `midigenesis judge flip --set SET.json --mock all --text`
   shows how the two-order judge works with test judges; a real judge asks every pair in both orders and a
   disagreement becomes a tie ([pairwise judge](../metrics/README.md#two-order-pairwise-judge-mg-631)).
2. Render the candidates with `midigenesis render song.mid --out song.wav`, build a blind package with
   `midigenesis listen package --variants VARIANTS.json --out out/listen/song1 --key out/listen-keys/song1.json`
   and keep the key away from the listening folder.
3. Fill the sheet and rank with `midigenesis listen rank --key out/listen-keys/song1.json --sheet out/listen/song1/sheet.csv --text`
   ([listening loop](../../owner/listening-loop.md)). This is the only quality judgement in the chapter.

### S8 Export

Save and export. `midigenesis mgl compile` already wrote the `.mid` and the `.mgproj`; `midigenesis render` writes a
WAV preview; `midigenesis midi-export song.mid --dir out/song1` writes one file per track into `out/song1` and makes
that folder if it is missing. In the studio use
**File > Guided export...**. Over MCP, `song.export` returns an approved candidate as MGL text and MIDI (base64)
only after you approved it in the studio; no MCP tool writes a file.

## An album

An album lives in one song workspace: a bible (album motifs as MGL THEME bodies, a harmonic signature, an instrument
palette, a tempo band and a key set) and an ordered track list. Each track is a branch `album-<id>`. The format and
every command are in the [workspace command line guide](workspace-cli.md#albums-mg-629); a 4-track example is
`tests/fixtures/album/album.json`.

### Create the workspace and the bible

Create the workspace with `midigenesis_ws create out/album --title "Lantern Hours"`. Write the bible as an
`mg.album/1` file (with 2 or 3 album motifs, each with its harmonic context, a tempo band, 3 to 5 related keys and
one metre) and save it with `midigenesis_ws album set out/album --file album.json`. Each later change names the
album revision it was prepared against (`--base TOKEN` from `midigenesis_ws album show out/album`) and is refused as
stale when the album changed in between. Album changes are yours: assistants can read the album but cannot change it.

### Produce each track

Make every track with the song stages above, using the bible: reuse at least one album motif in each track,
transformed (transposed, inverted or augmented), and let the opener state the motifs untransformed. Add the finished
plan with `midigenesis_ws album add-track out/album --mgl first-light.mgl --id first-light --base TOKEN`; key, tempo
and energy come from the plan.

### Sequence by the arc

`midigenesis_ws album sequence out/album` previews the order by the arc template `classic-v1` (the opener has the most
energy, energy alternates between neighbours, the tempo peaks inside the album, the closer is calmer); add
`--apply --base TOKEN` to save it. Key flow only breaks ties.

### Check the album

`midigenesis_ws album check out/album` prints the arc report with every rule and the numbers that decided it.
`midigenesis_ws album metrics out/album` measures album motif recurrence across tracks (transposed or inverted) and
the energy, tempo and density curves. Both are guards and descriptors, not judgements of the album.

### Listen to the album

The owner judges the album blind: the ordered sequence against a shuffled one, and "same album or not" on pairs of
tracks, with the listening loop of S7 (`midigenesis listen package` and `midigenesis listen rank`).

### Export the album

`midigenesis_ws album export out/album --out out/lantern-hours` writes `NN-title.mid` and `NN-title.mgl` per track and
`manifest.json`, through a temporary folder, never over an existing folder without `--overwrite`.

## Claude Code over MCP

Claude Code (or another MCP host) can run the offline parts of the stages itself, acting as the planner and critic.
Register `midigenesis_mcp` as shown in [registering the server](../mcp/host-configuration.md); for a song workspace use
`midigenesis_ws_mcp --workspace out/song1 --grant-propose`. The servers have no shell, file or network tools.

- Read: `workspace.open_session`, `workspace.open_project`, `score.summary`, `score.sections`, `song.read`.
- Plan and check: `mgl.validate`, `mgl.lint`, `mgl.format`, `engines.search`.
- Compile and measure: `mgl.compile_candidate`, `evaluate.gate`, `evaluate.metrics`, `evaluate.diagnose`.
- Improve: `evolve.search`, `evolve.refine_keep`.
- Keep the result: `song.export` after you approved the candidate in the studio.

Without `--grant-propose` the workspace server is read-only. Compiling a candidate on the session server needs
`midigenesis_mcp --grant candidate.write`; there is no tool that approves, merges, changes locks or writes the main
branch.

## Budget

One full song has been made with real providers (the real song production check, run on 2026-12-03 with
`claude-opus-5-5` and `qwen/qwen3.8-27b` in LM Studio; record `.autonomy/evidence/MG-642/real-song/summary.json`,
`campaign_totals`):

- one song (measured): 6 Claude requests, 21,690 input and 42,276 output tokens, 0.93228 USD (about 0.93 USD) at the
  prices entered for that run; 4 local Qwen requests (4,492 input and 14,089 output tokens, no charge); one run,
  so treat it as one data point, not a range;
- a 4-track EP: about 3.7 USD of Claude use if each song costs what the measured song did (scaled, not measured);
- a 10-track album: about 9.3 USD on the same scaling (not measured).

Your cost depends on your prices, the model, how many revision rounds you run and how long the plans are. The
research lead's earlier estimates (0.10 to 0.25 USD per song, 0.5 to 1.0 USD per EP, about 3 USD per album) were made
before this run and are about 4 to 9 times lower than the measured song; do not plan with them. Run a 4-track EP
before an album. Every request reserves its budget first, and the cost view lists every attempt with where its
numbers come from.

## Not yet available

Provider batch campaigns (S3 variants for several briefs with a provider in one budgeted, resumable run) are in the
core and tested with test providers only; no command or studio action runs them yet.

Two prompt-kit requests exist in the core but no command runs them yet: the album bible and track list requests
(write the bible yourself, or with Claude Code, and save it with `midigenesis_ws album set`), and the critic's MGL
diff request.

## Reference (generated)

Every MCP tool, metric and preset this chapter names, with its entry in the live catalogues. Regenerate with
the driver `tests/repo_check/r6-273/song_album_driver.cmake`
(`cmake -P` with `-DWRITE=ON`).

<!-- mg640:generated:start -->
| Kind | Name | Live catalogue entry |
|---|---|---|
| MCP tool (midigenesis_mcp) | `engines.search` | Searches the registered generator strategies (engines) by case-insensitive text over id, name, category and description, by category and by track role, in re... |
| MCP tool (midigenesis_mcp) | `evaluate.adherence` | Compares an opened project or candidate with a brief, item by item: the MG-084 prompt items (tempo, key against the declared key with the notes-only estimate... |
| MCP tool (midigenesis_mcp) | `evaluate.diagnose` | Recomputes one symbolic metric on bar, part and phrase slices and returns the slices that deviate from the typical value of their kind, ranked, with note ids... |
| MCP tool (midigenesis_mcp) | `evaluate.gate` | Runs the hard validation gate on an opened project or candidate: structural validity, optional required roles and exact length, playable ranges (optional), a... |
| MCP tool (midigenesis_mcp) | `evaluate.metrics` | Returns the symbolic registered metrics of an opened project or candidate in registry order (paged; filter by family or ids): value (omitted when unknown, ne... |
| MCP tool (midigenesis_mcp) | `evolve.rank` | Ranks the opened project and up to 16 of its candidates on stated objectives (more, less or a target band of symbolic metrics) by Pareto fronts, crowding dis... |
| MCP tool (midigenesis_mcp) | `evolve.refine` | Refines a region of a copy of an opened project or candidate with mutation catalog proposals (hill climbing, beam, simulated annealing or Pareto acceptance)... |
| MCP tool (midigenesis_mcp) | `evolve.refine_keep` | Runs exactly the refinement of evolve.refine (same input, same deterministic result) and keeps its best state as a temporary session candidate, so it can be... |
| MCP tool (midigenesis_mcp) | `evolve.search` | Searches region regenerations of an opened project (or candidate): each gene names a part, a section or bar range and 1..8 strategies; a genome picks a strat... |
| MCP tool (midigenesis_mcp) | `metrics.styles` | Lists every style evaluate.metrics accepts, sorted: whether it has calibrated bands, how many, how many are degenerate (no spread in the calibration values;... |
| MCP tool (midigenesis_mcp) | `mgl.compile_candidate` | Compiles MGL text with the existing compiler into a candidate. Session target (session_id, optional project_id): a temporary session candidate; an opened pro... |
| MCP tool (midigenesis_mcp) | `mgl.format` | Prints an MGL plan (text or JSON) in its canonical text or canonical JSON form. Comments are dropped and reported; reads no files and changes nothing. |
| MCP tool (midigenesis_mcp) | `mgl.lint` | Checks an MGL plan (text or JSON) before compiling: role gate ranges and engine register minimums against REGISTERs, one sustained harmony part per band per... |
| MCP tool (midigenesis_mcp) | `mgl.registers` | Suggests a REGISTER band per pitched engine track from a whole-mix layout (bass low, harmony in the middle, melody above, a high layer above the melody; one... |
| MCP tool (midigenesis_mcp) | `mgl.validate` | Loads MGL text or canonical JSON and runs the same checks as `midigenesis mgl validate`: semantic validation (names, references, engines, keys, chords, range... |
| MCP tool (midigenesis_mcp) | `score.notes` | Lists the notes of one track that start inside an optional 1-based inclusive bar range, ordered by start then pitch, with id, ticks, 1-based bar, tick in bar... |
| MCP tool (midigenesis_mcp) | `score.sections` | Lists the sections of an opened project or candidate in score order (label, type, 1-based start bar, bars, energy, tension, lock flag, active_tracks: tracks... |
| MCP tool (midigenesis_mcp) | `score.summary` | Summarizes an opened project (or one of its candidates): revision, title, key, tempo, meter, PPQ, bars, counts and per track name, role, channel, program, en... |
| MCP tool (midigenesis_ws_mcp) | `song.compose_draft` | Composes a full song offline with the built-in engines in durable stages (plan, foundation, rhythm, orchestration) and runs the critique/revision rounds (0..... |
| MCP tool (midigenesis_ws_mcp) | `song.export` | Returns a candidate the person approved in the studio as canonical MGL text (when its plan is attached) and a Standard MIDI File (base64, at most 180000 byte... |
| MCP tool (midigenesis_ws_mcp) | `song.read` | The head version of a branch: revision id, the revision token a change must be prepared against, plan state, a track summary and optionally the full canonica... |
| MCP tool (midigenesis_mcp) | `workspace.open_project` | Loads a listed project into session memory (parse + compile) and returns its revision and a short summary. The project file is read, never written. |
| MCP tool (midigenesis_mcp) | `workspace.open_session` | Opens an isolated session over the workspace roots the user configured when starting the server. Returns an opaque session id; projects, candidates and ids a... |
| metric | `arrangement.register_collisions` | descriptor, arrangement, scope song (pitched track pairs) |
| metric | `longform.theme_recurrence` | conformance, longform, scope section |
| metric | `melody.interval_entropy` | descriptor, melody, scope melody line |
| metric | `melody.stepwise_ratio` | descriptor, melody, scope melody line |
| metric | `song.energy_curve_fit` | guard, longform, scope section |
| metric | `song.hook_distinctiveness` | descriptor, longform, scope chorus vs non-chorus sections |
| metric | `song.hook_recurrence` | descriptor, longform, scope chorus sections |
| metric | `song.melody_fit_section_min` | guard, harmony, scope section |
| metric | `song.melody_strong_beat_chord_tones` | guard, harmony, scope melody tracks |
| metric | `song.section_contrast` | descriptor, arrangement, scope section or 8-bar block |
| preset | `pop` | Pop (popular, 4/4, 112 BPM) |
<!-- mg640:generated:end -->

## Related

- [Quickstart](../../../guides/quickstart.md), [AI composer guide](../../../guides/ai-composer.md), [MGL guide](../../../mgl/README.md),
  [MCP protocol](../mcp/protocol.md), [workspace command line](workspace-cli.md),
  [pairwise judge](../metrics/README.md#two-order-pairwise-judge-mg-631), [listening loop](../../owner/listening-loop.md), [prompt aliases](prompt-aliases.md),
  [genre profiles](engines.md#genre-profiles-mg-250).
- Research: `docs/lab/production-strategy.md` and `docs/lab/engineering-plan.md`.
- Specification: `specs/640-mg-640-song-and-album-guide/`.
