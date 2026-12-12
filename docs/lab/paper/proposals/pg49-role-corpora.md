# PG-49 proposal: calibration corpora for role-scoped style bands (bass, drums, lead)

Status: research proposal for the owner, 2026-12-11. Nothing is downloaded, built or committed beyond this file.
Owner choice being served: PG-49 "Research picks data first". Licence pages were read online on 2026-12-11; every
claim not confirmed on an official page is marked **(unverified)**.

## 1. Where the bands stand today

- MG-661 (`specs/661-mg-661-human-referenced-bands-and-style-band-diagnosis/`) built the band machinery from a frozen
  literature list (`docs/lab/engineering/rounds/round6/style-bands-sources.json`, 52 source rows from C13, C15, C16).
  Its `bands` array is **empty**: every source is "literature-only, not transcribed", and every mapping row is
  `definition_match: false` (for example the literature's note-count chord-tone ratio against a duration-weighted or
  all-track registry metric). The spec accepted that honest result (spec.md, Assumptions).
- The only numeric genre bands in the product are MG-635's (`src/generators/genre_profiles.cpp`,
  `attachPopularSongBands`): pop, rock, lofi_hiphop, rnb and trap, computed from the engine's own output (seeds 1..8,
  widened by 0.05). The file says so: "synthetic engine output, not a corpus, and not a quality target".
- `scripts/experiments/corpus_sources.json` lists recorded LLM runs (MG-286/375/642/201), not music corpora; no
  music corpus is used anywhere today.
- Licence rules already in force: FR-008 of MG-661 ("no corpus, score or recording is copied"), the MIT licence of
  the project, no artist imitation, no copied songs, offline default (CLAUDE.md hard rules).

Lesson for PG-49: the blocker was **definition mismatch**, not missing numbers. Computing statistics ourselves, with
the registry's own formulas on a labelled role track, removes that blocker. That is the main argument for corpora.

## 2. Project rules this proposal assumes (owner to confirm)

1. No music or corpus is copied into the repository, the release, the evidence folders or the paper. MIDI stays in a
   gitignored local folder outside the repo tree, never under `out/` paths that are published.
2. Data is used offline only, to compute aggregate band statistics (per style, per role, per metric: count, quantiles,
   chosen band). No training, no model, no retrieval, no generation from corpus material.
3. Only statistics and source hashes are committed: corpus name, version or DOI, archive sha256, per-file sha256 list
   (hashes, not names of songs where names identify copyrighted works), tool revision and the band JSON.
4. No artist imitation: bands are per style and role, never per artist, performer or song; no per-file statistics are
   published; styles with fewer than an agreed minimum of files (proposal: 30) get no band.
5. The owner approves each corpus by name and version before any download. Each download is a separate ask that states
   file name, source and size (system rule for downloads).
6. Bands stay soft (MG-661 FR-006): a band is a reference range, not a quality target.

## 3. Metrics to calibrate per role

Registry ids found in `src/analysis/*.cpp`. Most are computed today over a song or all pitched tracks; PG-49 needs
role-scoped versions (same formula, note population = the role track). Engineering must define those before any
number is computed, or the MG-661 mismatch returns.

| Role | Candidate metrics (registry id) |
|------|---------------------------------|
| Drums | rhythm.syncopation, rhythm.lhl_syncopation, rhythm.onset_entropy, rhythm.groove_consistency, rhythm.pattern_similarity, rhythm.density_consistency, rhythm.duration_entropy, groove.timing_deviation, expression.velocity_range, expression.microtiming |
| Bass | pitch.range_semitones, register (mean/min/max pitch; needs a metric id), rhythm.ioi_median, rhythm.syncopation, rhythm.onset_entropy, pitch.repeated_ratio, interval sizes (melody.stepwise_ratio formula on bass), harmony.chord_tone_ratio (bass on chord root/tones), groove.kick_bass_alignment (needs drums too) |
| Lead / melody | melody.stepwise_ratio, melody.interval_entropy, melody.pitch_entropy, melody.range_usage, melody.leap_recovery, melody.contour_variety, melody.motif_recurrence, pitch.range_semitones, rhythm.syncopation, note density, harmony.chord_tone_ratio (needs chord labels) |

Product genres (`genre_profiles.cpp`): popular (pop, rock, rnb, trap, lofi_hiphop, funk, boom_bap, singer_songwriter,
country_shuffle, progressive_rock), electronic (house, techno, drum_and_bass, breakbeat, uk_two_step, synthwave,
trance, downtempo, trip_hop, chiptune, ...), jazz (bebop, cool, bossa_nova, jazz_waltz, modal, latin, blues), folk
(folk_waltz, bluegrass, celtic_jig, slip_jig), classical and experimental. Electronic genres are the largest gap in
every candidate below.

## 4. Candidates

### 4.1 Drums

**Groove MIDI Dataset (GMD)** - Google Magenta. https://magenta.tensorflow.org/datasets/groove, v1.0.0.
Gillick, Roberts, Engel, Eck, Bamman, "Learning to Groove with Inverse Sequence Transformations", ICML 2019.
- Content: 1,150 MIDI files, about 13.6 h, 10 drummers, over 22,000 measures; drums only (whole file is the role
  track). Per-file genre, beat/fill flag and time signature metadata (field names from the release: **unverified**).
  Genres on the page: afrobeat, afrocuban, blues, country, dance, funk, gospel, highlife, hip hop, jazz, latin,
  middle eastern, New Orleans, pop, punk, reggae, rock, soul.
- Licence: CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/), Google LLC; commercial and derivative use
  allowed with attribution; aggregate statistics allowed (attribution in the band file and paper).
- Provenance: performed by human drummers on a Roland TD-11 to a click; MIDI recorded live. Grooves are original
  performances, not transcriptions of songs: lowest rights risk of all candidates.
- Fit: every drum metric, including microtiming (groove.timing_deviation, expression.microtiming) because timing is
  unquantized. Bias: 10 players, rock-heavy share (**unverified**, check the metadata counts after approval); no
  house/techno/dnb/trap; "dance" label is broad.
- Verdict: **recommend** (primary drum corpus).

**Expanded Groove MIDI Dataset (E-GMD)** - Google Magenta. https://magenta.tensorflow.org/datasets/e-gmd, v1.0.0
(2020-03-31). Callender, Hawthorne, Engel, arXiv:2004.00188 (2020).
- Content: 45,537 sequences, 444.5 h of audio over 43 kits; the same performances as GMD re-recorded; MIDI-only
  archive 103 MB.
- Licence: CC BY 4.0, Google LLC (same terms as GMD).
- Fit: adds no new symbolic performances for band purposes (kit re-renders of GMD); would duplicate counts.
- Verdict: **reject** for calibration (use GMD); fine as a later audio resource, not needed for PG-49.

### 4.2 Bass

**Slakh2100 (redux)** - Manilow, Wichern, Seetharaman, Le Roux (MERL). DOI 10.5281/zenodo.4599666;
https://zenodo.org/records/4599666. Paper: "Cutting Music Source Separation Some Slakh", IEEE WASPAA 2019.
- Content: 2,100 multitrack songs from Lakh MIDI v0.1, each with at least Piano, Guitar, Drums and Bass; per-stem MIDI
  files (`MIDI/Sxx.mid`) and `metadata.yaml` with `inst_class`, `program_num`, `midi_program_name`, `is_drum` per
  stem (slakh-utils README). Redux moves duplicated-MIDI tracks to `omitted/`.
- Licence: CC BY 4.0 (record field). Commercial and derivative use allowed by that licence, statistics allowed.
- Provenance: the MIDI is Lakh MIDI (scraped, see 4.4); only the audio was synthesized by MERL. The CC BY licence
  covers the compilation; it cannot clear rights in the underlying songs.
- Fit: bass and drums role tracks are labelled, so role identification is reliable; also gives kick-bass alignment.
  Download is 104.3 GB of FLAC (whether a MIDI-only package exists is **unverified**). Bias: pop/rock heavy Lakh
  subset, no genre labels in the record.
- Verdict: **conditional** (approve only with the aggregate-statistics rule and a MIDI-only extraction; or take the
  same bass tracks from LMD with a GM-program filter, see 4.4).

**Weimar Jazz Database (WJazzD)** - Jazzomat project, HfM Weimar. https://jazzomat.hfm-weimar.de, release v2.1
(DB 2.2; content page says r2.2/v2.3, 2018-11-09). Pfleiderer et al. (eds.), "Inside the Jazzomat", 2017.
- Content for bass: the `beats` table has `bass_pitch` (one bass pitch per beat) and `chord`; per the FiloBass paper
  about 41 beat-wise bass lines were manually checked and about 415 are automatic (**unverified** on the official
  site). Beat-wise pitches give register, range and step sizes of walking bass, not rhythm.
- Licence: ODbL 1.0 (https://opendatacommons.org/licenses/odbl/1.0/). Published statistics are a "Produced Work":
  allowed with a notice naming the database; a derived database we redistribute would be share-alike. Commercial use
  allowed.
- Provenance: transcribed from commercial jazz recordings (solo melodies by hand in Sonic Visualiser; bass mostly
  automatic). The recordings are copyrighted; the database ships no audio.
- Verdict: **conditional** for jazz bass register/range only (automatic bass pitches are noisy; rhythm metrics not
  possible).

**FiloBass** - Riley and Dixon, QMUL. https://aim-qmul.github.io/FiloBass; paper ISMIR 2023 (Zenodo
10.5281/zenodo.10265335 is the paper PDF only, CC BY 4.0).
- Content: 48 jazz double-bass transcriptions over Aebersold backing tracks; MusicXML, performance-aligned MIDI,
  separated audio stems, beats and chords.
- Licence: site terms: non-commercial research only, user who signs only, no redistribution without written
  permission, terms may change. A Hugging Face mirror lists MIT (**unverified**, conflicts with the site terms).
- Provenance: transcribed from commercial backing recordings ("contains copyright material" per the site).
- Verdict: **reject** (non-commercial, signed per-person licence; conflicts with an MIT product shipping the bands).

**IDMT-SMT-Bass-Single-Track** - Fraunhofer IDMT. https://www.idmt.fraunhofer.de/en/publications/datasets/bass_lines.html,
Zenodo record 7544099. 17 bass lines with note annotations. Licence CC BY-NC-ND 4.0 ("for evaluation purpose").
- Verdict: **reject** (non-commercial, too small, audio-first).

No open, commercially usable, genre-labelled symbolic bass corpus was found. Bass bands for popular and electronic
styles will have to come from Slakh or LMD bass tracks (GM programs 33-40), with their provenance caveat.

### 4.3 Lead / melody

**POP909** - Music X Lab, NYU Shanghai. https://github.com/music-x-lab/POP909-Dataset. Wang, Chen, Jiang, Zhang,
Xu, Dai, Bin, Xia, "POP909: A Pop-song Dataset for Music Arrangement Generation", ISMIR 2020, arXiv:2008.07142.
- Content: 909 popular songs, each with MELODY (vocal melody), BRIDGE (secondary melody) and PIANO tracks, plus beat,
  chord and key annotations; tempo curves hand-labelled. Melody track is labelled by name.
- Licence: MIT ("Copyright (c) 2020 Music X Lab", LICENSE file). Commercial use, derivatives and statistics allowed
  by that licence.
- Provenance: piano arrangements made by professional musicians of existing popular songs (Chinese pop per common
  description: **unverified** on the abstract). The melodies themselves are of copyrighted songs; MIT covers the
  lab's arrangements and annotations, not the song melodies.
- Fit: melody interval, step, range, entropy, motif recurrence, and chord-tone ratio (chord labels included). Strong
  for pop; one regional pop idiom; piano-arranged, no drums or bass tracks.
- Verdict: **recommend** for pop lead bands, with the aggregate-only rule; already cited in paper records (C15).

**Nottingham dataset (Jukedeck clean)** - https://github.com/jukedeck/nottingham-dataset; source: Nottingham Music
Database (Eric Foxley), ABC version by James Allwright, https://abc.sourceforge.net/NMD/.
- Content: about 1,000+ British/Irish folk dance tunes (jigs, reels, waltzes) as ABC with chord symbols and MIDI.
  Melody is the single line; chords are symbols (MIDI track layout **unverified**).
- Licence: Jukedeck repo GPL-3.0. No licence found for the original NMD; the Ashover subset's rights reportedly sit
  with Mick Peat (**unverified**, search result only). GPL governs redistribution of the data; computing statistics
  without redistribution is not restricted by GPL, but the NMD's own terms are unknown.
- Provenance: hand-encoded traditional tunes; mostly public-domain melodies.
- Fit: folk lead bands (celtic_jig, slip_jig, folk_waltz) incl. 6/8 and 9/8 metre. Bias: one tradition, one
  editor's settings.
- Verdict: **conditional** (owner accepts GPL repo plus unknown NMD terms for offline statistics).

**Essen Folksong Collection** - Schaffrath (Essen), Humdrum **kern by David Huron; continued by Ewa Dahlig.
https://github.com/ccarh/essen-folksong-collection (also kernScores, Stanford CCARH; page unreachable on 2026-12-11).
- Content: about 6,255 monophonic folk melodies (5,370 German, 850 other European, 29 non-European per the index);
  a Chinese subset of about 2,246 appears in other mirrors (**unverified**).
- Licence: README: "protected by copyright and ... distributed by license only"; the licence text was not readable
  (LICENSE path 404). A music21 note calls the legal status unclear. **Unverified**.
- Fit: folk melody step/interval/range bands; no chords, no rhythm section.
- Verdict: **conditional, leaning reject** until CCARH confirms the licence terms in writing.

**Weimar Jazz Database (melody)** - as 4.2. 456 hand-transcribed improvised solos (sax, trumpet, trombone, clarinet,
piano, guitar, vibes); styles Traditional, Swing, Bebop, Cool, Hardbop, Postbop, Fusion, Free; onsets, pitch,
duration, bar/beat/tatum, chords. ODbL 1.0.
- Fit: jazz lead bands (bebop, cool_jazz, modal_jazz, jazz_blues). Bias: improvised solos, not composed heads;
  famous-soloist canon, which makes the no-artist-imitation rule (per-style only) essential.
- Verdict: **recommend** for jazz lead bands, with an ODbL notice in the band file.

### 4.4 Multi-role, high-risk

**Lakh MIDI Dataset (LMD)** - Colin Raffel. https://colinraffel.com/projects/lmd/, v0.1. Raffel, "Learning-Based
Methods for Comparing Sequences, with Applications to Audio-to-MIDI Alignment and Matching", PhD thesis, 2016.
- Content: LMD-full 176,581 unique MIDI files; LMD-matched/aligned 45,129 matched to the Million Song Dataset. Drums
  via GM channel 10, bass via programs 33-40; lead melody is not labelled (heuristics needed). No genre labels
  (genre would need MSD tag sets with their own licences: **unverified**).
- Licence: CC BY 4.0 for the dataset. The page states the files were scraped from public internet sources, the author
  transcribed none of them, Copyright meta-events are inconsistent so authorship cannot be attributed, and a few
  thousand files are likely corrupt.
- Provenance risk: most files are amateur transcriptions of copyrighted commercial songs. The CC BY licence cannot
  grant rights the compiler did not hold. Default tempo peaks at 100 and 120 qpm (MusPy, C13-R2 in the band sources).
- Verdict: **conditional** at most, and only if the owner accepts the rights caveat for offline aggregate statistics;
  otherwise **reject**. Prefer Slakh's labelled subset if any LMD-derived data is used.

**MetaMIDI Dataset** and **Wikifonia**-type lead-sheet dumps: not evaluated in depth; also scraped or of disputed
origin. **Reject** for PG-49 unless the owner asks.

## 5. Recommendation tables

### Drums
| Corpus | Licence (verified) | Provenance | Genres useful | Verdict |
|--------|--------------------|------------|---------------|---------|
| Groove MIDI v1.0.0 | CC BY 4.0 | performed | rock, funk, jazz, latin, hip hop, pop, soul, reggae | recommend |
| E-GMD v1.0.0 | CC BY 4.0 | re-render of GMD | same as GMD | reject (duplicate) |
| Slakh2100 drums stems | CC BY 4.0 (compilation) | scraped LMD MIDI | pop/rock | conditional |
| LMD channel 10 | CC BY 4.0 (compilation) | scraped | broad, unlabelled | conditional/reject |

### Bass
| Corpus | Licence (verified) | Provenance | Genres useful | Verdict |
|--------|--------------------|------------|---------------|---------|
| Slakh2100 bass stems | CC BY 4.0 (compilation) | scraped LMD MIDI | pop/rock | conditional |
| WJazzD `bass_pitch` | ODbL 1.0 | auto + checked transcription | jazz (register/range only) | conditional |
| LMD programs 33-40 | CC BY 4.0 (compilation) | scraped | broad, unlabelled | conditional/reject |
| FiloBass | research-only, signed | transcribed | jazz | reject |
| IDMT-SMT-Bass | CC BY-NC-ND 4.0 | recorded | mixed, 17 lines | reject |

### Lead / melody
| Corpus | Licence (verified) | Provenance | Genres useful | Verdict |
|--------|--------------------|------------|---------------|---------|
| POP909 | MIT | professional arrangements of existing songs | pop | recommend |
| WJazzD melody | ODbL 1.0 | hand-transcribed solos | jazz | recommend |
| Nottingham (Jukedeck) | GPL-3.0 repo; NMD terms unknown | hand-encoded traditional | folk | conditional |
| Essen | "by license only", text unread | encoded folk songs | folk | conditional, leaning reject |
| LMD melody (heuristic) | CC BY 4.0 (compilation) | scraped | broad | reject |

## 6. Owner decisions (one line per corpus)

- [ ] D1 Groove MIDI Dataset v1.0.0 (CC BY 4.0) for drum bands: approve download and offline statistics.
- [ ] D2 E-GMD: not approved (duplicate of GMD) - confirm.
- [ ] D3 POP909 (MIT) for pop lead bands: approve, accepting that melodies are of existing songs.
- [ ] D4 Weimar Jazz Database v2.1 (ODbL 1.0) for jazz lead and jazz bass register bands: approve, with ODbL notice.
- [ ] D5 Slakh2100-redux (CC BY 4.0, LMD-derived MIDI) for pop/rock bass and drums: approve or reject the scraped-MIDI caveat.
- [ ] D6 Lakh MIDI Dataset v0.1: approve only if D5 is refused and broader bass coverage is wanted; otherwise reject.
- [ ] D7 Nottingham (Jukedeck, GPL-3.0) for folk lead bands: approve or reject given unknown NMD terms.
- [ ] D8 Essen Folksong Collection: hold until CCARH licence text is read; or reject.
- [ ] D9 FiloBass and IDMT-SMT-Bass: reject (non-commercial terms) - confirm.
- [ ] D10 Confirm the six project rules in section 2, including the 30-file minimum per style band.

## 7. Open questions

1. Role-scoped metric definitions: engineering must specify each metric on a single role track (note population,
   weighting, drum-voice handling) before statistics are computed; who owns that spec (new MG id)?
2. Electronic genres (house, techno, drum_and_bass, trap, uk_two_step) have no open, labelled symbolic corpus here.
   Leave them band-less, or keep MG-635's engine-calibrated bands clearly labelled synthetic?
3. Is publishing aggregate statistics from transcriptions of copyrighted songs (POP909, LMD, Slakh) acceptable to the
   owner under the MIT product licence? A legal reading was not done; this proposal is not legal advice.
4. ODbL: is a committed band JSON a "Produced Work" (notice only) or a "Derivative Database" (share-alike)? Proposal:
   treat it as a Produced Work, keep per-file values out of the repo.
5. Genre labels: GMD has its own; LMD/Slakh have none. Is a genre-agnostic "popular" band acceptable for bass?
6. Slakh MIDI-only access: is there an official MIDI-only package, or must the 104 GB archive be downloaded and the
   audio discarded?
7. Where does the downloaded data live (proposal: a gitignored folder outside the repo, never under `out/` paths that
   are pushed to MidiGenesis-out), and how are archive hashes recorded?
8. MG-661's frozen-source rule refuses any band not from its literature list. PG-49 bands need a new source kind
   ("computed from corpus X at sha Y") and an amendment or new MG id, per cycle-time rule 8.

## 8. Sources read (2026-12-11)

magenta.tensorflow.org/datasets/groove; magenta.tensorflow.org/datasets/e-gmd; colinraffel.com/projects/lmd;
zenodo.org/records/4599666; github.com/ethman/slakh-utils; github.com/music-x-lab/POP909-Dataset (+ LICENSE);
arxiv.org/abs/2008.07142; jazzomat.hfm-weimar.de (download, dbformat, dbcontent pages); github.com/jukedeck/
nottingham-dataset; abc.sourceforge.net/NMD (via search result); github.com/ccarh/essen-folksong-collection;
github.com/humdrum-tools/humdrum-data; aim-qmul.github.io/FiloBass (+ /about); zenodo.org/records/10265335;
idmt.fraunhofer.de bass_lines page. kernScores (kernscores.stanford.edu) refused the connection.
