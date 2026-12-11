# R14: brief authoring kit for the 400 USD study (author template, closed scope checks, overlap audit, sealing, pace)

Status: research item R14 of [study400-readiness.md](study400-readiness.md) (row R14, P05 support), 2026-12-09,
research/paper worktree. It is input for the custodian and the authors. It registers nothing, allocates no MG id and
spends nothing. No run output was read. No brief text exists yet. out/, the holdout, its backup and MidiGenesis-out
were not opened or searched. The RC1 brief files were read for their format only and were not edited.

Scope (owner's staged plan, relayed by the PM): brief writing starts now, toward about 130 briefs, or 195 for the full
design (option 3, n = 150), on **one shared sealed brief set**. Every brief gets every arm: B, C, A, R0, S, W, S-nolock
and D. So one brief must carry what each arm needs (section 1.5).

Pins (research/paper): [rev14-candidate-studies.md](rev14-candidate-studies.md) 7feede747;
[rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) 03e08ce71 (sections 2, 4, 6, 8, 9, 14; cited
"REV-14"); [r05-design-memo.md](r05-design-memo.md) 394183433; [option3-400-proposal.md](option3-400-proposal.md)
f0037281d; [s9-s11-protocol-clauses.md](s9-s11-protocol-clauses.md) 297361a3a (S9-4, S9-5, S11-19..22);
[s6-golden-cases.md](s6-golden-cases.md) 41942816c (rules R-T1..R-E1); [continuity-oracle-proposal.md](continuity-oracle-proposal.md)
0815eefd1 (section 3.1); [design-gap-routes.md](design-gap-routes.md) d00a009aa (sections 2.1, 5, 6.1). RC1 formats,
read only: `docs/lab/paper/exp/briefs.json` (fields `brief_id`, `preset`, `tonic`, `mode`, `tempo`, `metre`,
`duration_s`, `prose`) and `docs/lab/round6/experiments-r6.md`. MGL: `docs/mgl/grammar.md`.

Words used here:
- **Author**: a volunteer outside engineering and research who writes briefs (REV-14 9.1).
- **Custodian**: the person outside engineering and research who holds, audits and seals the set (owner decision O03).
- **Operator**: the person who runs the study after registration and opens the archive (REV-14 9.2).
- **Bars**: authors count bars from 1, inclusive ("bars 13-20"). Tools use 0-based half-open ranges [s, e)
  (continuity proposal 3.1). Bars 13-20 are [12, 20).
- **Pitch numbers**: MIDI numbers, with C4 = 60. Authors may write note names in the request text; check parameters
  use numbers.

## 1. The author template

### 1.1 Fields the author fills in (15)

The author fills one copy per brief. Plain text or the custodian's form; the custodian converts it to canonical
JSON (sorted keys, UTF-8, LF), schema `mg.study400.brief/1` (proposed name).

| # | Field | Type | Allowed values | Example |
|---|---|---|---|---|
| A1 | `prompt_text` | string | 20-80 words, English, the author's own words. Describes the song's character, instruments and form. No names of real people, artists, bands, composers, songs, albums, labels, films or games. No "in the style of". No lyrics, URLs or MGL keywords. Must not contradict A2-A8. | "A slow late-night groove with warm electric piano chords, a round bass that follows the chord roots in octaves, and a steady drum beat. A short intro, one verse, a chorus that lifts a little, and a quiet ending." |
| A2 | `genre` | enum | One label from the closed list in 1.3 | `soul` |
| A3 | `key` | enum | `<tonic>_<MAJOR or MINOR>`; tonic one of C, C#, Db, D, Eb, E, F, F#, Gb, G, Ab, A, Bb, B. Major and minor only (the key check reads only these) | `E_MINOR` |
| A4 | `tempo_bpm` | integer | 40-220; one tempo for the whole song | `84` |
| A5 | `metre` | enum | `2/4`, `3/4`, `4/4`, `6/8`; one metre for the whole song. Bar length at 480 PPQ: 960, 1440, 1920, 1440 ticks | `4/4` |
| A6 | `bar_count` | integer | 16-64; equals the sum of the section bars in A7 | `24` |
| A7 | `form` | list of 3-8 sections | Each: `name` (A-Z, 0-9, `_`, at most 12 characters, unique), `type` (INTRO, VERSE, PRE_CHORUS, CHORUS, BRIDGE, BREAK, OUTRO), `bars` (2-16). Sections run in order from bar 1 | INTRO 4, VERSE 8, CHORUS 8, OUTRO 4 |
| A8 | `tracks` | list of 3-6 tracks | Each: `name` (A-Z, 0-9, `_`, unique, non-empty; becomes the SMF track name, which is the track id, S11-19); `role` (LEAD, BASS, PAD, PIANO, ARPEGGIO, DRUMS); `program` (GM 0-127; DRUMS uses 0); `channel` (1-16, unique; DRUMS is 10, every other track is not 10); `register` (`low..high` note names, required on every pitched track, at least 12 semitones wide); `source` (an engine name from the release's engine list, or `THEME <name>` for a melody the author writes). At most one DRUMS track. At least two pitched tracks | `BASS`, BASS, 33, 2, `E1..E2`, `bass_octave` |
| A9 | `base_plan_mgl` | string | An MGL 1 plan, at most 120 lines, that states exactly A3-A8: one `KEY`, one `TEMPO`, one `METER`, the `SECTION`s of A7, at least one `HARMONY`, and one `TRACK` per A8 entry with explicit `ROLE`, `PROGRAM`, `CHANNEL`, `REGISTER` (pitched tracks) and `ENGINE` or `THEME`. Not allowed: `COMPOSITION`, `PPQ`, `PICKUP`, a second `TEMPO` or `METER`, `MODULATE`, `LOCK`, `PATCH`, comments. Every `THEME` is the author's own melody | see 1.4 |
| A10 | `edit_request` | string | 10-60 words, plain words, as a user would ask. Names the scope (section name or bar numbers, and track names). Names the target of every scope check in musical words: the key name, the instrument name from the GM list, the lowest and highest note, the notes per bar, the new bar count. Asks for nothing outside the scope. Does not ask to change tempo, metre or any track outside the scope. Does not mention locks, tools or the system | "In the chorus, make the bass busier and higher: keep it between A2 and A3 and play about six to eight notes per bar." |
| A11 | `scope_kind` | enum | `track`, `section`, `region` (O11). `chord` is reserved and not allowed unless the owner adds a chord stratum (section 7, D5) | `region` |
| A12 | `scope_tracks` | list of track names | `track`: exactly 1 pitched track. `section`: every track. `region`: 1 or 2 tracks | `[BASS]` |
| A13 | `scope_bars` | `{from_bar, to_bar}` integers, 1-based, inclusive | `track`: 1 to A6. `section`: exactly the bars of one A7 section. `region`: 2-8 bars | `{13, 20}` |
| A14 | `scope_checks` | list of 2-4 checks | Each: `check` (KEY, RANGE, DENSITY, PROGRAM, BARS), `track` (a scope track; not used by KEY and BARS), `params`. Rules in section 2 | RANGE BASS 45..57; DENSITY BASS 6.0..8.0 |
| A15 | `originality` | boolean | `true` only if the brief carries this statement (form AI, every brief under the exploratory design): "Written by the project's research session (an AI agent). It copies no song, melody, chord chart or text, imitates no artist, and names no real person or work." For a human author only (form H): "I wrote this brief myself, by hand, without AI tools. It copies no song, melody, chord chart or text, and imitates no artist." The form each brief carries (AI or H) is recorded beside its hash in the list-freeze commit | `true` (form AI) |

Note on A15 (2026-12-09, research ruling NS-15-1, rev15-artifact-manifest.md section N5). The earlier A15 text made
every author state "I wrote this brief myself, by hand, without AI tools." Under the owner's "Exploratory, dev
briefs" decision (relayed verbatim by the PM, 2026-12-09) every brief is written by the project's research session,
an AI agent session (study400-exploratory-design.md section 2.1). That statement would be false. A15 now states
AI-session authorship. The hand-authorship form is kept only for a human author. No brief may claim "without AI
tools" unless a human wrote it that way.

Sub-fields: A7 has 3 per section, A8 has 6 per track, A13 has 2, A14 has 3 per check (14 sub-fields in all).

### 1.2 Fields the author does not fill in (21)

The author sees these only as a description of what will happen.

Filled by the custodian at intake and sealing (12):

| # | Field | Type | Rule | Example |
|---|---|---|---|---|
| B1 | `brief_id` | string | `W` + 6 random hex digits, drawn by the custodian; never the authoring order | `W3F9A0C` |
| B2 | `author_code` | string | Opaque code per author (`AU01`...). Never a name | `AU03` |
| B3 | `tranche` | integer | Sealing batch number (section 5) | `2` |
| B4 | `template_sha256` | hex | sha256 of this template version and of the section 2 list version, fixed before the first brief | |
| B5 | `lock_set` | canonical list | The complement of the scope (1.5). Not authored. The author confirms the plain description in checklist item 14 | `[{KEYS, 0, end}, {PAD, 0, end}, {DRUMS, 0, end}, {LEAD, 0, end}, {BASS, 0, 23040}, {BASS, 38400, end}]` |
| B6 | `lock_set_sha256` | hex | B5 hashed in the S9-4 canonical form | |
| B7 | `scope_sha256` | hex | The scope region (sorted track names, start tick, end tick or `end`) in the S9-4 form | |
| B8 | `whole_song_scope_sha256` | hex | All tracks, tick 0 to `end`, in the S9-4 form | |
| B9 | `base_plan_sha256` | hex | sha256 of A9 after `mgl format` (canonical form) | |
| B10 | `brief_sha256` | hex | sha256 of the canonical brief JSON (A1-A15, B1-B9) | |
| B11 | `overlap` | object | Maximum of each overlap measure (section 3) and the flags raised and cleared | |
| B12 | `precheck` | object | Lint result and the pre-seal feasibility codes (5.1 step 4) | |

Filled after the master seed is drawn at registration, before the first attempt (9):

| # | Field | Type | Rule |
|---|---|---|---|
| C1 | `brief_seed` | integer | Derived from the master seed by the registered generator (REV-14 section 8) |
| C2 | `base_sha256` | hex | The base song SMF: A9 compiled offline at C1 (0 USD) |
| C3 | `n_base` | integer | Note count of the base song |
| C4 | `n_scope` | integer | Base notes in the scope region (inclusion rule 3: at least 8) |
| C5 | `l_size` | integer | Base notes in the lock set, \|L\| (inclusion rule 2: at least 16) |
| C6 | `declared_context_sha256` | hex | The MG-1061 RegionContext of the scope, computed from the base song (option 3 section 3); never the empty-context hash (S9-12a, `context_empty`). Not authored |
| C7 | `base_check_verdicts` | list | Each scope check on the base song: pass, fail or not evaluable |
| C8 | `inclusion` | object | Verdict and reason for REV-14 section 6 rules 1-5 |
| C9 | `order_index` | integer | Position in the seeded stratified order (section 6) |

**Field count: 36 fields (15 author, 12 custodian at sealing, 9 after the master seed), plus 14 author sub-fields.**

### 1.3 Closed genre list (proposed; fixed by the custodian before the first brief)

`pop`, `rock`, `folk`, `country`, `blues`, `jazz`, `soul`, `funk`, `rnb`, `hip_hop`, `electronic`, `ambient`,
`latin`, `reggae`, `classical`, `film`. Sixteen generic labels. No label names an artist or a work. No genre may
exceed 15% of the sealed set (section 6.4). The list is a stratum label only. It does not select an engine.

### 1.4 Worked example (original; written for this file)

```text
A1  A slow late-night groove with warm electric piano chords, a round bass that follows the chord roots in
    octaves, and a steady drum beat. A short intro, one verse, a chorus that lifts a little, and a quiet ending.
A2  soul        A3  E_MINOR     A4  84      A5  4/4      A6  24
A7  INTRO 4 (INTRO); VERSE 8 (VERSE); CHORUS 8 (CHORUS); OUTRO 4 (OUTRO)
A8  KEYS  PIANO  4  1  C3..C5  comp_block
    BASS  BASS  33  2  E1..E2  bass_octave
    PAD   PAD   89  3  G3..G4  pad_voice_led
    LEAD  LEAD  73  4  E4..E5  THEME HOOK
    DRUMS DRUMS  0 10  -       drums_rock
A9  MGL 1
    KEY E_MINOR
    TEMPO 84
    METER 4/4
    SECTION INTRO 4 BARS { TYPE INTRO; HARMONY main }
    SECTION VERSE 8 BARS { TYPE VERSE; HARMONY main }
    SECTION CHORUS 8 BARS { TYPE CHORUS; HARMONY lift }
    SECTION OUTRO 4 BARS { TYPE OUTRO; HARMONY main }
    HARMONY main { Em | Am | D | Bm }
    HARMONY lift { C | D | Em | Em | C | D | B7 | Em }
    THEME HOOK { MOTIF E5 D5 B4 R G4 A4 B4; RHYTHM 1/4 1/8 3/8 1/8 1/8 1/4 3/4 }
    TRACK KEYS { ENGINE comp_block; ROLE PIANO; CHANNEL 1; PROGRAM 4; REGISTER C3..C5 }
    TRACK BASS { ENGINE bass_octave; ROLE BASS; CHANNEL 2; PROGRAM 33; REGISTER E1..E2 }
    TRACK PAD { ENGINE pad_voice_led; ROLE PAD; CHANNEL 3; PROGRAM 89; REGISTER G3..G4 }
    TRACK LEAD { ROLE LEAD; THEME HOOK; CHANNEL 4; PROGRAM 73; REGISTER E4..E5; SECTIONS VERSE, CHORUS, OUTRO }
    TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS; CHANNEL 10; PROGRAM 0 }
A10 In the chorus, make the bass busier and higher: keep it between A2 and A3 and play about six to eight notes
    per bar.
A11 region      A12 [BASS]      A13 bars 13-20 (tools: [12, 20), ticks [23040, 38400))
A14 RANGE  BASS  45..57   (A2..A3; base register E1..E2 = 28..40 is disjoint, so it fails on the base by construction)
    DENSITY BASS  6.0..8.0
A15 true
```

This plan validates with no diagnostics (MCP `mgl_validate` and `mgl_format`, offline, 2026-12-09, revalidated the
same day after LEAD gained the OUTRO; log in [r14-example-validation.md](r14-example-validation.md)). A1 describes what
the engines do (`bass_octave`: octave bass on the chord roots; `drums_rock`: a rock-style beat), so it does not
contradict A8. It has not been compiled. R04 compiles it with the pilot briefs (it may become a dev brief, never
a withheld one).

Checklist item 9 for this example: HOOK (E5 D5 B4, rest, G4 A4 B4) was written for this file by the research session (form AI; corrected 2026-12-09, old text: "was written by hand for this file"). It is a short,
plain figure (a step and a third down, then two steps up) and imitates no known tune, hook or riff. No search against
outside melodies was run for it, and the author's tick is not proof. The control is the custodian's overlap audit
(section 3). Note that the rest splits HOOK into two 3-note runs, shorter than M2's 6-note fingerprint, so for this
theme the audit rests on the custodian's read and the M5 screen, not on M2.

Two more scope shapes on the same base song, for the author's orientation only:
- `track`: "Change the pad to a string section sound, held between C3 and C5." A12 `[PAD]`, A13 bars 1-24;
  PROGRAM PAD 48 (base 89: fails by construction); RANGE PAD 48..72.
- `section`: "Stretch the outro to eight bars and let it end in A minor." A12 all tracks, A13 bars 21-24; BARS 8
  (base 4: fails by construction); KEY A minor (signature 0 against E minor's 1 sharp). Every track plays in the
  OUTRO (LEAD's `SECTIONS` includes it), so checklist item 16 holds. The scope ends at the last bar, so the KEY window
  is [tick(20), end) and reads the whole stretched outro (2.1).

### 1.5 What each arm takes from the brief

| Arm | Takes | Brief fields |
|---|---|---|
| R0 | the base song | C2 |
| B (= E0) | base, lock set, scope; native scoped regeneration (MG-1059) | C2, B5, A12-A13 |
| C | as B plus the declared context | as B, C6 |
| A (native) | base, whole-song region, no locks | C2, B8 |
| S | `description`, `hints`, `base_plan`, `prompt`, `scope` (design-gap-routes 2.1); locks applied | A1, A2, A4, A9, A10, A12-A13, B5 |
| W | the S request without `scope`; no locks (design-gap-routes 6.1) | A1, A2, A4, A9, A10 |
| S-nolock | the S request; no locks | as S, without B5 applied |
| D | the S request plus `declared_context`; locks applied | as S, C6 |
| scoring (all arms) | L from the lock set, scope checks, N_scope, N_base | B5, A14, C3-C5 |

The base plan text (A9) is fixed at sealing. Its notes depend on the brief seed, so the base song, the counts and the
declared context exist only after registration (C1-C6). This is why authors never see a base song.

### 1.6 Lock set and scope rules (from S-6, S11-19..22)

- The lock set is the complement of the scope, on every track (REV-14 2.4). The author does not choose it.
  - `track`: every other track, all ticks.
  - `section`: every track outside the section's bars.
  - `region`: every track not in A12, all ticks; and the A12 tracks outside the region's bars.
- Regions are by onset only, half-open (R-R1). A note that starts before the scope and sounds into it is locked.
- **End of song (proposed, D3).** A scope that ends at the last bar runs to `end` (open), so a longer ending is inside
  the scope. Every other range ends at its bar tick. Lock ranges after the song end run to `end` too, so notes added
  past the end on a locked track count as lock violations. Check windows follow the same rule (2.1).
- Tracks are matched by name (S11-19). Names must be unique and non-empty, or the output is invalid.
- A changed program on a locked track is a lock violation (S11-20). So PROGRAM checks are allowed only for `track`
  scopes, where the whole track is in scope.
- The lock set must hold at least 16 base notes and the scope at least 8 (inclusion rules 2 and 3). Authors make this
  likely: locked tracks play in most sections, and the scope tracks play in every scope bar (not cut by `SECTIONS`
  or `MUTE`).
- **Continuity windows.** The continuity proxy reads k = 2 bars of the base on the scope tracks on each side of the
  scope (continuity proposal 3.1). A `region` or mid-song `section` scope should have at least 2 bars of music on its
  tracks on at least one side, and preferably both. A `track` scope spans the whole song, so it has no window: its
  continuity values are unknown by construction (D6).

### 1.7 Author checklist (one per brief; every box must be ticked before submission)

- [ ] 1. This brief was written by the project's research session (an AI agent) and is original: it copies no song,
      melody, chord chart or text, imitates no artist, and names no real person or work (A15, form AI). A human
      author ticks the form H statement of A15 instead. (Changed 2026-12-09, NS-15-1. Old: "I wrote this brief by
      hand, without AI tools, and it is original (A15)." That was false for research-written briefs.)
- [ ] 2. The description (A1) is in my own words, 20-80 words, with no real names, no "in the style of", no lyrics.
- [ ] 3. The description does not contradict the genre, key, tempo, metre, form or instruments.
- [ ] 4. Genre is from the closed list; key is major or minor; tempo 40-220; metre is 2/4, 3/4, 4/4 or 6/8.
- [ ] 5. The section bars add up to the bar count (16-64), with 3-8 sections of 2-16 bars each.
- [ ] 6. 3-6 tracks, unique names, at most one DRUMS track on channel 10, no other track on channel 10.
- [ ] 7. Every pitched track has a PROGRAM and a REGISTER at least 12 semitones wide.
- [ ] 8. The MGL plan states exactly the fields above and uses none of the forbidden statements (A9).
- [ ] 9. Every THEME melody was written for this brief by the author named in A15 and is not a known tune, hook or
      riff. (Changed 2026-12-09, NS-15-1. Old: "Every THEME melody is my own and is not a known tune, hook or riff.")
- [ ] 10. The edit request names the scope and the target of every check in plain musical words.
- [ ] 11. The edit request asks for nothing outside the scope and does not change tempo or metre.
- [ ] 12. The scope matches its kind: `track` 1 track all bars; `section` all tracks, one section; `region` 1-2
      tracks, 2-8 bars.
- [ ] 13. 2-4 checks from the closed list; each follows its own rule in section 2.
- [ ] 14. I read the lock set: everything outside the scope stays exactly as it is.
- [ ] 15. At least one check fails on the base by construction (section 2.2).
- [ ] 16. The scope tracks play in every scope bar; locked tracks play in most sections.
- [ ] 17. For a `region` or mid-song `section`, the scope tracks play in the 2 bars before or after the scope.
- [ ] 18. I have not seen any RC1 prompt, the product's prompt kit or model reference, or any study output.
- [ ] 19. I have not shown this brief to anyone except the custodian.

## 2. The closed scope-check list

Five checks: KEY, RANGE, DENSITY, PROGRAM, BARS. The chord-at-bar check is dropped (owner placement 2026-12-09, S11-1).
Each check is scored by plain counting on O1 tuples by the O5 oracle (MG-1049 key, MG-1050 counting), and by the
product, and both must agree (S11-8).

### 2.1 Common rules

- Notes: O1 tuples at 480 PPQ (R-T1, R-P2). A note is in the check window by its onset, half-open (R-R1). The check
  window is the brief's scope bars [tick(s), tick(e)), from A13, never from the output. BARS uses its own rule.
- **Window at the song end (proposed, part of D3).** When the scope ends at the last bar (e = A6), the window is
  open: [tick(s), end). KEY, RANGE and DENSITY then read every scope-track note from tick(s) on, including bars an
  output adds past the base end, so each check reads the whole edited span (a BARS lengthening is checked in full for
  KEY and RANGE). The window start and the DENSITY divisor b = e - s still come from A13; the output never sets them.
  Every other window ends at tick(e).
- Track: matched by its name (S11-19). A missing scope track fails every check that names it.
- Invalid or missing output: every check fails (S11-21; E = E_max anyway).
- Unknown is never met (MG-1054). A check that cannot be evaluated on an output fails there.
- Exact arithmetic. No tolerance on any value. Limits are inclusive.
- 2-4 checks per brief. A check type may repeat on different tracks. Two checks may not contradict each other.
- DENSITY and BARS may not be in the same brief (with the open window the count covers the new length while b stays
  e - s, so the ratio would not be notes per edited bar).
- Every check's target must appear in A10 in plain words. There are no hidden checks.

### 2.2 The five checks

| Check | Params | Pass rule (output) | Allowed for | Author constraints | Fails on base by construction |
|---|---|---|---|---|---|
| **KEY** | `tonic` (pitch class 0-11; enharmonic names are equal), `mode` (major, minor) | The O5 key method, reading the notes of every scope track whose role is not DRUMS in the check window, returns exactly one label, and it equals (tonic, mode). A tie, an ambiguous result or "not enough notes" (the O5 evaluability rule) fails. Key-signature events are ignored (G21c) | `section`; `region` with 2 pitched tracks | Scope at least 2 bars (4 or more recommended). Target key signature differs from the song key's signature by at least one accidental: a relative major or minor is not allowed (G21a shows that confusion). Two or more accidentals recommended | No. Likely, not guaranteed |
| **RANGE** | `low`, `high` (MIDI 0-127) | The track has at least 1 note in the window, and every such note has low ≤ pitch ≤ high. An empty window fails (no vacuous pass) | any kind; pitched track only | 7 ≤ high - low ≤ 24; 21 ≤ low; high ≤ 108 | Yes, if [low, high] is disjoint from the track's base REGISTER (engines keep to REGISTER) |
| **DENSITY** | `min`, `max` (one decimal place) | count = the track's notes in the window (each chord note counts); b = e - s (brief bars). Pass if min × b ≤ count ≤ max × b, computed in tenths as integers | any kind; any track, drums included | 0.5 ≤ min; max - min ≥ 1.0; max ≤ 16.0 | No |
| **PROGRAM** | `program` (GM 0-127) | The track's first program change equals `program`. No program change fails | `track` only (a program change on a partly locked track breaks the lock, S11-20); pitched track only | program differs from the base PROGRAM; the GM instrument name is in A10 | Yes, if it differs from the base PROGRAM |
| **BARS** | `bars` (integer) | T_end = the largest onset + duration over all output notes on all tracks. B_out = ceil(T_end / bar_ticks) - s. Pass if B_out = bars | `section` or `region` whose scope ends at the last bar (D3) | bars ≥ 2; (e - s)/2 ≤ bars ≤ 2(e - s); bars ≠ e - s | Yes, if bars > e - s (lengthening). Shortening is allowed but is not by construction |

Every brief needs at least one check marked "yes" in the last column (checklist item 15). That makes REV-14 inclusion
rule 4 ("at least one fails on the base") almost certain before any seed exists.

### 2.3 Worked values (hand checks for the O5 goldens; to be added beside rev10 R1, D1, PR1, B1)

On the S-6 base B0 (4/4, 480 PPQ, bar = 1920 ticks; Bass notes 36, 43, 41, 43; scope SC-A [0, 2)):
- RANGE Bass 40..52: note 36 < 40, fail (as SC2).
- DENSITY Bass 4.0..8.0: count 4, b = 2; 40 × 2 = 80 > 10 × 4 = 40, fail (as SC3).
- PROGRAM Bass 34: base 33, fail (as SC1).
- BARS 3 (scope to the end, s = 0): T_end = 3840, ceil(3840 / 1920) - 0 = 2 ≠ 3, fail. On G18's output: T_end =
  3360 + 480 = 3840, B_out = 2, so BARS 2 would pass, but it is not allowed (bars = e - s).
- KEY: G21a, G21b and G21c as in s6-golden-cases.md.

## 3. The custodian's overlap audit

Run by the custodian before each tranche is sealed, and again over the whole set before the root seal (section 5).
Research sees counts, thresholds, maxima and hashes only. Authors write originals; the audit uses no copied music and
keeps no copy of any outside melody or text.

### 3.1 Sources compared

| Source | Who may hold it | Notes |
|---|---|---|
| Every other brief in the set (all tranches) | custodian | Text, plan and motif checks |
| All pilot and dev briefs (R04: the nine-brief panel and the 10 pilot briefs) | custodian | Research hands them over as files with hashes |
| RC1 tuning prompts (`docs/lab/engineering/protocol/prompts/tuning.json`) | custodian | Committed file |
| RC1 holdout prompts | custodian only, if the owner allows (O10) | If not allowed, the protocol states the gap |
| RC1 paper briefs (`docs/lab/paper/exp/briefs.json`) and the RC1 experiment briefs named in `experiments-r6.md` | custodian | Committed files |
| The product's prompt kit and examples: `docs/lab/reference/mgl/model-reference.md` worked examples, `docs/mgl/grammar.md` examples, `docs/samples/*.mgl`, the S, W and D template texts | custodian | Authors never see model-reference.md |
| Public corpora (3.4) | custodian, as fingerprints only | Named, licence-checked and approved at P05 |

### 3.2 Text measures (A1, A10, and A1 + A10)

Normalise: Unicode NFKC, lower case, every character not a-z or 0-9 replaced by a space, spaces collapsed.
- **T1** word 5-gram Jaccard (sets of 5-token windows). Undefined for texts under 5 words; then T2 only.
- **T2** character 8-gram Jaccard over the normalised string, spaces included.
- **T3** masked T1 and T2: before the n-grams, replace each key name ("e minor", "f sharp major") by one token, and
  each number by one token. T3 catches fill-in formulas with new values, which T1 and T2 miss.
- **T4** exact duplicate of A1 + A10 after normalising.

Flag: any pair with T1, T2 or T3 ≥ 0.50 (REV-14 9.3 threshold, extended to T3), or T4.

Planted pairs (goldens for the audit tool; computed with a scratch script, `python -I`, standard library only,
no repo import, sha256 45cc9483c0ca819eca27d2dc3a0064d6860100d5bb46c639836e59a89ddba28f, kept in the session
scratchpad, not committed). Base text: the first sentence of the earlier A1 example, "A slow late-night groove with
warm electric piano chords, a round bass that walks under them and soft brushed drums.", plus "Two verses, a short
chorus and a quiet ending." (A1 in 1.4 was reworded on 2026-12-09; the goldens keep this base text, so the values
below stand.) Values are intersection / union.

| Case | Pair | T1 word 5-gram | T2 char 8-gram | T3 masked (T1 / T2) | Flag |
|---|---|---|---|---|---|
| OA-1 | identical | 26/26 = 1.0000 | 152/152 = 1.0000 | 1.0000 / 1.0000 | yes |
| OA-2 | upper case, ";" for "," | 26/26 = 1.0000 | 152/152 = 1.0000 | same | yes |
| OA-3 | one word changed | 21/31 = 0.6774 | 141/165 = 0.8545 | same | yes |
| OA-4 | four words changed | 9/43 = 0.2093 | 107/200 = 0.5350 | same | yes (T2) |
| OA-5 | the two sentences swapped | 22/30 = 0.7333 | 144/160 = 0.9000 | same | yes |
| OA-6 | an unrelated brass-band text | 0/50 = 0.0000 | 0/283 = 0.0000 | same | no |
| OA-7 | "Jig instrumental in G major at 112 BPM, 6/8 time, about 120 seconds long." vs the same with D major, 104, 150 | 1/21 = 0.0476 | 38/88 = 0.4318 | 10/10 = 1.0000 / 68/68 = 1.0000 | yes (T3 only) |

OA-7 is the reason for T3. A formula brief with new values passes T1 and T2.

### 3.3 Plan and music measures (A9)

- **M1 plan text.** Tokenise the canonical plan (`mgl format`). Drop every grammar keyword (from the release's
  `mgl grammar --format json` keyword index). Word 5-gram Jaccard on the remaining tokens (names, pitches, chord
  symbols, numbers). Flag at ≥ 0.50, against other briefs and the prompt kit plans.
- **M2 melody.** For each THEME, after expanding `FROM` and `TRANSFORM`, write one token per note after the first:
  (interval in semitones from the previous sounding note, duration ratio to the previous note as a reduced
  fraction). Rests break the chain. Fingerprint = every run of 5 tokens (6 notes). This is transposition-invariant.
  Plain figures are exempt: runs where every interval is +1 or +2, or every interval is -1 or -2 (scale runs), every
  interval is 0, or the notes form one triad (major or minor) in one direction.
  - Between briefs: a shared non-exempt fingerprint is a flag; the later brief is replaced.
  - Against public corpora (3.4): a shared fingerprint goes to custodian review, not automatic replacement, because
    short matches can be chance. If the custodian or the author recognises the tune, the brief is replaced.
- **M3 harmony.** A HARMONY of 8 or more chords identical to another brief's (same symbols, same bar split) is a
  diversity flag: the custodian asks one author to vary it. Common progressions are shared vocabulary, so there is no
  corpus check on harmony.
- **M4 structure signature.** (genre, key, metre, tempo within ±10, form section types, scope kind, check types and
  targets). Two briefs with the same signature are flagged; the later one is changed.
- **M5 names.** A1, A10, section names, track names and THEME names are screened for proper names, titles and
  "style of" wording, by a fixed word list plus a read by the custodian. Any hit is returned to the author.

The thresholds for M1, M2 and M4 are proposed. They are fixed in the audit's rules file before the first tranche is
audited and never changed after (S11-14 in spirit). The report states them.

### 3.4 Public corpora without copying music

- The custodian holds no copy of copyrighted music. For M2 only fingerprints (hashes of the 5-token runs) are kept,
  never melodies.
- Candidate sources: public-domain or openly licensed symbolic melody collections, and the published task lists of
  prior symbolic-edit benchmarks (r08-full-reads.md) for the text measures. Each is named with its licence and
  version at P05. Getting any of them is a manual act approved by the owner; no tool downloads anything.
- Fingerprints are computed once per source, hashed, and the fingerprint file's sha256 goes in the audit report.
- If no source is approved by P05, the audit runs without 3.4, and the protocol states the gap. Authorship rules
  (A15, checklist items 1 and 9) still apply.

### 3.5 Replacement and report

- A flagged brief goes back to its author with the flag code and the measure value, never the matching text of an
  RC1 or holdout source. The author writes a new brief of the same scope kind. The new brief is audited again.
- Report per tranche and for the whole set: briefs audited; pairs compared per source; flags per measure and source;
  replacements; final maximum per measure and source; the rules-file sha256 and the tool version. Research and
  engineering get this report. It contains no brief text.

### 3.6 Tool

The audit is a deterministic offline program run by the custodian. Under the tooling rule it is C++ (an `mg_evidence`
command or a kit operation, MG-1043). It needs an engineering row; this file allocates none (D9). Its goldens are
OA-1..OA-7 above plus planted motif pairs (a transposed copy: flag; a copy with one note changed in a 6-note theme:
no flag; a scale run: exempt). Until the tool exists, the custodian collects and lints briefs but seals nothing.

## 4. Who may see what before registration

| Role | May see | May not see |
|---|---|---|
| Author | The template, checklist, genre list, check list, GM program names, the MGL grammar (`docs/mgl/`), the release's engine name list; their own briefs | Other authors' briefs; RC1 prompts and briefs; model-reference.md; the S, W, D templates; any base song or study output; anyone's study results |
| Custodian | Every brief; every overlap source (RC1 holdout prompts only if O10 allows) | Any study output before unblinding. Never runs an arm or a paid call |
| Research | Counts, hashes, the audit report, stratum and author-code counts, inclusion counts | Any brief text, plan or check value of the withheld set |
| Engineering | Hashes and the manifest schema; field names | Brief text, plans, check values |
| PM, owner | Hashes and counts (unless the owner is custodian, O03) | Brief text, unless custodian |
| P08 reviewer | Template, check list, audit method and report | Brief text before registration |
| Operator | Nothing of the set before registration and release qualification | |

Channel: authors send briefs to the custodian directly, never through the repo, an issue tracker, a shared chat with
engineering or research, or any AI tool. Author questions go to the custodian, who answers from this file only and
keeps a dated log in the archive.

## 5. Sealing

### 5.1 Steps

1. **Freeze the kit.** Before the first brief: the custodian records B4 (this template, the check list, the genre
   list, the audit rules file, the engine list, each with sha256) in a dated hash-only commit.
2. **Intake.** The custodian assigns B1-B3, converts the brief to canonical JSON and checks every field rule of 1.1
   and 2.2. A failure goes back to the author with a field code.
3. **Lint.** `midigenesis mgl validate --lint` and `mgl format --check` on A9 with the pinned release binary, offline.
4. **Pre-seal feasibility (proposed).** One offline compile at a fixed check seed (0), never a brief seed. It checks
   only: the plan compiles; scope tracks have notes in every scope bar; N_scope ≥ 8; \|L\| ≥ 16; each
   by-construction check fails. Codes only go back to the author, never notes. The final inclusion still runs at the
   brief seed (C8).
5. **Audit.** Section 3, against all sources and all earlier tranches.
6. **Pack the tranche.** Canonical JSON per brief, sorted by B1; a manifest line per brief with B1-B12 (no text in
   the manifest); a deterministic archive (sorted entries, fixed times). sha256 of each brief file and of the archive.
7. **Record.** A dated commit with hash only: tranche number, brief count per scope kind, archive sha256 and the list
   of per-brief sha256. No text, no genre per brief.
8. **Root seal.** After the last tranche: a full-set audit, then one root manifest listing every tranche archive hash,
   and its sha256 in a dated commit. This is the "one archive" of REV-14 9.2.
9. **Keep.** Two copies of each archive, encrypted with a key held by the custodian alone. Neither copy is in a repo.

### 5.2 After registration (order fixed now)

1. Registration records the master seed (REV-14 section 8).
2. The custodian derives C1, compiles every base song offline, computes C2-C7 and the inclusion verdicts (C8), and
   writes them to a manifest supplement. Its sha256 is committed before any study attempt. Research sees counts only.
3. The seeded order (section 6) is computed over the included briefs (C9).
4. The paid pilot runs on research-written dev briefs, never on the withheld set. The final-n rule fixes n.
5. After release qualification, the operator opens the archive; the custodian confirms the root hash and every
   tranche hash. The open record is dated.

## 6. Pace guidance: any final n is a prefix of one seeded order

### 6.1 What authors do

- Write in **batches of 15: 5 `track`, 5 `section`, 5 `region`.** Each batch is balanced, so stopping at any batch
  keeps the strata balanced.
- Target **65 briefs per scope kind** for the full design (195), or 44 per kind for 130. With the REV-14 allowance of
  about 23% exclusions (30 of 130), 65 per kind leaves about 50 included, the most n = 150 needs.
- Every brief stands alone. No brief refers to another, and none is "reserved" for a larger n.
- Authoring order does not matter. The order of use is drawn after sealing, from the master seed, so writing more
  briefs later never changes which briefs a smaller n uses beyond the prefix rule below.
- At 15-20 minutes per brief: a batch takes about 4-5 hours; 130 briefs about 33-43 hours; 195 about 49-65 hours
  (option 3 section 3 estimate).
- A replacement keeps the scope kind of the brief it replaces.

### 6.2 The seeded stratified order (computed after registration)

1. Strata: T (`track`), S (`section`), R (`region`). Within each stratum, sort the included briefs by `brief_sha256`
   (a fixed pre-order that does not depend on authoring order).
2. Permute each stratum with the registered generator from the master seed (streams `order/T`, `order/S`,
   `order/R`).
3. Fill blocks of 10. Block b (0-based) takes 3 briefs from each stratum, plus one more from stratum T, S or R for
   b mod 3 = 0, 1 or 2. Within a block the order is permuted from the master seed (stream `order/block/<b>`). This is
   the REV-14 block of 10, stratified in about equal thirds.
4. The study's briefs are the first n of this order, n a multiple of 10:
   - n = 60: 20 T, 20 S, 20 R;
   - n = 100: 34 T, 33 S, 33 R;
   - n = 150: 50 T, 50 S, 50 R.
5. If a stratum runs out, the remaining blocks take its places from the other strata in the order T, S, R, and the
   report states it. The final-n rule is then capped at 10 × floor(included / 10).
6. Under option 3 the native family F1 uses the longest prefix the included set allows (at most 150); the paid
   family F2 uses the first n by the final-n rule. So F2's briefs are always a prefix of F1's. The replicate subset is
   drawn from F2's prefix by the seed.

### 6.3 Why this serves any size

The order exists before n is chosen and does not depend on any outcome. Taking a prefix is the same rule at 60, 100
or 150, so no brief is chosen by looking at it. Blocks keep every prefix balanced by scope kind to within one brief
per stratum.

### 6.4 Balance the custodian watches (counts only to research)

Per scope kind: written, sealed, included. Per genre: at most 15% of the set. Per author code: count (if one author
writes more than half, the report says so, and an author-level sensitivity analysis is pre-declared). Per metre and
mode: counts reported; no quota.

## 7. Open decisions

| Id | Decision | Recommendation | Who, by when |
|---|---|---|---|
| D1 | Base plan source: authors write MGL from the template (this file), or an engineering converter turns the structured fields into MGL | Authors write MGL by hand from the template; the custodian lints it. A converter needs a new row and would make every base plan look alike | Owner with O03, P05 |
| D2 | Do native arms B, C and A read the scope checks as parameters (PROGRAM, REGISTER, DENSITY, key, bars)? If yes, PROGRAM and RANGE pass by construction in B and C, which lowers B vs C discordance (the master 7.3 under-10% risk) | Decide at P06 with the A5 result; the brief does not change either way | Owner or P08, P06 |
| D3 | Open-ended scope, locks and check windows at the song end (1.6, 2.1), and the BARS rule in 2.2 | Adopt as one rule. The open end changes the canonical form of B6-B8 (the hash rule) and the check window of KEY, RANGE and DENSITY on a last-bar scope (2.1, amended 2026-12-09), so a check reads the whole edited span. The window and the hashed scope use the same `end`, so they are adopted or rejected together. MG-1102 and MG-1050 must agree before S-7 pins fixtures | Research ruling to confirm at P04/P06 |
| D4 | REV-14 4.2 says each check must fail on the base; section 6 rule 4 says at least one must fail | Keep "at least one" (rule 4), with the by-construction requirement of 2.2. Fix the 4.2 wording at P06 | P06 |
| D5 | O11: chord-only stratum | No chord stratum: there is no chord oracle (S11-15) and no chord check, so a chord edit could not be scored | Owner, P03 |
| D6 | `track` scopes have no continuity window. If A5 picks the continuity primary (candidate 2), a third of the set drops out of it | Keep equal thirds unless A5 picks continuity; then shift to 2/5 `section`, 2/5 `region`, 1/5 `track` before the first tranche is sealed | Owner, at O11 with A5 |
| D7 | O10: custodian access to RC1 holdout prompts | Allow (the custodian is outside engineering and research and reports counts only) | Owner, P05 |
| D8 | O03: authors and custodian; whether the owner may be custodian | Not decided here | Owner, P05 |
| D9 | Home of the audit tool (C++ command or kit operation) | A small `mg_evidence` command, Qt-free, with OA-1..OA-7 and the motif pairs as goldens | Lead, new Round 8 row |
| D10 | Public corpora for M2 and the text measures, with licences | Name 1-2 public-domain melody sources at P05, or state the gap | Owner, P05 |
| D11 | Engineering confirms the export writes each MGL track name as the SMF track-name event (needed for S11-19) and that `REGISTER` bounds every engine note (needed for RANGE by construction) | Confirm at the MG-1059 and MG-1050 specify step | Engineering |
| D12 | Release of the briefs after the report | Owner decision at P06; not part of R14 | Owner |

## Change log

- 2026-12-09 (research ruling NS-15-1, rev15-artifact-manifest.md section N5; study400-exploratory-design.md rev c).
  Under the owner's "Exploratory, dev briefs" every brief is written by the research AI session, so the old
  attestation was false for them. No other field, rule or section changed.
  1. A15. Old allowed value: "`true` only if the author states: "I wrote this brief myself, by hand, without AI
     tools. It copies no song, melody, chord chart or text, and imitates no artist."" Example `true`. New: form AI
     (research-session authorship, also "names no real person or work") for every brief under the exploratory
     design; form H (the old text) for a human author only; the form is recorded beside each hash in the list-freeze
     commit. Dated note added under the table.
  2. Checklist item 1. Old: "I wrote this brief by hand, without AI tools, and it is original (A15)." New: the form
     AI statement, with form H for a human author.
  3. Checklist item 9. Old: "Every THEME melody is my own and is not a known tune, hook or riff." New: written for
     this brief by the author named in A15.
  Not changed here: the worked example's note in section 1.4 ("HOOK ... was written by hand for this file") and the
  volunteer and custodian wording elsewhere in this kit, which the exploratory design suspends (design rev c section
  2.1; READY R14 dropped).
