# dr-s22 missing and partly-done ideas

Slice: docs/lab/paper/sources.json (the paper's bibliography register, 54,492 lines), read directly at f91f77541, every line. Not outcome-bearing. Rows R-IDEA-42200..42253; dup-of marks against earlier inventory rows are not made here.

## Export
- R-IDEA-42241 (missing): lint notation before MusicXML export. Schema validation (MG-860) passes files with overfull bars or odd spellings; a musician only finds them in the notation program.
- R-IDEA-42242 (missing): LilyPond (and ABC) export. MusicXML is the only notation export; engraving users need LilyPond.
- R-IDEA-42243 (missing): dynamics from velocities in MusicXML. src/export/package.cpp:319-320 says velocities are dropped with no dynamics markings, so the score loses loud/soft.
- R-IDEA-42244 (missing): played MIDI to clean score. No quantize-and-voice step exists for a musician's own played take.
- R-IDEA-42247 (partly done): copy-check calibration. The screen ships (MG-669); its calibration run MG-770 is pending, so the musician gets a threshold without stated limits.

## Edit
- R-IDEA-42206 (partly done): show out-of-scope changes after an AI edit. Diffs and locks exist, but nothing flags changes outside the bars and tracks the musician asked about.
- R-IDEA-42213 (partly done): restyle the musician's own song in one step while keeping melody and form.

## Generate
- R-IDEA-42211 (partly done): per-bar density, polyphony and range targets inside bar-range regeneration.
- R-IDEA-42214 (partly done): a target closeness for variations (MG-1071 reports closeness but does not take a target).
- R-IDEA-42215 (missing): a chord-tone share (harmonicity) target for melodies.
- R-IDEA-42216 (partly done): chords for a melody the musician wrote (only thirds and reharmonization over existing chords exist).
- R-IDEA-42217 (missing): lyric-aware melody placement (syllables and stress).
- R-IDEA-42220 (partly done): a repetition target per section; repetition is measured, not steered.
- R-IDEA-42224 (partly done): drums that take the bass as rhythm context, plus a kick-bass alignment check.
- R-IDEA-42226 (partly done): valence/arousal mapped to mode, tempo, register and density; today mood is free text for the AI only.
- R-IDEA-42236 (partly done): a clip shelf feeding the arrangement plan.
- R-IDEA-42239 (partly done): planned motif recall across album tracks (the duplicate guard already exempts intended reuse, MG-746).

## Hear
- R-IDEA-42225 (missing): warn when two parts share register and rhythm long enough to fuse or mask each other.
- R-IDEA-42235 (missing): live accompaniment that follows the player; the studio only generates offline.

## Research questions (no product change until measured)
- R-IDEA-42205 (missing): review the seven unreviewed or uncached music-editing works before citing them for edit claims.
- R-IDEA-42230 (missing): revise vs resample after a failed check.
- R-IDEA-42231 (missing): draft freely then convert to MGL vs direct MGL.
- R-IDEA-42232 (missing): split long briefs into stages.
- R-IDEA-42252 (missing): measure whether the 20 role texts help.

## Research register tooling
- R-IDEA-42200 (missing): duplicate-work check; ten duplicate pairs found by reading (RP-174 covers a different register).
- R-IDEA-42201 (missing): field lint (venue_type, author format, empty authors/year, work_key scheme, DOI case, directness enum).
- R-IDEA-42202 (partly done): access/cache consistency rules beyond MG-663's hash check.
- R-IDEA-42203 (missing): compared systems with no claim use and a repository experiment stored as literature.
- R-IDEA-42204 (missing): rebuild the resolution cache with one entry per work in one pass.
