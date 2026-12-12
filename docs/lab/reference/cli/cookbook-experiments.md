# Studio CLI experiment cookbook

One worked recipe per Round 6 experiment family. Read the [studio guide](../../../cli/README.md#start-here) first; each
command's full contract is in the [command catalog](../../../../tests/resources/generated/reference/cli/command-catalog.md).

How to use a recipe:

- Run the lines in order from an empty work folder. Each line is a plain command; it works the same from the Claude
  desktop app (Code tab) or a terminal.
- Replace `{songs}` with `tests/fixtures/r6/main/songs`, `{mocks}` with `tests/cli/studio/provider/fixtures` (both in
  the repository) and `{work}` with your work folder. Save each file block into the work folder under the name given
  before it.
- The comment `# exit N` says which exit code the line must give. A `path=value` after it names a field of the JSON
  answer and the value it must have.
- Everything here is offline. The only provider is the in-process mock (labelled mock, 0 USD). Metrics in the answers
  are guards and descriptors, not quality judgements.

The test `docs.r6_cli_cookbook_runs` runs every recipe exactly as written, with the Release `midigenesis_ws`, and
writes `r6_cli_cookbook_transcript.txt` (one line per command with its exit code). `governance.r6_cli_docs` checks
that every command named here exists.

## Recipes

### ablation

Purpose: compare experiment arms on the same prompt and seed, and compare guided search with random search.

```sh recipe=ablation
midigenesis_ws studio lab arm --arm A0 --prompt "A calm piano piece in D minor at 80 bpm" --seed 7 --json # exit 0 ok=true
midigenesis_ws studio lab arm --arm A1 --prompt "A calm piano piece in D minor at 80 bpm" --seed 7 --json # exit 0 ok=true
midigenesis_ws studio lab critic-ablation --song {songs}/main-01.mgl --seed 1 --budget 4 --json # exit 0 ok=true
```

What to read: each `lab arm` answer gives the arm's constraint set, the MIDI sha256 and a manifest; the same arm, prompt
and seed always give the same sha256. `lab critic-ablation` reports the guided and the random search side by side.

### calibration

Purpose: plant a known change in a song, check that a detector finds it, and rank a pool of songs.

```sh recipe=calibration
midigenesis_ws studio lab plant --song {songs}/main-01.mgl --transform transpose --level 2 --seed 7 --out {work}/planted.mgproj --labels-out {work}/labels.json --json # exit 0 ok=true
midigenesis_ws studio lab detect --song {work}/planted.mgproj --detector motif --labels {work}/labels.json --json # exit 0 ok=true
midigenesis_ws studio lab rank --pool {songs} --ranker pareto --json # exit 0 ok=true
midigenesis_ws studio lab rank --pool {work} --ranker pareto --json # exit 5 error.code=studio.validation.lab.pool
```

What to read: `labels.json` says where the change was planted; `lab detect` reports its matches against those labels.
`lab rank` orders the `.mgl` songs of a folder; a folder with no `.mgl` songs is refused (exit 5). A pool can also be
one plan realised at several seeds (`--plan FILE --seeds 1..32`, repeated `--compile-seed`, or a `pool.json` with
`plan` and `seeds` in the folder) or listed plans each compiled at its own seed (`pool.json` with `candidates`). A plan
that does not compile is listed under `pool.excluded` and left out; ties go to the lowest seed. `lab rank` reads only
`pool.json` and the plans it names, never an attribute verdict file such as `prompt_attributes.json`.

### persistence

Purpose: show that a scripted run is saved as one version and repeats byte for byte.

File `steps.jsonl`:

```jsonl file=steps.jsonl
{"command":"snapshot"}
{"command":"edit apply","params":{"ops":"bar5-note.json"},"base_revision":{"$ref":"1.revision"}}
```

File `bar5-note.json`:

```json file=bar5-note.json
[{"op": "add", "track": 1, "start": 7680, "duration": 240, "pitch": 38, "velocity": 88}]
```

```sh recipe=persistence
midigenesis_ws import {songs}/main-01.mgl --into {work}/song --json # exit 0
midigenesis_ws studio run --script steps.jsonl --transcript saved.jsonl --atomic --project {work}/song --json # exit 0 result.outcome=committed
midigenesis_ws studio history list --project {work}/song --json # exit 0 ok=true
midigenesis_ws studio run --script steps.jsonl --transcript run.jsonl --atomic --input {songs}/main-01.mgl --seed 1 --clock 2026-01-01T00:00:00Z --json # exit 0 result.outcome=committed
midigenesis_ws studio replay --transcript run.jsonl --input {songs}/main-01.mgl --seed 1 --clock 2026-01-01T00:00:00Z --json # exit 0 result.outcome=identical
```

What to read: the atomic run adds exactly one version to the song folder (see `history list`). `replay` re-runs the
recorded requests with the same seed and clock; `result.outcome` identical and `identity_rate` 1 mean the run repeats.

### edit-contracts

Purpose: show that a lock refuses an edit, that an edit outside the lock is saved, and that a version can be restored.

File `locked.jsonl` (lock bar 1, then try to add a note in bar 1):

```jsonl file=locked.jsonl
{"command":"snapshot"}
{"command":"lock add","params":{"kind":"region","start_bar":"0","end_bar":"1","reason":"approved opening"},"base_revision":{"$ref":"1.revision"}}
{"command":"edit apply","params":{"ops":"bar1-note.json"},"base_revision":{"$ref":"2.revision"}}
```

File `allowed.jsonl` (lock bar 1, add a note in bar 5, then restore the version before the edit):

```jsonl file=allowed.jsonl
{"command":"snapshot"}
{"command":"lock add","params":{"kind":"region","start_bar":"0","end_bar":"1","reason":"approved opening"},"base_revision":{"$ref":"1.revision"}}
{"command":"edit apply","params":{"ops":"bar5-note.json"},"base_revision":{"$ref":"2.revision"}}
{"command":"revision restore","params":{"target":{"$ref":"2.revision"}},"base_revision":{"$ref":"3.revision"}}
```

Files `bar1-note.json` and `bar5-note.json`:

```json file=bar1-note.json
[{"op": "add", "track": 1, "start": 0, "duration": 240, "pitch": 38, "velocity": 88}]
```

```json file=bar5-note.json
[{"op": "add", "track": 1, "start": 7680, "duration": 240, "pitch": 38, "velocity": 88}]
```

```sh recipe=edit-contracts
midigenesis_ws studio run --script locked.jsonl --transcript locked-run.jsonl --input {songs}/main-01.mgl --seed 1 --clock 2026-01-01T00:00:00Z --json # exit 7 error.code=ws.service.locked
midigenesis_ws studio run --script allowed.jsonl --transcript allowed-run.jsonl --input {songs}/main-01.mgl --seed 1 --clock 2026-01-01T00:00:00Z --json # exit 0 result.outcome=completed
midigenesis_ws studio edit apply --ops bar5-note.json --input {songs}/main-01.mgl --dry-run --json # exit 0 dry_run=true
```

What to read: the locked edit stops with `ws.service.locked` and names the lock and its reason; nothing after it runs.
The allowed script saves the lock, the edit and the restore. `--dry-run` shows the change without saving it.

### provider-fault-grid

Purpose: run the retry policy against scripted provider faults, offline, with the mock provider.

```sh recipe=provider-fault-grid
midigenesis_ws studio lab retry --script {mocks}/ok.mock.json --json # exit 0 result.is_mock=true
midigenesis_ws studio lab retry --script {mocks}/ratelimited.mock.json --json # exit 0 result.is_mock=true
midigenesis_ws studio lab retry --script {mocks}/timeout.mock.json --json # exit 0 result.is_mock=true
midigenesis_ws studio lab retry --script {mocks}/uncertain.mock.json --json # exit 0 result.is_mock=true
```

What to read: each `lab retry` answer lists the attempts, the waits and the final outcome for one fault (none, rate
limit, timeout, uncertain delivery), labelled mock with cost 0. An uncertain delivery is never resent by itself.
A local or cloud provider is refused on the command line (`studio.provider.unavailable_in_cli`, exit 7).

Optional extension (not run by the test, out of pass): the same grid against a real provider needs the person's
consent, a budget and the studio; it is never part of an automatic run.

### album

Purpose: build a small album in a song folder and check its order.

```sh recipe=album
midigenesis_ws import {songs}/main-01.mgl --into {work}/song --json # exit 0
midigenesis_ws studio album create --project {work}/song --title Demo --keys C_major --json # exit 0 ok=true
midigenesis_ws studio album add-track --project {work}/song --mgl {songs}/main-02.mgl --id two --slot opener --json # exit 0 ok=true
midigenesis_ws studio album add-track --project {work}/song --mgl {songs}/main-03.mgl --id three --slot closer --json # exit 0 ok=true
midigenesis_ws studio album add-track --project {work}/song --mgl {songs}/main-04.mgl --id four --json # exit 0 ok=true
midigenesis_ws studio album order --project {work}/song --json # exit 0 ok=true
midigenesis_ws studio album check --project {work}/song --json # exit 0 result.album.tracks=3
```

What to read: `album check` reports the tracks, the key flow and the energy order as guards and descriptors, not
quality judgements.
