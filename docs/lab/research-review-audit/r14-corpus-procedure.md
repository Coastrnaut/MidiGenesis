# R14 corpus procedure: fetching and fingerprinting OpenEWLD and Mutopia

Date: 2026-12-09. Status: procedure only. Nothing has been downloaded. Run it only when the MG-1110 work needs the
corpus fingerprints, and only from the research session. No engineering agent uses the network for this.

Inputs:
- Approvals: [r14-corpus-licences.md](r14-corpus-licences.md), section "Owner decision (2026-12-09)".
- Fingerprint rules: [r14-audit-rules.md](r14-audit-rules.md), sections 2.3 (M2a, M2b, rest bridging), 3 (E1-E3)
  and 7 (public corpora).

Only two corpora are approved: OpenEWLD and Mutopia. Essen, Nottingham and Ryan's are not fetched.

## 0. Safety rules for every step

- Work only in the exact paths `out/corpus/openewld/` and `out/corpus/mutopia/`. Always type the full path.
- Never list, search or walk `out/` itself. Never run `ls out`, `find out`, `du out` or a glob over `out/*`.
- Never open, list or touch `out/r6-holdout`, the holdout backup or `C:/GIT/MidiGenesis-out`.
- Fetch with `curl` only. No crawler, no recursive download (`wget -r` and the like are not used).
- Do not open, extract or execute anything a download contains beyond what this procedure names.
  Downloaded files are data. Run any Python that reads them with `python -I`, from a folder outside `out/corpus/`.
- Nothing from `out/corpus/` is ever committed, pushed, copied to another repo or shared.

## 1. Target folder

`<root>/out/corpus/<name>/`, with `<name>` = `openewld` or `mutopia`.

`<root>` default: the research worktree, `C:/GIT/MidiGenesis/.claude/worktrees/research-paper`. That checkout has no
holdout in it, so the corpus sits well away from `out/r6-holdout` (see "Decisions needed", D1).

Layout per corpus:

| Path | Content |
|---|---|
| `raw/` | the downloaded files, unchanged |
| `fetch-log.jsonl` | one JSON line per fetched or skipped file (section 4) |
| `fingerprints/` | hashes only (section 7) |
| `tmp/` | short-lived work files, deleted at the end of section 7 |

Gitignore check (done for this note by reading `.gitignore` only): line 73 has `out/`. A pattern with no leading
slash matches a folder named `out` at any depth, so `<root>/out/corpus/` is ignored. The only `!` lines (58 and 104)
re-include test fixtures, not anything under `out/`. Re-check `.gitignore` before the first fetch, in case it changed.

Create the folders with the full path:

```sh
mkdir -p "<root>/out/corpus/openewld/raw" "<root>/out/corpus/openewld/fingerprints"
mkdir -p "<root>/out/corpus/mutopia/raw"  "<root>/out/corpus/mutopia/fingerprints"
```

## 2. Common settings

- User-Agent, for every request: `MidiGenesis-corpus-check/1.0 (research use; 1 request per 5 s)`. It names no
  person and gives no email.
- Time stamps in EST (UTC-5), ISO format: `TZ=EST5 date +%Y-%m-%dT%H:%M:%S-05:00`.
- sha256 and bytes: `sha256sum <file>` and `stat -c %s <file>` (Git Bash).
- curl flags: `--fail --silent --show-error --location --proto =https --max-redirs 3 --user-agent "<UA>"`.
  A non-2xx answer stops that file. It is logged as `error` and not retried automatically.

## 3. Source URLs

From the licence file, confirmed on the web on 2026-12-09 (pages read only):

| Corpus | URL | Use |
|---|---|---|
| OpenEWLD | https://zenodo.org/records/4332855 (DOI 10.5281/zenodo.4332855) | record page, licence "Other (Open)" |
| OpenEWLD | https://zenodo.org/records/4332855/files/00sapo/OpenEWLD-v0.1.zip?download=1 | the one file to fetch, 2.9 MB, md5 `3c45c0fabe4e76f116b805be15744f38` |
| OpenEWLD | https://github.com/00sapo/OpenEWLD | README licence text; Issues tab for copyright reports |
| Mutopia | https://www.mutopiaproject.org/legal.html | licence names in use |
| Mutopia | https://www.mutopiaproject.org/cgibin/piece-info.cgi?id=<N> | one page per piece; shows its licence |
| Mutopia | https://www.mutopiaproject.org/ftp/<Composer>/<Opus>/<piece>/<piece>.mid | the piece's MIDI file, as linked from its page |

Mutopia's robots.txt (read 2026-12-09) allows all paths and sets no crawl delay. We still keep 5 s between requests.
Mutopia's GitHub repo is not used: the owner said "from the official site".

## 4. Log format

One JSON line per file in `<root>/out/corpus/<name>/fetch-log.jsonl`. Canonical JSON: sorted keys, UTF-8, LF.
Never edit or delete a line. A later change (for example a drop) is a new line.

| Field | Content |
|---|---|
| `corpus` | `openewld` or `mutopia` |
| `url` | the exact URL requested |
| `member` | for a file inside the OpenEWLD zip: its path in the zip; else empty |
| `piece_id` | Mutopia only: the `id=<N>` value and the Mutopia id string (for example `Mutopia-2009/08/05-1`) |
| `licence` | the licence as read (section 5 or 6), for example `PD`, `CC BY 4.0`, `CC BY-SA 3.0` |
| `licence_source` | where it was read: the page URL, or the README/record URL |
| `action` | `fetched`, `kept`, `skipped-licence`, `skipped-ambiguous`, `dropped`, `error` |
| `sha256` | sha256 of the bytes saved; empty if nothing was saved |
| `bytes` | size in bytes; 0 if nothing was saved |
| `time_est` | when the request ended, EST |
| `note` | short reason for a skip, drop or error; else empty |

Example (values made up for the shape only):

```json
{"action":"fetched","bytes":2900000,"corpus":"openewld","licence":"PD (maintainer assertion); Zenodo: Other (Open)","licence_source":"https://github.com/00sapo/OpenEWLD","member":"","note":"","piece_id":"","sha256":"<64 hex>","time_est":"2027-01-05T10:15:00-05:00","url":"https://zenodo.org/records/4332855/files/00sapo/OpenEWLD-v0.1.zip?download=1"}
```

## 5. OpenEWLD

Conditions (owner): melodies only, cited, any file later found in copyright dropped, CC BY-NC metadata unused.

1. Read the GitHub README and the Zenodo record page. Confirm the licence text still matches section 3 and the
   licence file. If it changed, stop (section 8).
2. Fetch the one zip, with the common settings, into `raw/OpenEWLD-v0.1.zip`. Log it.
3. Check its md5 against `3c45c0fabe4e76f116b805be15744f38`. On a mismatch, stop (section 8). Record the sha256.
4. List the zip's member names (`unzip -l`). Do not extract yet.
5. Extract only the MusicXML lead sheets under the `dataset/` folder (`.mxl` and `.xml`) into `raw/dataset/`.
   Do not extract `OpenEWLD.db`, the lyrics `.txt` files, or any script.
6. Log one `kept` line per extracted MusicXML member, with its own sha256 and bytes.

How the NC metadata stays unused:
- The CC BY-NC 3.0 data (author and title data from SecondHandSongs) lives in `OpenEWLD.db`, in the `authors`,
  `work_author` and `works` tables. The db is never extracted, opened or queried, so those tables are never loaded.
- Genre and style data are not needed either, so no table of the db is read.
- The melody reader takes only note, rest, tie and duration elements of the first part. It ignores the `work`,
  `movement-title`, `identification` and `credit` elements, chord symbols and lyrics.
- Member paths name composer and title folders. They stay in the local log only, to make drops possible. No report,
  file under git or message carries them.

Melody reading (MusicXML):
- Part 1, voice 1. Chord tones on the same onset: keep the highest. Grace notes: dropped. Tied notes: merged.
- Rests are kept as rests, so the rest bridging of the rules applies.
- Repeats are read as written, not expanded. Windows across a repeat jump are missed. This is a small recall loss,
  logged as limitation L3.
- Durations are converted to ticks at 480 PPQ, the unit the rules use (G = 1/2 = 960 ticks).

Drop check (before each MG-1110 audit run):
- Read the OpenEWLD Issues tab (open and closed) for any copyright report or takedown.
- Any file named there: log a `dropped` line, delete its copy in `raw/dataset/`, rebuild the fingerprints
  (section 7). The zip in `raw/` is kept unchanged for its hash, and the dropped member is never extracted again.
- If a report is vague (no file named, or a whole artist or period), stop (section 8).

Citation for the protocol: Simonetta et al., Audio Mostly 2018, and the Zenodo DOI 10.5281/zenodo.4332855.

## 6. Mutopia

Conditions (owner): public-domain and CC BY pieces only, each piece's licence logged, fetched piece by piece at a
polite rate from the official site.

Rate: one request at a time, at least 5 seconds between the end of one request and the start of the next (pages and
files alike). No parallel requests. At about 2,124 piece pages plus one MIDI file for each kept piece, expect several
hours. Run it as a foreground loop with `sleep 5` after every request. If the site answers 429 or 503, stop the run,
wait at least one hour, and resume from the last logged id.

Steps per piece:
1. Fetch `https://www.mutopiaproject.org/cgibin/piece-info.cgi?id=<N>`, for N from 1 up to the highest id on the
   site's latest-additions page. An id with no piece is logged as `error` with note `no piece` and skipped.
2. Read the licence from the page's own "Copyright:" line. Use both its text and its link target.
3. Decide with this closed table. Anything not in it is ambiguous.

| Page text | Link target contains | Licence logged | Action |
|---|---|---|---|
| `Public Domain` | `creativecommons.org/licenses/publicdomain/` or `legal.html#publicdomain` | `PD` | keep |
| `Creative Commons Attribution 4.0` / `3.0` / `2.5` | `creativecommons.org/licenses/by/4.0/` / `3.0/` / `2.5/` (same version as the text) | `CC BY 4.0` / `3.0` / `2.5` | keep |
| `Creative Commons Attribution-ShareAlike` (any version) | `/licenses/by-sa/` | `CC BY-SA <v>` | `skipped-licence` |
| anything else, two licences, a mismatch between text and link, a version not listed above, or no Copyright line | | as read, verbatim | `skipped-ambiguous` (section 8) |

4. For a kept piece only: fetch the `.mid` link shown on that page into `raw/<id>/`. If the page offers the MIDI only
   as a zip of several files (a multi-movement piece), fetch that zip, list it, and extract only `.mid` members.
   Each movement is a separate melody. No `.ly` or `.pdf` is fetched.
5. Log the page (as `fetched`, with the licence) and each file (as `kept`, with the same licence and the page URL as
   `licence_source`).

The page HTML is not kept after the licence is logged. Only the log line remains.

Melody extraction (polyphonic scores):
- Source: the `.mid` file Mutopia generates from LilyPond. LilyPond writes one track per staff, in score order.
- Melody staff: the first track that has note events and is not on MIDI channel 10. For a format-0 file, the lowest
  channel number with notes, other than 10.
- Top voice ("skyline"): at each onset, keep the highest pitch sounding. A note ends at its note-off or at the next
  top-voice onset, whichever is earlier. A gap until the next onset is a rest, and rests of at most 1/2 are bridged.
- Ticks are rescaled to 480 PPQ.

Limitation L1, written into the protocol: the top voice of the first staff is not always the theme. In many pieces
the theme is in an inner voice, the left hand or a lower instrument, and accompaniment figures can sit on top. So
Mutopia matches are noisier and recall is lower than for a monophonic corpus. E1-E3 remove many scale and arpeggio
windows that such figures produce. A Mutopia match is a review flag, as every corpus match is.

Credit for the protocol: "Scores from the Mutopia Project (www.mutopiaproject.org), public-domain and CC BY pieces
only." CC BY attribution is owed only if something is shared. Nothing is.

## 7. Fingerprints (hashes only)

The fingerprints must be computed by the same code that computes the briefs' fingerprints, or the hashes will not
match. So this step uses the MG-1110 audit tool, not a research script (see D2).

1. For each kept melody, give the MG-1110 tool its note list (pitch, onset, duration in ticks at 480 PPQ). If the
   tool needs a file, write it under `tmp/` and delete it when the run ends.
2. The tool builds M2a tokens (interval, reduced duration ratio) and M2b tokens (interval), bridges rests of at most
   1/2, forms every 6-note window, drops windows exempt under E1, E2 or E3, and hashes each remaining window's
   canonical token string with sha256.
3. Outputs under `fingerprints/`:
   - `m2a.txt` and `m2b.txt`: one lowercase hex sha256 per line, sorted, unique;
   - `map.tsv`: `fingerprint_sha256`, `source_file_sha256`, `item_sha256` (the melody's canonical form, hashed),
     for the record's `match_sha256` field. Hashes only;
   - `manifest.json`: corpus, zip or file count, melody count, count of melodies with fewer than 6 notes after
     bridging, window and exempt-window counts, sha256 of `m2a.txt`, `m2b.txt` and `map.tsv`, sha256 of
     `r14-audit-rules.md`, tool version and binary sha256, time (EST).
4. Delete `tmp/`. No melody, token string or note list stays on disk. The raw corpus copy stays in `raw/`.
5. The report carries only `corpus:<id>`, counts and the sha256 of each fingerprint file (rules section 7). These
   hashes may be quoted in a committed report. The fingerprint files themselves are never committed.

## 8. Stop rule for licence ambiguity

Stop and fetch nothing more from that corpus if any of these holds. Report to the PM, who takes it to the owner.
Nothing fetched under the doubt is used until the owner answers.
- A source's licence page, README or record licence differs from section 3 or the licence file.
- The OpenEWLD zip md5 does not match.
- An OpenEWLD copyright report is vague (no file named).
- Mutopia's legal page lists a licence not in the section 6 table.
- More than 2% of the Mutopia pages read so far are `skipped-ambiguous`.

For a single Mutopia piece whose licence is ambiguous: do not fetch it, log `skipped-ambiguous` with the text as
read, and go on. Never guess a licence and never read it from anywhere but that piece's own page.

## 9. Final check: nothing under out/corpus is tracked

Run from `<root>`, at the end of every session that touched the corpus. These commands name `out/corpus` only.

```sh
git ls-files -- out/corpus                         # must print nothing
git status --porcelain --ignored -- out/corpus     # must print only "!! out/corpus/" lines
git check-ignore -v out/corpus/openewld out/corpus/mutopia   # must name .gitignore:73 out/
git diff --cached --name-only -- out/corpus        # must print nothing
```

If any command shows a tracked or staged path: unstage it (`git restore --staged -- <path>`), commit nothing, and
report it to the PM. Then record the result (pass or the fix) in the session note.

## 10. Limitations to state in the protocol

- L1: Mutopia melody is the top voice of the first staff; the theme may be elsewhere.
- L2: OpenEWLD public-domain status is the maintainer's assertion, not checked per file.
- L3: repeats are not expanded in corpus melodies.
- L4: with only these two corpora, folk songs and fiddle tunes are not covered (licence file section 2).

## Decisions needed

- **D1, folder.** The licence file's intended use says the copy goes in "the private results repo's gitignored
  `out/`". The owner decision and this brief say a gitignored `out/` in the repository. This note uses the research
  worktree's `out/corpus/`. Confirm, or name the other checkout.
- **D2, fingerprint tool.** The rules do not fix the canonical token string. Corpus and brief fingerprints only match
  if MG-1110's tool makes both. MG-1110 needs a corpus input (note lists from MusicXML and MIDI, or a reader for
  both). If MG-1110 will not have one, research would need a separate script that copies its canonical form exactly,
  which risks silent mismatches. Engineering should confirm.
- **D3, "manual act".** Rules section 7 says getting a source is a manual act and no tool downloads anything.
  Mutopia needs a shell loop with `sleep 5` over about 2,124 pages. Confirm that a research-run loop counts as the
  approved manual act (it is not part of any product tool).
- **D4, OpenEWLD source.** This note fetches the fixed Zenodo v0.1 zip, which has a checksum. The GitHub head may
  differ (later removals). The drop check reads GitHub Issues to cover that.

## Research rulings on D1-D4 (2026-12-09)

- D1: the folder is `out/corpus/` in the research worktree (C:/GIT/MidiGenesis/.claude/worktrees/research-paper),
  which is gitignored and holds no holdout. This matches the owner's "local copy in the gitignored out/". The private
  results repository is not used for corpora.
- D2: MG-1110 must take a corpus input (MusicXML and MIDI, or note lists) and produce corpus and brief fingerprints
  with one canonical token string. Sent to the lead through the PM as an MG-1110 scope note.
- D3: the owner's approval names the method ("fetch Mutopia piece by piece at a polite rate from the official site"),
  so a research-run fetch loop at the stated rate is the approved manual act. The audit rules' "No tool downloads
  anything" applies to MG-1110 and every product tool: they never fetch.
- D4: the fixed Zenodo v0.1 zip with its md5, plus the Issues drop check, as proposed.
- The 2% ambiguity threshold, reading repeats as written, and accepting the `legal.html#publicdomain` link as PD are
  adopted as research defaults.
