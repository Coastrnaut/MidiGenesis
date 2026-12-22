# Research items, group K: save path, crash safety, locks, AI marks

Code read: origin/main at f457162322, and the ledger at 4ed0625108. Everything below is by reading; no program, build
or test was run. One line per item is in `rp-loop-k.tsv`.

| Result | Count | Items |
|---|---|---|
| met | 2 | RP-706, RP-741 |
| covered by open MG ids | 6 | RP-398, RP-480, RP-519, RP-612, RP-633, RP-680 |
| duplicate | 2 | RP-585 (of RP-742 and RP-524), RP-625 (of RP-519) |
| needs a run | 1 | RP-545 |
| needs engineering | 3 | RP-524, RP-681, RP-742 |
| owner | 1 | RP-406 |

A covered item closes only when every id named in the table passes. The lock and lost-edit gaps that the lead's audit
found today (MG-3930 to MG-3939) are not repeated here.

## Real gaps

1. **The export can say that no model took part in a song that Claude wrote** (RP-742). `src/workspace/ai_provenance.cpp:24-25`
   looks only at the actor type and a stored provider. It misses Claude's charts, which are saved as the person's
   (`src/gui/ai_verb_panel.cpp:600`, `src/gui/ai_new_song_window.cpp:117-119`), songs compiled from a model's plan (the
   field `planOrigin` is never read) and approved AI candidates (`src/orchestration/candidates/candidate_flow.cpp:415-428`).
   The export then writes `no_model_written_version` (`src/cli/studio/studio_album_export.cpp:478`). The same rule shows
   such notes as the person's in the piano roll (`src/pianoroll/authorship.cpp:196`).
2. **Offline work can be marked as AI** (RP-742). An approved offline proposal stores a provider named "offline"
   (`src/orchestration/coordinator.cpp:343`), and offline automatic runs commit as an agent
   (`src/cli/studio/studio_auto.cpp:784`). Both get the mark. The owner's rule (PG-01, in MG-1225) says that a song with
   no model-written part is never marked.
3. **The AI settings page says less than what is sent** (RP-681). `src/ai/consent/privacy_summary.cpp:44-47` names only
   role, note count and pitch range per track. The role tools offer `song.notes`
   (`src/orchestration/roles/role_tools.cpp:51-99`), and `docs/guides/privacy-security.md` says that notes are sent. The
   consent text of a single role does mention tool results (`src/orchestration/roles/role_configuration.cpp:147-150`).
4. **An imported mark is lost on the next export, and the studio window cannot write one** (RP-524). The mark is read at
   `src/midi/smf.cpp:887` and `src/export/musicxml_import.cpp:321`; no code in `src/` reads it again.
5. **A rebuild cannot name a changed metric** (RP-680). No source file in `tools/evidence` mentions a
   metric version. MG-3296 AC-2 (pending) asks for "changed versions" in general; see E4.

## Engineering tasks

- **E1, the mark follows who wrote the notes.** Change `aiProvenanceMark` and the authorship rule in the piano roll to use
  one shared rule. Model-written: a real provider, a `planOrigin` from a model, or a chart writer label of a model. Not
  model-written: the offline profile and offline agents. Store the provider on the approval of a candidate. Test: five
  songs (Claude chart, model plan, approved AI candidate, approved offline proposal, person only); the first three are
  marked, the last two are not. Planted failure: put today's rule back; four of the five go wrong. Place it with MG-2187
  AC-3 and MG-2525 AC-3, which ask for the label but not for the export mark or the offline case.
- **E2, the mark stays with the file.** On export, an imported mark is written again beside a new one, never dropped or
  merged. Add the same opt-in setting to the studio window, MCP, `midigenesis_ws export` and the album export; the default
  stays off and the default bytes stay the same. Test: export with the mark, import, export again, and read the mark in
  both formats. Planted failure: drop the imported key. No open id found.
- **E3, the settings page names the notes.** The sentence says that notes of the bars in question can be sent, by the
  request or by a role's tools, and it names track names when they are shared. Test: a fake provider records one call with
  a `song.notes` result; every kind of content in it must have a line on the page. Planted failure: today's text. Place it
  with MG-1364 or MG-2356 (both pending); neither asks for it.
- **E4, a note for MG-3296 AC-2, not a new task: include metric versions.** Store the id and version of every metric used, and let the
  comparison say "metric X changed from version 1 to 2". Test: a planted version change is named. This helps a reader who
  repeats the paper's numbers.

## Run protocol P1 (RP-545): every stored version of real songs decodes

- Input: at least 10 song folders that the Music session names, copied to a scratch folder first; never a sealed folder.
- Commands, with one frozen `midigenesis_ws` binary: `health COPY --json`; `backup COPY --into B`; `restore B/... --into R`
  (a restore decodes every version). Then, for each branch, `history COPY --branch NAME --limit N --json` with N above the
  number of versions, and for each version `export COPY --revision ID --format json --out F` and the same from R.
- Count: every version of every song. No random seed is used.
- Pass: no health problem; every version exports; its bytes are equal in COPY and R; a short script that hashes those
  bytes by the rule in `src/workspace/content_hash.cpp:22` gets the `scoreHash` that the export reports. Report the
  versions checked per song and any failure by its id.
- Planted failure: in one extra copy, change one byte inside a stored score. The backup must refuse and name the problem.

## Sentences in the papers

- `docs/lab/paper/assertionoutline.md:357` says that no paper experiment has crash-tested the save path. E08 killed a
  process in 595 of 1,000 histories and lost no accepted version (`docs/lab/paper/manuscript.md:1134`). The sentence is out
  of date. The limit that remains is a power cut and a failed flush.
- `docs/lab/paper/manuscript.md:412` and `:2310` say that exports carry no AI mark, and `:1755` says that any command-line
  call can clear a lock. I take these as true for the frozen build, but not for main: MG-1225 added the opt-in mark,
  and MG-1226 made a non-interactive caller give an override. The sentences should name the build.

## What I did not check

- I did not confirm that partial work at a spending or token cap is kept and labelled in every path (RP-681).
- I found no test that interrupts a candidate search and reopens it with its loss list (RP-398), but I did not search far.
- I did not test whether marks survive in a music program. MG-1091 is about such programs.
- I did not look for an id for a dated note on an accepted edit beyond "passage cue", "rationale note", "edit rationale".
- Words searched before "no open id found" for E2: "ai provenance", "provenance mark", "AI mark", "AI involvement",
  "mark … import", "export assistant", "guided export". For a worker's licence: "hello message", "worker … licence",
  "worker … manifest"; only MG-068 (pass) matched.
