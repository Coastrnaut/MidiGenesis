# Feature Specification: GigaMIDI selection of known released songs, de-duplicated against Lakh

**Feature Branch**: `feat/mg-3709-giga-select`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3709 GigaMIDI corpus selection (mg_evidence giga-select), de-duplicated against Lakh. Rules: research-lakh.md amendments 4, 7 and its note (sections 14, 17, 18), research-datasets.md, giga-genre-map-v1.tsv, owner decisions 246-248; eligibility predicate isolated pending amendment 8 (released-recording match)." Amendment 8 (section 19) arrived before planning and is pinned below.

## Pinned rules (read by sha256, outside every repository)

| Input | sha256 |
|-------|--------|
| research-lakh.md (sections 1, 14, 17-28; amendments 9, 10, 12, 14 rule 6 and 16 rule 1 (sections 20, 22, 24, 26, 28) are final for this feature; amendments 11, 13, 14 rules 1-5 and 15 leave the selection unchanged) | 0601864fa541a0828822a21b677adea01d11cc3aa73b4c7f1702bd7bdc73e436 |
| research-datasets.md (de-duplication rule) | 8e341126f07e0122dab5a953255d585d827e8b2a9896cae3554d6bc61324006f |
| giga-genre-map-v1.tsv (curated and tagtraum values to the 15 labels) | ed04c8e2bc705b26c680eddfcf40a7da4ee6df25917fef4413e4b2402f1e4822 |
| GigaMIDI metadata CSV (Final-Metadata-Extended-GigaMIDI-Dataset-updated.csv) | 68d92dde8c739005b863022fd64962fd083b177171033a95d932320ebf477dc8 |

Owner decisions: 246 (use GigaMIDI for v4), 247 (known songs, not the full file set), 248 ("Real released songs"),
249 (release evidence is any confirmed Spotify match; research's amendment 9, section 20).

## Clarifications

### Session 2026-12-18

Amendment 10 (research-lakh.md section 22; the file is pinned at 0a62bada with amendments 11-18; section 30 (amendment 18) sets rule 2.3 top 3 as at most 3 tags valued at or above, ties past 3 count for none, used by the Lakh industrial_tag) after the clarify step: one combined Lakh+GigaMIDI corpus;
G3 majorities use the level A/B labels of both sources plus the MSD-wide CD2C/CD2 labels (it replaces Q2's Lakh corpus
population below); folds by the one shared function; a count of artist keys that differ only by a leading "the " or
punctuation; the selection is written and hashed before any score of the superset is read; rows join scores by file
sha256.

Amendment 12 (section 24): artist variant groups share one fold. The variant form is the artist key with a leading
"the " removed, "&" and "+" as "and" and every non-letter, non-digit removed; every key of a group (Lakh corpus and
kept GigaMIDI keys together) takes the fold of the group's byte-smallest key; G3 majorities count a group as one artist.
A combined_corpus.tsv (Lakh corpus plus kept GigaMIDI rows, final folds, source, Lakh labels T1/T2/T3) is the input of
record for MG-3705, the section 9 draw and the MG-3713 set B draw. Letters and digits are decided without a Unicode
database: ASCII alphanumerics and every non-ASCII code point outside the punctuation, symbol, combining-mark and emoji
blocks listed in research.md; a key whose variant is empty is its own group. Amendment 14 rule 6 confirms this: the
run record holds the sha256 of the separator table text and the number of non-ASCII variant groups.

Amendment 16 (section 28, owner decision 259): combined_corpus.tsv carries industrial_tag (0/1) per selected file: a
Lakh row is 1 when its track's Last.fm tags qualify for the industrial set under rule 2.3 (--lakh-lastfm, the
track/tag/value export); a GigaMIDI row is 1 when its Discogs, Last.fm or tagtraum audio-text field contains
"industrial" (case-insensitive). The tag never changes selection, genre or folds; the run record counts flagged files
per source and flagged artist groups.

- Q: Which Lakh files does the content hash compare against? → A: The Lakh corpus files of MG-3704 (the Lakh records that enter v2). Byte MD5s compare against all of LMD-full (corpus plus rest lists). Hashing the 165k Lakh rest files would protect no profile, because they never enter one (lead decision, reversible; reported in the run summary).
- Q: Which rows feed the G3 artist majority? → A: Every CSV row with a G1 or G2 label and a non-empty artist key, whatever its release evidence or filters, plus every Lakh corpus file with a CD2C or CD2 label (research-lakh.md section 18 item 1).
- Q: Does a duplicate whose kept copy later fails the section 1.4 filters bring back another copy? → A: No. De-duplication runs before the filters (section 18 order), so the dropped copies stay dropped.
- Q: How is a path in the CSV turned into a file? → A: The leading "./Final_GigaMIDI_V1.1_Final/" is removed and the rest is joined to the --midi-root folder. A path with another prefix is a missing file.
- Q: What does the run do with a repeated MD5 in the CSV? → A: It refuses the CSV as invalid input (exit 5). Research's survey found the MD5s unique.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Select the known released songs of GigaMIDI (Priority: P1)

The research lead needs the GigaMIDI files that are known released songs with a usable genre, full arrangements and no
copy of a Lakh song, written as a corpus list the metric scorer (MG-3703) and the genre statistics (MG-3710) read in
the same form as the Lakh corpus (MG-3704). Every other file is dropped and counted under exactly one reason, so the
counts can be checked against research's survey.

**Why this priority**: the v2 range profiles and v4 need this list; nothing downstream can start without it.

**Independent Test**: run the selection on a synthetic GigaMIDI-shaped folder (a small CSV, synthetic MIDI files, a
synthetic Lakh corpus) and compare the corpus rows and every drop count with the expected values.

**Acceptance Scenarios**:

1. **Given** the pinned inputs, **When** the selection runs, **Then** it writes a corpus list with one row per kept
   file (the MG-3704 columns plus source, genre and tier) and a counts-only selection record, outside every Git
   working tree.
2. **Given** a CSV row that fails a rule, **When** the selection runs, **Then** that row is counted under the first
   failing reason in the fixed order (FR-006) and under no other reason, and the drop counts plus the kept rows equal
   the number of CSV rows.
3. **Given** two runs on the same inputs, **When** their outputs are compared, **Then** they are byte-identical,
   whatever the number of parallel workers.
4. **Given** an input whose sha256 differs from its pin, **When** the selection starts, **Then** it refuses before
   reading any MIDI file and writes nothing.

---

### User Story 2 - De-duplicate against Lakh with a shared content hash (Priority: P1)

A GigaMIDI file that is a byte copy, or a re-saved copy with the same notes, of a Lakh file must not count twice. Lakh
keeps the song; among GigaMIDI copies of the same notes the lowest MD5 is kept.

**Why this priority**: GigaMIDI includes the Lakh files; without de-duplication the same song would weigh twice in a
profile.

**Independent Test**: synthetic pairs: a byte copy of a Lakh file, a re-saved copy with different velocities, tempo,
meta events and track order, a copy with one changed pitch, and two GigaMIDI copies of one song. The content hash is
equal exactly for the copies and the counts name each case.

**Acceptance Scenarios**:

1. **Given** a GigaMIDI row whose MD5 is a Lakh MD5, **Then** it is dropped as a Lakh MD5 duplicate.
2. **Given** a GigaMIDI file whose notes equal a Lakh corpus file's notes, **Then** it is dropped as a Lakh content
   duplicate.
3. **Given** two eligible GigaMIDI files with equal notes, **Then** the one with the lower MD5 is kept and the other
   is dropped as a GigaMIDI content duplicate.
4. **Given** files that differ only in velocity, tempo, meta events, track names or track order, **Then** their
   content hashes are equal; one changed pitch, onset or duration step, or a note moved on or off the drum channel,
   gives a different hash.

---

### User Story 3 - Report the first-run counts (Priority: P2)

The lead and research need, from the first real run: the de-duplication against Lakh, the drops by filter, and the
kept files per genre and tier (RnB and Metal first).

**Independent Test**: the selection record of the synthetic run holds these counts and no path, MD5, artist, title or
per-file value.

**Acceptance Scenarios**:

1. **Given** a finished run, **Then** the selection record holds the drop count per reason, per reason and genre, the
   kept count per genre and tier, the fold sizes, the input hashes and the attribution, and nothing that names a file
   or a song.

### Edge Cases

- A CSV row with fields that hold commas, quotes or line breaks inside quotes is read as one record.
- A file listed in the CSV that is not on disk (the archive may still be unpacking) is dropped as a missing file.
- A row whose curated or tagtraum values map to two genres, or include a value mapped to "(none)" or
  "(descriptive:…)", or a value not in the map, gets no label from that tier.
- An artist with fewer than 3 labelled files, or with no genre at 70% or more, gives no G3 label.
- A MIDI file that cannot be parsed is dropped as unreadable before hashing.
- A match score field that holds a list uses its largest value; a score that is not a number fails the score rule.
- An output folder inside a Git working tree is refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The selection MUST read the GigaMIDI metadata CSV as a stream (the file is about 1.25 GB) and parse
  quoted fields as RFC 4180.
- **FR-002**: Before reading any MIDI file, the selection MUST check the sha256 of the CSV, the genre map and the rules
  file against the pins, and refuse on a difference.
- **FR-003**: Release evidence (amendment 8 rule 1 as changed by owner decision 249): a row is a released song only if audio_text_matches_sid is
  non-empty, and its audio_text_matches_score (the largest value when it is a list) is at least 0.5. Amendment 9 (owner decision 249)
  dropped amendment 8's third condition (a non-empty tagtraum, Discogs or Last.fm field). GigaMIDI's Type and
  instrument_category columns are never read (research found them wrong about drums).
- **FR-004**: Identity (amendment 8 rule 3): the artist and title are non-empty after trimming spaces.
- **FR-005**: Genre (amendment 8 rule 4): G1 when every music_styles_curated value maps to one of the 15 labels and all
  to the same one; otherwise G2 by the same rule on music_style_audio_text_Tagtraum (values matched case-insensitively);
  otherwise G3 when the row's artist key (the MG-3704 casefold key) has at least 3 labelled files, counting every G1/G2
  row of the whole CSV and every MSD track (MG-3704's artist_keys.tsv) with a CD2C (T1) or CD2 (T2) label (amendment 10
  rule 5), and one genre holds at least 70%
  of them. Discogs and Last.fm never give a genre. GigaMIDI's instrument_category column is never read.
- **FR-006**: Every CSV row MUST be counted under exactly one reason, the first that applies in this order:
  no_spotify_match, match_score_below_0_5, no_artist_or_title, released_no_genre,
  dup_md5_lakh, missing_file, parse, dup_content_lakh, dup_content_giga, length_below_60s, length_above_600s,
  pitched_tracks_below_3, no_drum_track, metre_4_4_below_90pct; otherwise the row is kept.
- **FR-007**: The release, identity and genre rules (FR-003..FR-005) MUST form one isolated eligibility decision, so a
  later amendment changes one place.
- **FR-008**: MD5 de-duplication MUST use every Lakh MD5 in the Lakh corpus and Lakh rest lists of MG-3704 (all of
  LMD-full); Lakh wins.
- **FR-009**: The content hash MUST be the sha256 of the sorted list of notes (drum flag, pitch, onset and duration in
  beats rounded to 1/48 beat), ignoring velocity, tempo, meta events, track names and track order, and MUST be one
  function shared with lakh-select's library. Lakh content hashes come from the Lakh corpus files (the Lakh records of
  v2). Among GigaMIDI files with one hash the lowest MD5 is kept; a hash held by a Lakh corpus file drops every GigaMIDI
  copy. Only rows that pass FR-003..FR-005 and the MD5 step are read and hashed (research-lakh.md section 18).
- **FR-010**: The section 1.4 filters MUST be MG-3704's (same thresholds and reason names), applied after
  de-duplication.
- **FR-011**: Each kept file gets the fold of its artist key under MG-3704's rule (sha256("lakh:" + key) mod 5), so one
  artist has one fold across Lakh and GigaMIDI; keys of one variant group (amendment 12) take the fold of the group's
  byte-smallest key, for the Lakh corpus rows too, written to combined_corpus.tsv with no group split across folds.
- **FR-012**: corpus.tsv MUST have MG-3704's columns (path, md5, track, score, fold, artist_key, lead_track,
  lead_median_pitch, lead_name; track empty, score the match score) plus source (giga), genre, tier (G1, G2 or G3) and file_sha256 (amendment 10 rule 7),
  in ascending MD5 order, with lead_map.tsv in MG-3704's form.
- **FR-013**: selection.json MUST hold counts only: every drop reason, the drops per reason and genre, the kept count per
  genre and tier, the fold sizes, the input sha256 values, the sha256 of corpus.tsv and lead_map.tsv, the artist-key leak report (groups of keys
  equal after removing a leading "the ", ASCII punctuation and repeated spaces, over the Lakh corpus and the kept rows;
  counts only) and the attribution (no descriptive block, amendments 8
  and 9) (GigaMIDI, CC BY-NC 4.0, Lee et al. 2025; Lakh as MG-3704). It MUST NOT hold a path,
  MD5, artist, title or per-file value.
- **FR-014**: Outputs MUST be refused inside a Git working tree, written through temporary files, and refused when they
  exist without --overwrite.
- **FR-015**: Outputs MUST be byte-identical across reruns and across worker counts.
- **FR-016**: Tests MUST use synthetic inputs only; nothing from either dataset enters the repository.

### Key Entities

- **CSV row**: one GigaMIDI file's metadata (path, md5, styles, artist, title, match fields).
- **Genre map**: (field, value) to a label, "(none)" or "(descriptive:…)".
- **Content hash**: the note-list digest shared with Lakh.
- **Kept file**: a corpus.tsv row with source, genre, tier, fold and lead lane.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the synthetic fixture every drop reason is reached at least once and the sum of drops plus kept rows
  equals the CSV row count.
- **SC-002**: Two runs (1 and 4 workers) give byte-identical outputs.
- **SC-003**: On the real CSV the release-evidence pool matches research's survey (53,493 rows with a Spotify match;
  the score rule removes none, as its minimum is at least 0.5).
- **SC-004**: The real run completes in under 2 hours on the development machine and reports the counts of User Story 3.
- **SC-005**: No dataset file, path list or per-song row is committed (the output folder check refuses a repository).

## Assumptions

- The MIDI files are unpacked under a folder that holds the CSV's paths after the leading "./Final_GigaMIDI_V1.1_Final/"
  (the command takes that folder).
- MG-3704's corpus.tsv and rest.tsv list every Lakh MD5; the CD2C and CD2 files are those of the Lakh folder.
- Notes are paired per track, channel and pitch, first on first off; a note still sounding at the end of its track ends
  there.
- Byte MD5s in the CSV are unique (research's survey); a repeated MD5 is refused as invalid input.
