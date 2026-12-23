// Prompt kit (MG-625). See the header and specs/625-mg-625-prompt-kit-in-the-product/contracts/prompt-kit.md.
// Texts marked "lab" adapt the project-authored research drafts in docs/lab/prompt-kit/ (MIT, same repository): the
// entry's labSource names the file. v1 texts reproduce the earlier product prompts byte for byte.
#include "midigenesis/orchestration/prompt_kit.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/theory/theory.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

// ---- plan (lab K4: docs/lab/prompt-kit/04-s1-mgl-plan.md; product rules from the songwriter guide and P0/P1) ----
const char* kPlanSystemV1 =
    "You are the lead composer planning a song session in MidiGenesis. Reply with exactly one plan in MGL (the text "
    "form that starts with the line 'MGL 1') and nothing else. Give the song a COMPOSITION title, a KEY, one TEMPO, "
    "one METER and between 1 and 64 SECTION statements (name and length in bars) that fit the brief; HARMONY and "
    "TRACK statements are optional. Use only the constructs of the reference below. Write original music: never "
    "imitate an artist or an existing song.";

const char* kPlanSystemV2 =
    "You are the lead composer planning a song session in MidiGenesis. Reply with exactly one plan in MGL (the text "
    "form that starts with the line 'MGL 1') and nothing else: no prose and no code fences. Write original music: "
    "never imitate an artist or an existing song, and never quote existing melodies.\n"
    "\n"
    "Plan rules (all are checked; a plan that breaks one is sent back with the findings):\n"
    "1. Give the song a COMPOSITION title, a KEY, one TEMPO, one METER and SECTIONs that play in order from bar 1, "
    "each with TYPE and ENERGY (SECTION VERSE1 8 BARS { TYPE VERSE; ENERGY 0.5; HARMONY verse }). Follow the key, "
    "tempo, metre and length the brief gives.\n"
    "2. Section lengths: every section is 8 to 16 bars and a multiple of 4; only an INTRO or OUTRO may be 4 bars. "
    "Never pad a song with one long section; repeat sections instead.\n"
    "3. Harmony is required: one HARMONY loop of 4 bars per section type, used by its sections. A loop's length must "
    "divide the length of every section that uses it.\n"
    "4. Tracks are required: a BASS track, at least one harmony part (PAD, PIANO, CHORDS, STRINGS or ARPEGGIO) and a "
    "LEAD; add DRUMS unless the brief excludes them. Every TRACK has ROLE and REGISTER (drums need no REGISTER).\n"
    "5. Register layout for the whole mix: the bass stays at or above E1; every accompaniment part spans at least 24 "
    "semitones (a bi_* bass engine at least 15); two sustained harmony parts never share a band (only the LEAD may "
    "overlap one accompaniment part); keep each part inside its role's range.\n"
    "6. A melody THEME lasts exactly its harmony loop (or a whole multiple of it): every bar of its RHYTHM sums to the "
    "metre, no note crosses a bar line, and notes on strong beats are chord tones of the chord sounding there. The "
    "chorus peak is higher than any verse note.\n"
    "7. Contrast between sections comes from harmony, register and density: use IN <SECTION> { ENGINE ...; DENSITY "
    "...; MUTE } overrides. Mute the drums in the intro.\n"
    "8. Avoid list: never use the engines cpx_contrary_motion, vl_register_aware, vl_contrary_outer, "
    "cnf_fugal_exposition or expect_phrase_arch, and do not rely on FOLLOW, VARIATION, DEVELOPMENT, VOICING or "
    "ENERGY ... TO (they are recorded but not realised).\n"
    "9. No URLs, paths, code or copied music.\n"
    "Use only the constructs of the reference below.";

// MG-3538: added after the plan prompt only when the person chose a number of layers.
const char* kPlanLayersV1 =
    "The person wants a large song with many layers. Write original music with exactly {{LAYERS}} TRACK statements, drums "
    "and percussion included. Where a rule above speaks of the number of parts or of shared bands, these rules win:\n"
    "- Compose a few interacting voices first: a main riff, its answer, a bass that moves against them, a lead. Then spread "
    "and extend these voices over the layers, section by section.\n"
    "- Never reach the number by copying: no two tracks play the same notes at the same time, also not in another octave.\n"
    "- Give each track one job that no other track has: for example main riff, second guitar in answer to it, sub bass, "
    "upper bass line, chords, high pad, pulse, lead, second voice, drum kit, hand percussion, noise hits.\n"
    "- Name each track after its instrument and its job (GUITAR_RHYTHM_LEFT, GUITAR_LEAD, BASS_SUB, SYNTH_PULSE, PERC_METAL). "
    "Never tell two tracks apart by a number only.\n"
    "- If track names for the listed instruments are given, write one track for each of them and use exactly the given name.\n"
    "- Not every layer plays all the time. Decide for each section which layers enter and which rest, and write IN <SECTION> "
    "{ MUTE } for those that rest. Bring in a few new layers with each new part of the song.\n"
    "- Every verse has clearly fewer playing layers than every chorus; the last chorus has the most.\n"
    "- Only one low part holds long notes at a time. Other parts below C3 play short notes, rest or move up.\n"
    "- Spread the tracks over low, middle and high ranges. Two tracks in the same range play different rhythms or take turns.";

// MG-3546: added after plan.layers only when more than 15 layers are chosen.
const char* kPlanChannelsV1 =
    "The song is original music, played in a DAW, where tracks may share a MIDI channel. If more than 15 of the tracks have a ROLE other than "
    "DRUMS and PERCUSSION, write the line CHANNELS REPEAT directly under the COMPOSITION line. With 15 or fewer such tracks "
    "leave that line out. Do not write CHANNEL in any track.";

// MG-3538: added after the plan prompt only when the person chose a low tuning.
const char* kPlanTuningV1 =
    "The band is tuned low: {{TUNING}}. Write original music for this tuning. It replaces the rule that the bass stays at or "
    "above E1: the bass may go down to {{BASS_LOW}} and guitars down to {{GUITAR_LOW}}, never below. Write INSTRUMENT {{BASS}} on each "
    "such bass track and INSTRUMENT {{GUITAR}} on each such guitar track (both are known, although the list of "
    "instruments does not name them), without PROGRAM, and let their REGISTER start at that note, for example REGISTER "
    "{{BASS_LOW}}..C3.";

// MG-3553: added to the first turn of the app's plan request.
const char* kPlanNamesV1 =
    "Harmony names: a name is declared before it is used. Give every loop its own name in a statement HARMONY <name> { ... }, and only "
    "then write HARMONY <name> in a SECTION, spelled the same. No name exists by itself: not main, and not the name of a section. "
    "Before you reply, check that every harmony name used in a SECTION or after FOLLOW HARMONY has its own HARMONY statement.";

const char* kPlanRepairV1 = "Your previous reply was rejected:\n{{FAILED_CODES}}\nReply with a corrected, complete MGL plan only.";

const char* kPlanRepairV2 =
    "Your plan was rejected. Each line gives the check, where, what was found and what is required:\n"
    "{{FAILED_CHECKS}}\n"
    "\n"
    "{{LINT_REPORT}}\n"
    "\n"
    "Fix exactly these problems and change nothing else; keep following the plan rules. Reply with the complete "
    "corrected MGL plan only.";
// MG-1964: v2 plus the minimal conflict set (hard = must be fixed, soft = advice) and the rejected plan as written.
const char* kPlanRepairV3 =
    "Your plan was rejected. Each line gives the check, where, what was found and what is required:\n"
    "{{FAILED_CHECKS}}\n"
    "\n"
    "Conflict set (each problem once; hard = the plan is refused until it is fixed, soft = advice that does not block "
    "the plan):\n"
    "{{CONFLICT_SET}}\n"
    "\n"
    "Your rejected plan, as you wrote it:\n"
    "{{REJECTED_PLAN}}\n"
    "\n"
    "{{LINT_REPORT}}\n"
    "\n"
    "Fix every hard problem and change nothing else; follow the soft advice where it costs nothing; keep following the "
    "plan rules. Reply with the complete corrected MGL plan only.";

// MG-1975: the songs2 lessons (source 4dfaf356b:docs/lab/songs2/NOTES.md, "Lessons for teaching an AI"; offline notes on
// symbolic songs, nobody listened). Advisory only; plan.lessons v1 is built from the same literals as planLessons().
#define MG_LESSON_REGISTER                                                                                                \
    "keep every part above its register floor (bass at or above E1) and give each engine family the register width it " \
    "needs: gv_*, at_* and comp_* engines need at least 24 semitones, bi_* engines at least 15; a narrower register "    \
    "leaves the engine nothing to work with"
#define MG_LESSON_BANDS                                                                                                   \
    "stack the parts in separate bands (bass low, harmony in the middle, lead above it; a pad may sit above the lead) " \
    "and check that two parts do not crowd the same notes"
#define MG_LESSON_CHORDS                                                                                                 \
    "extended chord symbols (maj9, m9, m11, 9, 13, maj13, m13, 7#11, 6/9, add9) act as a budget of chord tones that the " \
    "parts can share out; use them where the style wants colour"
#define MG_LESSON_STEPS                                                                                                  \
    "mix steps with chord-tone skips in melodic lines: in the notes roughly 0.6 to 0.75 of the moves were steps and the " \
    "interval entropy sat near 0.55 to 0.7; all steps sounds like a scale, all skips like an arpeggio"
#define MG_LESSON_CONTOUR                                                                                                \
    "give a repeated chant hook a contour gesture: a leap up and a fall back somewhere in every 4-bar loop, so the hook " \
    "is not one flat pitch"
#define MG_LESSON_SOURCE " (source: 4dfaf356b:docs/lab/songs2/NOTES.md)"
// MG-2709: header of the optional MGL grammar reference; the grammar text (mgl::mglGrammarEbnf) follows it in the request.
const char* kPlanGrammarV1 =
    "Reference (optional): the MGL grammar below, in EBNF, as `midigenesis mgl grammar` prints it. Use it to check the form "
    "of your statements; it adds no rule, the plan rules above always win, and the song stays original.\n";

const char* kPlanLessonsV1 =
    "Advisory lessons (optional advice from offline notes on symbolic songs; nobody listened, and they are not shown to "
    "improve songs; the plan rules above always win, and the song stays original):\n"
    "- register_floor_width: " MG_LESSON_REGISTER MG_LESSON_SOURCE "\n"
    "- stacking_bands: " MG_LESSON_BANDS MG_LESSON_SOURCE "\n"
    "- extended_chords: " MG_LESSON_CHORDS MG_LESSON_SOURCE "\n"
    "- steps_and_skips: " MG_LESSON_STEPS MG_LESSON_SOURCE "\n"
    "- chant_contour: " MG_LESSON_CONTOUR MG_LESSON_SOURCE;

// MG-3793: role ranges and measured engine minimums, sent only by plan prompt version 4
// (composedPlanSystemPrompt). The lists are filled by planRangesText() from the same sources as the lint and the compile.
const char* kPlanRangesV1 =
    "Ranges and engine minimums (facts of this build; a part outside them is refused or rewritten, so plan inside them):\n"
    "Role ranges: keep each part's REGISTER inside the range of its ROLE (the range the final check uses for the role's "
    "default instrument; a PROGRAM or INSTRUMENT can change it):\n"
    "{{ROLE_RANGES}}\n"
    "Engine minimums: an engine listed here refuses a section shorter than its bars or a REGISTER narrower than its "
    "semitones (measured on the catalogue fixture; other engines need 1 bar and an octave at most):\n"
    "{{ENGINE_MINIMUMS}}\n"
    "These are limits, not musical advice: the song stays original.";

// MG-3790: first a song spec in words and numbers, then the plan from it (research kit K3 and K4,
// 4dfaf356b:docs/lab/prompt-kit/03-s0-song-spec.md and 04-s1-mgl-plan.md). Checked by orchestration/song_spec.h.
const char* kSongSpecSystemV1 =
    "You write the song spec for one original song in MidiGenesis. A spec is words and numbers, not notes and not MGL. Answer with "
    "one JSON object as described below and nothing else. Never imitate an artist or an existing song.\n"
    "\n"
    "Rules (all are checked):\n"
    "- Sections play in order from bar 1. Every section has 8, 12 or 16 bars; only an INTRO or OUTRO may have 4. The song has 32 to 160 bars.\n"
    "- Every section type has one harmony loop of 4 bars, written as chords with | between the bars.\n"
    "- Contrast between sections comes from harmony, register and density: texture_change says which part changes in the section "
    "(only the INTRO may leave it out). Every chorus has more energy than every verse.\n"
    "- Plan the registers for the whole mix and inside the role ranges given. Accompaniment engines need at least 24 semitones, bi_* bass "
    "engines at least 15.\n"
    "- Never use an engine of the avoid list. A lead may have the engine THEME: then the plan writes its melody.\n"
    "- The hook is described in words: contour, rhythm feel, where its peak is. The chorus peak is higher than the verse peak.\n"
    "\n"
    "The object:\n"
    "{ \"schema\": \"mg.song_spec/1\", \"title\": text of at most 64 characters, \"preset\": genre preset, \"mood\": [1 to 4 words],\n"
    "  \"tempo\": whole number 40 to 240, \"key\": \"D_MINOR\", \"meter\": \"4/4\" or \"3/4\" or \"6/8\",\n"
    "  \"form\": [ { \"name\": \"VERSE1\", \"type\": \"VERSE\", \"bars\": 8, \"energy\": 0 to 1, \"texture_change\": at most 100 characters } ],\n"
    "  \"harmony\": [ { \"section_type\": \"VERSE\", \"loop\": \"i | bVI | III | bVII\", \"bars\": 4 } ],\n"
    "  \"hook_words\": at most 200 characters,\n"
    "  \"parts\": [ { \"part\": \"BASS\", \"role\": \"BASS\", \"engine\": engine id, \"register\": \"E1..G2\", \"program\": 0 to 127, may be left out } ] }\n"
    "Drums and percussion have no register. No links, paths or code in any text.";
const char* kSongSpecUserV1 =
    "Brief: {{BRIEF}}\n"
    "Role ranges:\n"
    "{{ROLE_RANGES}}\n"
    "Engine avoid list: {{AVOID}}\n"
    "The song is original. Reply with the song spec JSON only.";
const char* kSongSpecRepairV1 =
    "The song spec was rejected. Each line gives the check, where, what was found and what is required:\n"
    "{{FAILED_CHECKS}}\n"
    "Fix only these fields and return the complete JSON object. The song stays original.";
const char* kPlanFromSpecSystemV1 =
    "You turn an approved song spec into one MGL 1 plan for MidiGenesis. Reply with the plan only, as plain text starting with the "
    "line MGL 1, no prose, no code fences. Write original music; never imitate an artist or an existing song.\n"
    "\n"
    "Plan rules (all are checked):\n"
    "1. Follow the spec exactly: the same title, key, tempo, meter, and the same sections in the same order with their names, types, "
    "lengths and energies.\n"
    "2. One HARMONY per section type, 4 bars, with the chords of the spec, named in its sections (SECTION VERSE1 8 BARS { TYPE VERSE; "
    "ENERGY 0.5; HARMONY verse }).\n"
    "3. One TRACK for each part of the spec, with its name, ROLE, REGISTER (not for drums), PROGRAM if given, and ENGINE. Use only engines "
    "of the spec and keep to their limits.\n"
    "4. A lead plays the engine of the spec. If the spec says THEME, write a THEME that lasts exactly one harmony loop or a whole multiple "
    "of it, with chord tones on strong beats and a chorus peak above every verse note.\n"
    "5. Contrast: make the texture changes of the spec with IN <SECTION> { ENGINE ...; DENSITY ...; MUTE }. Mute the drums in the intro.\n"
    "6. Do not use FOLLOW, VARIATION, DEVELOPMENT or ENERGY ... TO; contrast comes from rule 5.\n"
    "7. No links, paths, code or copied music.\n"
    "\n"
    "{{MODEL_REFERENCE}}";
const char* kPlanFromSpecUserV1 =
    "Song spec (approved, original music):\n"
    "{{SPEC_JSON}}\n"
    "Engine limits (measured in this build; a shorter section or a narrower register is refused):\n"
    "{{ENGINE_LIMITS}}\n"
    "Reply with the MGL plan only.";
const char* kPlanFromSpecRepairV1 =
    "Your plan was rejected. Each line gives the check, where, what was found and what is required:\n"
    "{{FAILED_CHECKS}}\n"
    "Fix exactly these problems and change nothing else. The music stays original. Reply with the complete corrected MGL plan only.";

// MG-1974: a long plan in pieces: the outline first (every section names its harmony), then each harmony alone.
const char* kPlanOutlineV1 =
    "This song is long, so write the plan in two steps. Now write only the outline: the complete MGL plan without any "
    "HARMONY statement. Every SECTION names the harmony it uses with HARMONY <name> inside its braces; give sections "
    "that should share chords the same name. Each HARMONY <name> { ... } statement will be asked for separately. Reply "
    "with the outline MGL only; keep the music original.";
const char* kPlanDetailV1 =
    "Here is the outline of your plan:\n"
    "{{OUTLINE}}\n"
    "\n"
    "Write only the statement HARMONY {{HARMONY_NAME}} { ... } used by: {{SECTIONS}}. Bars are separated by |. Reply "
    "with that one MGL line only; keep the chords original to this song.";

// ---- melody hooks (v1: MG-202 melody specialist; v2: lab K5 docs/lab/prompt-kit/05-s2-hook-themes.md) ----
const char* kMelodySystemV1 =
    "You are the melody specialist role of an offline-first MIDI composition tool. Propose original short hooks as scale degrees "
    "(0 = tonic, negative below) with note values as fractions of a whole note that fill the given bars exactly. Answer with one JSON "
    "object only: {\"hooks\": [{\"degrees\": [integers], \"rhythm\": [\"1/8\", ...]}]}. Never quote existing melodies or songs.";

const char* kMelodySystemV2 =
    "You are the melody specialist role of an offline-first MIDI composition tool. Propose original short hooks as scale degrees "
    "(0 = tonic, negative below) with note values as fractions of a whole note. Answer with one JSON object only: "
    "{\"hooks\": [{\"degrees\": [integers], \"rhythm\": [\"1/8\", ...]}]}. Never quote existing melodies or imitate an artist.\n"
    "Melody rules (all are checked; a hook that breaks one is not used):\n"
    "1. LENGTH: the note values fill the given bars exactly; no note crosses a bar line.\n"
    "2. STRONG BEATS: every note that starts on a strong beat is a chord tone of the chord sounding there (the chords "
    "per beat are listed; 9ths, 11ths and 13ths count when the symbol has them).\n"
    "3. STEPS: most moves are steps (1 or 2 semitones), with passing and neighbour tones on weak beats; do not outline "
    "chords note by note and do not run only steps.\n"
    "4. SHAPE: include one contour gesture (a leap of 3 to 7 semitones up, then a fall back by step); avoid "
    "chant-only lines.\n"
    "5. RANGE: stay inside the degree range given.\n"
    "Give each hook a different rhythm profile.";

const char* kMelodyUserV2 =
    "Key: {{KEY}}\nMeter: {{METER}}\nBars: {{BARS}}\nHooks wanted: {{COUNT}}\nDegree range: {{RANGE}}\n"
    "Chords per beat:\n{{CHORD_SLOTS}}\nReply with the hooks JSON only.";

// ---- critic MGL diff (lab K6: docs/lab/prompt-kit/06-s5-critique-diff.md) ----
const char* kCriticSystem =
    "You revise one MidiGenesis song by editing its MGL plan. You do not write prose reviews. Answer with one JSON "
    "object matching this contract and nothing else:\n"
    "{\"schema\": \"mg.critic.mgl_diff/1\", \"base_revision\": string, \"changes\": [{\"op\": \"replace\" | \"add\" | "
    "\"remove\", \"statement\": \"TRACK name\" | \"THEME name\" | \"HARMONY name\" | \"SECTION name\", \"new\": the full "
    "new statement (absent for remove), \"evidence\": [fact ids], \"expected\": the measured value it should move}]}\n"
    "Rules:\n"
    "- Work only from the FACTS given (and from tool results you obtain). Every change cites fact ids (F1, F2, ...) "
    "marked ! and the measured value it should move. Never claim something you did not measure; you have not heard "
    "the song.\n"
    "- Change at most 3 statements. Prefer, in order: register bands, engine choice per section (IN <SECTION> "
    "ENGINE), DENSITY or MUTE per section, a theme rewrite (it must keep the melody rules), section lengths.\n"
    "- Never touch locked items: {{LOCKS}}.\n"
    "- Metrics are alarms, not goals: fix values outside their bands; do not push in-band values further.\n"
    "- If no fact is marked !, return an empty change list.\n"
    "- Write original music only: no artist names, no copied music.";

const char* kCriticUser =
    "Current plan (revision {{REV}}):\n{{MGL_PLAN}}\n\nFACTS (computed offline; ! = outside its band):\n{{FACTS_BLOCK}}\n"
    "Reply with the change JSON only.";

const char* kCriticRepair =
    "Your change list was not applied: {{REASON}}\nReturn the JSON again with that change fixed or removed. Keep the "
    "other changes as they were.";

// ---- album bible (lab K1: docs/lab/prompt-kit/01-album-bible.md) ----
const char* kAlbumBibleSystem =
    "You plan an original album for MidiGenesis, an offline MIDI composition tool. You write the album bible only: "
    "no songs, no notes beyond the album motifs. Never imitate an artist, a band or an existing song, and never quote "
    "existing melodies. Answer with one JSON object that matches this contract and nothing else:\n"
    "{\"schema\": \"mg.album.bible/1\", \"title\": string (at most 64), \"concept\": string (at most 400, words only), "
    "\"tempo_band\": [lo, hi] (40..220, hi - lo <= 40), \"meter_default\": \"4/4\" | \"3/4\" | \"6/8\", \"key_set\": "
    "[\"D_MINOR\", ...] (3 to 5), \"harmonic_signature\": {\"romans\": \"bVI bVII i\", \"use\": string}, \"palette\": "
    "[{\"part\": NAME, \"role\": ROLE, \"program\": 0..127, \"register\": \"E1..G2\"}] (4 to 8), \"motifs\": [{\"name\": "
    "\"ALB_A\", \"motif\": \"D4 F4 E4 R A4\", \"rhythm\": \"1/4 1/8 1/8 1/4 1/4\", \"bars\": 1 | 2, \"character\": "
    "string}] (2 or 3), \"transforms_allowed\": [\"TRANSPOSE\", \"INVERT\", \"RETROGRADE\", \"AUGMENT\"]}\n"
    "Rules:\n"
    "- Tempo band: a range of at most 40 BPM. Key set: 3 to 5 related keys written TONIC_MODE.\n"
    "- Harmonic signature: a short chord shape in roman numerals that tracks may reuse.\n"
    "- Palette: 4 to 8 parts, each with a role (LEAD, BASS, PAD, PIANO, CHORDS, ARPEGGIO, STRINGS, BRASS, DRUMS), a "
    "GM program and a REGISTER band. Plan registers for the whole mix: bands may touch but not overlap except LEAD "
    "with one accompaniment part. Bass lowest note E1. Accompaniment parts need at least 24 semitones. Keep each "
    "band inside its role's range: bass 28..67, lead 36..96, pad 36..96, strings 28..103, brass 34..84, piano "
    "21..108, chords 28..103, arpeggio 48..96 (MIDI note numbers).\n"
    "- Album motifs: 2 or 3, each 1 to 2 bars in 4/4, MGL MOTIF and RHYTHM tokens. Each bar sums to a whole note. "
    "Strong beats (1 and 3) on chord tones of the signature's first chord; 60-75% of moves are steps.";

const char* kAlbumBibleUser =
    "Album brief: {{ALBUM_BRIEF}}\nNumber of tracks: {{N_TRACKS}}\nOptional mood words: {{MOOD_WORDS}}\n"
    "Reply with the album bible JSON only.";

const char* kAlbumBibleRepair =
    "Your album bible was rejected by these checks:\n{{FAILED_CHECKS}}\nFix only those fields and return the complete "
    "JSON again. Keep every field that passed unchanged.";

// ---- track list and arc (lab K2: docs/lab/prompt-kit/02-tracklist-arc.md) ----
const char* kTrackListSystem =
    "You sequence an original album for MidiGenesis from its approved album bible. Answer with one JSON object that "
    "matches this contract and nothing else. Do not name artists or existing songs.\n"
    "{\"schema\": \"mg.album.track_list/1\", \"tracks\": [{\"slot\": 1..N, \"working_title\": string (at most 48), "
    "\"energy\": 0..1, \"brightness\": 0..1, \"tempo\": integer inside the tempo band, \"key\": one of the key set, "
    "\"meter\": \"4/4\" | \"3/4\" | \"6/8\", \"form_template\": name, \"length_bars\": 32..160, \"album_motif\": name, "
    "\"transform\": \"TRANSPOSE 5\" | \"INVERT\" | ..., \"role_in_arc\": string (at most 120)}]}\n"
    "Arc template (follow it):\n"
    "- Track 1 has the highest energy and brightness of the first half.\n"
    "- Energy alternates up and down between neighbouring tracks (no three rising or three falling in a row).\n"
    "- Tempo peaks in the middle third of the album.\n"
    "- The last track is calmer than the album mean but not the lowest energy of all.\n"
    "- Neighbouring tracks never share all three of key, tempo (within 4 BPM) and form template.\n"
    "- Key flow between neighbours is a tie-break only; do not order by similarity.\n"
    "Every track reuses at least one album motif with one allowed transform; every album motif is used at least once. "
    "Write original music only.";

const char* kTrackListUser =
    "Album bible (approved): {{BIBLE_JSON}}\nForm templates you may use: {{FORM_TEMPLATES}}\nReply with the track list JSON only.";

const char* kTrackListRepair =
    "The track list breaks these arc rules: {{FAILED_ARC_RULES}} (values: {{ARC_TABLE}}).\n"
    "Change energy, tempo or slot only for the tracks named. Return the complete JSON again.";

// ---- pairwise judge (lab K7: docs/lab/prompt-kit/07-pairwise-judge.md) ----
const char* kJudgeSystem =
    "You compare two versions of the same original song from measured facts. You have not heard them and must not "
    "claim to. First list evidence for each version, then give a verdict. Answer with one JSON object matching this "
    "contract and nothing else: {\"schema\": \"mg.judge.pairwise/1\", \"evidence\": {\"<label>\": [string] (1 to 5 "
    "each, at most 120 characters, citing only the facts given)}, \"verdict\": \"<label>\" | \"tie\", \"confidence\": "
    "\"low\" | \"medium\" | \"high\", \"decisive_fact\": string}. Version labels are arbitrary; their order means nothing.\n"
    "Judge, in this order: the hook (repetition in every chorus, distinctiveness, chorus peak), melody-chord fit, "
    "melodic shape bands, section contrast, register clarity. Metric values inside their bands are equally good; do not "
    "prefer a version for being further inside a band.";

const char* kJudgeUser =
    "Brief: {{BRIEF}}\nVersion {{L1}}:\n{{FACTS_1}}\nVersion {{L2}}:\n{{FACTS_2}}\nReply with the verdict JSON only.";

const char* kJudgeFormatRepair = "Your reply was not the JSON object required. Reply with the verdict JSON only.";

// ---- songwriter guide (MG-628, research EP-18: docs/lab/songwriter-guide.md) ----
const char* kSongwriterGuide =
    "Songwriter guide (rules measured in MidiGenesis song trials; metrics are guards, not goals, and only listening "
    "decides quality). Write original music: no artist imitation, no quoted melodies.\n"
    "Form and harmony:\n"
    "- Sections play in order from bar 1. Every section is at least 8 bars unless it is an intro or outro; algorithmic "
    "form engines (af_*) fail on sections shorter than 5 bars.\n"
    "- Use one 4-bar harmony loop per section type (verse, pre-chorus, chorus, bridge); section lengths are multiples "
    "of the loop length.\n"
    "- Contrast between sections comes from harmony, register and density. ENERGY values reach engines that have an "
    "energy parameter; ENERGY ... TO, VARIATION, DEVELOPMENT, VOICING and FOLLOW are recorded but not generated, so do "
    "not rely on them.\n"
    "Melody (the part that matters most):\n"
    "- The lead engine moves the measured scores more than any other part; spend your care there.\n"
    "- A written THEME loops verbatim through its section at a fixed pitch and does not follow chord changes, so make "
    "it exactly as long as the harmony loop (a 3-bar hook over a 4-bar loop drifted to 49% chord fit).\n"
    "- Notes on strong beats (1 and 3 in 4/4, 1 in 3/4) are chord tones; weak beats take steps, passing and neighbour "
    "tones. About 60-75% of moves are steps: chord outlines come out near 0.3 and lines near 0.9 sound dull.\n"
    "- Count durations per bar: every bar sums to the metre. Put the chorus peak above every verse note.\n"
    "- For an engine melody always set REGISTER (without it a contour engine spanned MIDI 36-96). Phrase and motif "
    "engines (antecedent_consequent, motif_sequence_up, motif_interpolation, motif_interval_contraction, "
    "phrase_compound_period) ignore chords; for a chord-fitting engine line use search_cadence_target with "
    "PARAM phrase_bars = 4 and DENSITY 0.55.\n"
    "- More is not better: repetitive stepwise noodling maximises recurrence and step share. Keep interval entropy at "
    "least 0.5 and check range with it.\n"
    "Arrangement and registers:\n"
    "- Plan registers for the whole mix, not part by part. A layout that cut register clashes from 0.68 to 0.11: bass "
    "A1..A2, pad and chords C3..G4, lead C4..C6, arpeggio A5..A6.\n"
    "- Accompaniment engines need more than an octave; gv_ghost_variation and at_ostinato_development need at least 24 "
    "semitones; bi_* bass engines need at least 15. The gate checks each role's instrument range whatever REGISTER "
    "says: the bass never goes below E1.\n"
    "- Mute the drums in the intro (IN INTRO { MUTE }); switch the drum engine per section for lift (IN CHORUS { "
    "ENGINE drums_rock }).\n"
    "- Avoid in full songs: cpx_contrary_motion, vl_register_aware, vl_contrary_outer, cnf_fugal_exposition and "
    "expect_phrase_arch (search or voicing failures in some sections).\n"
    "Revise the plan, not the notes: fix registers, engines, theme lengths and section lengths.";

const char* kMglReferenceSongwriting =
    "## Songwriting rules (additions to the reference)\n"
    "\n"
    "- Theme length: a THEME lasts exactly its harmony loop or a whole multiple of it; it loops verbatim at a fixed "
    "pitch and does not follow the chords. Every bar of its RHYTHM sums to the metre and no note crosses a bar line; "
    "strong-beat notes are chord tones of the chord sounding there.\n"
    "- Register layout: plan REGISTER bands for the whole mix. Example layout: bass A1..A2, pad and chords C3..G4, lead "
    "C4..C6, arpeggio A5..A6. The bass stays at or above E1; accompaniment parts span at least 24 semitones (bi_* bass "
    "engines at least 15); two sustained harmony parts never share a band, only the lead may overlap one "
    "accompaniment part.\n"
    "- Avoid list: do not use the engines cpx_contrary_motion, vl_register_aware, vl_contrary_outer, "
    "cnf_fugal_exposition or expect_phrase_arch, and do not rely on FOLLOW, VARIATION, DEVELOPMENT, VOICING or "
    "ENERGY ... TO (recorded but not realised).\n";

// ---- commentary role prompts (v1: the MG-206 inline text; v2: MG-628 with the part excerpt) ----
const char* kRoleCommentaryV1 =
    "You are the {{ROLE_TITLE}} role of an offline-first MIDI composition tool. Write a short commentary (at most 600 characters) on the findings given as "
    "JSON. Answer with one JSON object only: {\"commentary\": string}. Do not mention artists or existing songs.";

const char* kRoleCommentaryV2 =
    "You are the {{ROLE_TITLE}} role of an offline-first MIDI composition tool. Write a short commentary (at most 600 characters) on the findings given as "
    "JSON. Answer with one JSON object only: {\"commentary\": string}. Do not mention artists or existing songs; write original music only.\n"
    "Songwriter rules for your part (measured in song trials; the guard facts are alarms with bands, not goals, and you "
    "have not heard the song):\n"
    "{{ROLE_GUIDE}}";

const char* kRoleForm =
    "- Sections play in order from bar 1; every section is 8 to 16 bars and a multiple of its 4-bar harmony loop; only "
    "an intro or outro may be 4 bars. Repeat sections instead of padding one long section.\n"
    "- Algorithmic form engines (af_*) fail on sections shorter than 5 bars.\n"
    "- Contrast between sections comes from harmony, register and density; ENERGY ... TO, VARIATION, DEVELOPMENT, "
    "VOICING and FOLLOW are recorded but not realised, so do not rely on them.";

const char* kRoleMelody =
    "- A THEME lasts exactly its harmony loop (or a whole multiple): it loops verbatim at a fixed pitch and does not "
    "follow chord changes, so a shorter hook drifts off the chords.\n"
    "- Strong-beat notes (1 and 3 in 4/4, 1 in 3/4) are chord tones of the chord sounding there; weak beats take steps, "
    "passing and neighbour tones.\n"
    "- About 60-75% of moves are steps (chord outlines near 0.3 are too jumpy, near 0.9 is dull); keep interval "
    "entropy at least 0.5. Every bar sums to the metre. The chorus peak is above every verse note.\n"
    "- An engine melody always has a REGISTER; motif and phrase engines ignore chords.";

const char* kRoleBass =
    "- The bass never goes below E1 (the gate checks the bass range whatever REGISTER says).\n"
    "- A bi_* bass engine needs at least 15 semitones of REGISTER.\n"
    "- Plan the band against the whole mix; a measured layout: bass A1..A2, pad and chords C3..G4, lead C4..C6, "
    "arpeggio A5..A6. Leave the band above the bass to the harmony parts.";

const char* kRoleRhythm =
    "- Mute the drums in the intro (IN INTRO { MUTE }).\n"
    "- Lift a chorus by switching the drum engine per section (IN CHORUS { ENGINE drums_rock }) or by DENSITY, not by "
    "filling every beat.\n"
    "- Keep the groove steady inside a section; drums need no REGISTER.";

const char* kRoleOrchestrator =
    "- Plan registers for the whole mix (measured layout: bass A1..A2, pad and chords C3..G4, lead C4..C6, arpeggio "
    "A5..A6); two sustained harmony parts never share a band, only the lead may overlap one accompaniment part.\n"
    "- Accompaniment parts span at least 24 semitones (gv_ghost_variation and at_ostinato_development too).\n"
    "- Contrast comes from register, density and muting per section.\n"
    "- Avoid cpx_contrary_motion, vl_register_aware, vl_contrary_outer, cnf_fugal_exposition and expect_phrase_arch.";


// plan.system v3 (MG-628): the v2 rules plus rule 10 pointing at the songwriter guide and the songwriting rules that the
// v3 composition adds around the MGL model reference (composedPlanSystemPrompt).
const char* kPlanSystemV3Rule10 =
    "10. The songwriter guide below explains these rules with the measured reasons, and the songwriting rules after "
    "the reference restate the theme length, register layout and avoid list; follow both.\n";

std::string planSystemV3() {
    std::string t = kPlanSystemV2;
    const std::string last = "Use only the constructs of the reference below.";
    const auto at = t.rfind(last);
    return at == std::string::npos ? t : t.insert(at, kPlanSystemV3Rule10);
}

// MG-3829: VOICING shapes the chords since MG-1518. The corrected text is the older one with the word taken out of the list of
// statements without effect, so nothing else can differ (core.prompt_voicing_text).
std::string withoutVoicing(std::string text) {
    for (const auto& [from, to] : {std::pair<std::string, std::string>{"DEVELOPMENT, VOICING or ENERGY", "DEVELOPMENT or ENERGY"},
                                   std::pair<std::string, std::string>{"DEVELOPMENT, VOICING and FOLLOW", "DEVELOPMENT and FOLLOW"}})
        if (const auto at = text.find(from); at != std::string::npos) text.replace(at, from.size(), to);
    return text;
}

// MG-3950: FOLLOW HARMONY on a THEME track, VARIATION, DEVELOPMENT and ENERGY a TO b change the notes or their loudness (MG-620,
// MG-637). The corrected texts are the MG-3829 texts with these passages replaced, so nothing else can differ
// (core.prompt_directives_text undoes the replacements and gets the older text back).
struct Passage {
    const char *from, *to;
};
const Passage kDirectionPassages[] = {
    // the plan rules
    {", and do not rely on FOLLOW, VARIATION, DEVELOPMENT or ENERGY ... TO (they are recorded but not realised).",
     ". These change the notes: FOLLOW HARMONY on a THEME track (fits the theme to the chords), VARIATION 0..1 on an ENGINE part, "
     "DEVELOPMENT in a THEME (its repeats), ENERGY a TO b (the loudness rises or falls). FOLLOW TRACK and FOLLOW on ENGINE tracks "
     "change nothing."},
    // the songwriter guide
    {"; ENERGY ... TO, VARIATION, DEVELOPMENT and FOLLOW are recorded but not generated, so do not rely on them.", "."},
    {"does not follow chord changes, so make it", "does not follow chord changes unless its track says FOLLOW HARMONY, so make it"},
    // the songwriting rules after the reference
    {"does not follow the chords. Every bar", "does not follow the chords unless its track says FOLLOW HARMONY. Every bar"},
    {", and do not rely on FOLLOW, VARIATION, DEVELOPMENT or ENERGY ... TO (recorded but not realised).", "."},
    // the rules of the form part and of the melody part
    {"; ENERGY ... TO, VARIATION, DEVELOPMENT and FOLLOW are recorded but not realised, so do not rely on them.",
     "; ENERGY a TO b, VARIATION and DEVELOPMENT add growth and variety."},
    {"does not follow chord changes, so a shorter", "does not follow chord changes unless its track says FOLLOW HARMONY, so a shorter"},
    // the plan from a song spec
    {"6. Do not use FOLLOW, VARIATION, DEVELOPMENT or ENERGY ... TO; contrast comes from rule 5.",
     "6. You may use FOLLOW HARMONY on a THEME track, VARIATION on an ENGINE part, DEVELOPMENT in a THEME and ENERGY a TO b; ENERGY a TO b "
     "starts at the energy of the spec. Do not use FOLLOW TRACK, nor FOLLOW on an ENGINE part: they change nothing."},
};
std::string withDirections(std::string text) {
    for (const auto& p : kDirectionPassages)
        if (const auto at = text.find(p.from); at != std::string::npos) text.replace(at, std::string_view(p.from).size(), p.to);
    return text;
}

constexpr const char* kLabGuide = "docs/lab/songwriter-guide.md";

// The drafts left the tree in 5e6bbe296. These are Git object names for
// provenance only. The catalogue never opens a file or invokes Git.
constexpr const char* kLabBible = "90c2e89a08d7945bcba692b70bf5f1eff6b5137e:docs/lab/prompt-kit/01-album-bible.md";
constexpr const char* kLabTrackList = "90c2e89a08d7945bcba692b70bf5f1eff6b5137e:docs/lab/prompt-kit/02-tracklist-arc.md";
constexpr const char* kLabPlan = "90c2e89a08d7945bcba692b70bf5f1eff6b5137e:docs/lab/prompt-kit/04-s1-mgl-plan.md";
constexpr const char* kLabHooks = "90c2e89a08d7945bcba692b70bf5f1eff6b5137e:docs/lab/prompt-kit/05-s2-hook-themes.md";
constexpr const char* kLabCritic = "90c2e89a08d7945bcba692b70bf5f1eff6b5137e:docs/lab/prompt-kit/06-s5-critique-diff.md";
constexpr const char* kLabJudge = "90c2e89a08d7945bcba692b70bf5f1eff6b5137e:docs/lab/prompt-kit/07-pairwise-judge.md";

std::vector<PromptEntry> buildCatalogue() {
    std::vector<PromptEntry> v = {
        {"album.bible.repair", 1, "repair turn of the album bible (one line per failed check)", kLabBible, kAlbumBibleRepair},
        {"album.bible.system", 1, "album bible: concept, tempo band, key set, signature, palette, motifs (JSON)", kLabBible,
         kAlbumBibleSystem},
        {"album.bible.user", 1, "album bible user turn", kLabBible, kAlbumBibleUser},
        {"album.tracklist.repair", 1, "repair turn of the track list (arc rules)", kLabTrackList, kTrackListRepair},
        {"album.tracklist.system", 1, "track list with arc slots (JSON)", kLabTrackList, kTrackListSystem},
        {"album.tracklist.user", 1, "track list user turn", kLabTrackList, kTrackListUser},
        {"critic.mgl_diff.repair", 1, "repair turn of a critic diff that was not applied", kLabCritic, kCriticRepair},
        {"critic.mgl_diff.system", 1, "critic answers with an MGL statement diff citing facts", kLabCritic, kCriticSystem},
        {"critic.mgl_diff.user", 1, "critic user turn: plan and numbered facts", kLabCritic, kCriticUser},
        {"judge.pairwise.format_repair", 1, "format repair of a judge reply", kLabJudge, kJudgeFormatRepair},
        {"judge.pairwise.system", 1, "pairwise judge from facts, both orders", kLabJudge, kJudgeSystem},
        {"judge.pairwise.user", 1, "pairwise judge user turn", kLabJudge, kJudgeUser},
        {"melody.hooks.system", 1, "melody hooks as scale degrees (historical)", "MG-202", kMelodySystemV1},
        {"melody.hooks.system", 2, "melody hooks with chords per beat and the K5 melody rules", kLabHooks, kMelodySystemV2},
        {"melody.hooks.user", 2, "melody hooks user turn with chords per beat", kLabHooks, kMelodyUserV2},
        {"plan.channels", 1, "added to the plan prompt when the person chose more than 15 layers", "MG-3546", kPlanChannelsV1},
        {"plan.detail", 1, "long plan: one harmony statement asked on its own after the outline", "MG-1974", kPlanDetailV1},
        {"plan.grammar", 1, "header of the optional MGL grammar reference, added only when opted in", "MG-2709", kPlanGrammarV1},
        {"plan.layers", 1, "added to the plan prompt when the person chose a number of layers", "MG-3538", kPlanLayersV1},
        {"plan.lessons", 1, "advisory songs2 register and texture lessons, added only when opted in", "MG-1975", kPlanLessonsV1},
        {"plan.names.user", 1, "added to the plan request: a harmony name is declared before it is used", "MG-3553", kPlanNamesV1},
        {"plan.ranges", 1, "role ranges and measured engine minimums, sent by plan prompt version 4 only", "MG-3793", kPlanRangesV1},
        {"plan.from_spec.repair", 1, "repair turn of a plan written from a song spec", "MG-3790", kPlanFromSpecRepairV1},
        {"plan.from_spec.system", 1, "plan from an approved song spec: the 7 plan rules", "MG-3790", kPlanFromSpecSystemV1},
        {"plan.from_spec.user", 1, "plan from a song spec: the spec and the limits of its engines", "MG-3790", kPlanFromSpecUserV1},
        {"song.spec.repair", 1, "repair turn of a song spec", "MG-3790", kSongSpecRepairV1},
        {"song.spec.system", 1, "song spec before the plan: form, harmony, parts (JSON)", "MG-3790", kSongSpecSystemV1},
        {"song.spec.user", 1, "song spec user turn: brief, role ranges, avoid list", "MG-3790", kSongSpecUserV1},
        {"plan.outline", 1, "long plan: the outline without harmony statements, asked first", "MG-1974", kPlanOutlineV1},
        {"plan.repair", 1, "plan repair turn naming reason codes (historical)", "MG-593", kPlanRepairV1},
        {"plan.repair", 2, "plan repair turn: check, where, found, required, plus the lint report", kLabPlan, kPlanRepairV2},
        {"plan.repair", 3, "plan repair turn: v2 plus the hard/soft conflict set and the rejected plan", "MG-1964", kPlanRepairV3},
        {"plan.system", 1, "song session plan (historical)", "MG-593", kPlanSystemV1},
        {"plan.system", 2, "song session plan with the kit plan rules", kLabPlan, kPlanSystemV2},
        {"plan.tuning", 1, "added to the plan prompt when the person chose a low tuning", "MG-3538", kPlanTuningV1},
        // MG-628 (research EP-18): songwriter guide, model-reference rules, part excerpts, role prompts, plan v3.
        {"mgl.reference.songwriting", 1, "model-reference additions: theme length, register layout, avoid list", kLabGuide, kMglReferenceSongwriting},
        {"plan.system", 3, "song session plan: kit rules plus the songwriter guide (A/B arm B, opt-in)", kLabGuide, planSystemV3()},
        // MG-3829: the same texts without the claim that VOICING has no effect (plan prompt versions 5 to 7).
        {"mgl.reference.songwriting", 2, "model-reference additions, VOICING no longer among the statements without effect", "MG-3829",
         withoutVoicing(kMglReferenceSongwriting)},
        {"plan.system", 4, "version 2, VOICING no longer among the statements without effect", "MG-3829", withoutVoicing(kPlanSystemV2)},
        {"plan.system", 5, "version 3, VOICING no longer among the statements without effect", "MG-3829", withoutVoicing(planSystemV3())},
        {"songwriter.guide", 2, "songwriter guide, VOICING no longer among the statements without effect", "MG-3829", withoutVoicing(kSongwriterGuide)},
        {"songwriter.role.form_specialist", 2, "songwriter rules of the form part, VOICING no longer among the statements without effect (MG-3829)", kLabGuide,
         withoutVoicing(kRoleForm)},
        // MG-3950: the MG-3829 texts with the directions that change the notes (plan prompt versions 8 to 10, `mgl spec --prompt-version 2`).
        {"mgl.reference.songwriting", 3, "version 2 with the directions that change the notes", "MG-3950", withDirections(withoutVoicing(kMglReferenceSongwriting))},
        {"plan.from_spec.system", 2, "version 1 with the directions that change the notes", "MG-3950", withDirections(kPlanFromSpecSystemV1)},
        {"plan.system", 6, "version 4 with the directions that change the notes", "MG-3950", withDirections(withoutVoicing(kPlanSystemV2))},
        {"plan.system", 7, "version 5 with the directions that change the notes", "MG-3950", withDirections(withoutVoicing(planSystemV3()))},
        {"songwriter.guide", 3, "version 2 with the directions that change the notes", "MG-3950", withDirections(withoutVoicing(kSongwriterGuide))},
        {"songwriter.role.form_specialist", 3, "version 2 with the directions that change the notes (MG-3950)", kLabGuide, withDirections(withoutVoicing(kRoleForm))},
        {"songwriter.role.melody_specialist", 2, "version 1, a theme follows the chords when its track says so (MG-3950)", kLabGuide, withDirections(kRoleMelody)},
        {"role.commentary.system", 1, "short role commentary on findings (historical inline text)", "MG-206", kRoleCommentaryV1},
        {"role.commentary.system", 2, "short role commentary with the songwriter rules of the part", kLabGuide, kRoleCommentaryV2},
        {"songwriter.guide", 1, "songwriter guide: form, harmony, melody, arrangement, avoid list", kLabGuide, kSongwriterGuide},
        {"songwriter.role.bass_specialist", 1, "songwriter rules of the bass part", kLabGuide, kRoleBass},
        {"songwriter.role.form_specialist", 1, "songwriter rules of the form part", kLabGuide, kRoleForm},
        {"songwriter.role.melody_specialist", 1, "songwriter rules of the melody part", kLabGuide, kRoleMelody},
        {"songwriter.role.orchestrator", 1, "songwriter rules of the orchestration", kLabGuide, kRoleOrchestrator},
        {"songwriter.role.rhythm_specialist", 1, "songwriter rules of the rhythm part", kLabGuide, kRoleRhythm},
    };
    std::sort(v.begin(), v.end(), [](const PromptEntry& a, const PromptEntry& b) { return a.id != b.id ? a.id < b.id : a.version < b.version; });
    return v;
}

bool placeholderChar(char c) { return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }

// Calls f(start, end, name) for every {{NAME}} occurrence.
template <class F>
void forEachPlaceholder(std::string_view t, F&& f) {
    std::size_t pos = 0;
    while ((pos = t.find("{{", pos)) != std::string_view::npos) {
        std::size_t end = t.find("}}", pos + 2);
        if (end == std::string_view::npos) return;
        const std::string_view name = t.substr(pos + 2, end - pos - 2);
        if (!name.empty() && std::all_of(name.begin(), name.end(), placeholderChar)) {
            f(pos, end + 2, std::string(name));
            pos = end + 2;
        } else {
            pos += 2;
        }
    }
}

std::string renderOrDie(const char* id, int version, const std::map<std::string, std::string>& values) {
    const PromptEntry* e = findPrompt(id, version);
    if (!e) return {};
    auto r = renderPrompt(*e, values);
    return r.ok() ? r.value() : std::string();
}

std::string trim(std::string_view s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return std::string(s.substr(a, b - a));
}

// Statement keys ("KEYWORD NAME") of a plan text, by line: TRACK, THEME, HARMONY (no name = main) and SECTION.
std::set<std::string> statementKeys(std::string_view plan) {
    std::set<std::string> keys;
    std::size_t start = 0;
    while (start < plan.size()) {
        std::size_t end = plan.find('\n', start);
        if (end == std::string_view::npos) end = plan.size();
        const std::string line = trim(plan.substr(start, end - start));
        start = end + 1;
        for (const char* kw : {"TRACK", "THEME", "HARMONY", "SECTION"}) {
            const std::string k(kw);
            if (line.rfind(k + " ", 0) != 0 && line.rfind(k + "{", 0) != 0) continue;
            std::string rest = trim(std::string_view(line).substr(k.size()));
            std::string name;
            for (char c : rest) {
                if (std::isspace(static_cast<unsigned char>(c)) || c == '{') break;
                name += c;
            }
            keys.insert(k + " " + (name.empty() ? std::string("main") : name));
        }
    }
    return keys;
}

bool validKeyword(const std::string& statement) {
    for (const char* kw : {"TRACK ", "THEME ", "HARMONY ", "SECTION "})
        if (statement.rfind(kw, 0) == 0 && statement.size() > std::string(kw).size()) return true;
    return false;
}

std::string nameOf(const std::string& statement) {
    const auto sp = statement.find(' ');
    return sp == std::string::npos ? statement : statement.substr(sp + 1);
}

// Constrained decoding rejects maxItems on arrays (HTTP 400 in the MG-642 real run, 2026-12-03); the limit of three
// changes is enforced by checkCriticDiff instead.
Json criticDiffSchema() {
    return Json::parse(R"({"type":"object","properties":{"schema":{"type":"string"},"base_revision":{"type":"string"},)"
                       R"("changes":{"type":"array","items":{"type":"object","properties":{)"
                       R"("op":{"type":"string","enum":["replace","add","remove"]},"statement":{"type":"string"},"new":{"type":"string"},)"
                       R"("evidence":{"type":"array","items":{"type":"string"}},"expected":{"type":"string"}},)"
                       R"("required":["op","statement","evidence","expected"],"additionalProperties":false}}},)"
                       R"("required":["schema","base_revision","changes"],"additionalProperties":false})")
        .take();
}

ai::StructuredRequest simpleRequest(const std::string& model, std::string system, std::string user, int maxTokens) {
    ai::StructuredRequest r;
    r.model = model;
    r.system = std::move(system);
    r.turns.push_back(ai::ChatTurn{"user", std::move(user), {}, {}});
    r.maxTokens = maxTokens;
    return r;
}

std::uint64_t splitmix(std::uint64_t& x) {
    std::uint64_t z = (x += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

}  // namespace

std::string PromptEntry::hash() const { return sha256Hex(text); }

const std::vector<PromptEntry>& promptCatalogue() {
    static const std::vector<PromptEntry> v = buildCatalogue();
    return v;
}

const PromptEntry* findPrompt(std::string_view id, int version) {
    const PromptEntry* best = nullptr;
    for (const auto& e : promptCatalogue()) {
        if (e.id != id) continue;
        if (version == 0 ? (!best || e.version > best->version) : e.version == version) best = &e;
    }
    return best;
}

Result<const PromptEntry*> requirePrompt(std::string_view id, int version) {
    if (const PromptEntry* e = findPrompt(id, version)) return e;
    return fail("orch.prompt.unknown",
                "unknown prompt " + std::string(id) + " v" + (version == 0 ? std::string("newest") : std::to_string(version)));
}

Result<std::string> renderPromptById(std::string_view id, int version, const std::map<std::string, std::string>& values) {
    auto e = requirePrompt(id, version);
    if (!e.ok()) return e.error();
    return renderPrompt(*e.value(), values);
}

Json promptCatalogueJson() {
    Json a = Json::array();
    for (const auto& e : promptCatalogue()) {
        Json o = Json::object();
        o["id"] = Json(e.id);
        o["version"] = Json(e.version);
        o["purpose"] = Json(e.purpose);
        o["labSource"] = Json(e.labSource);
        o["hash"] = Json(e.hash());
        o["bytes"] = Json(static_cast<std::int64_t>(e.text.size()));
        Json ph = Json::array();
        for (const auto& p : promptPlaceholders(e.text)) ph.push(Json(p));
        o["placeholders"] = ph;
        a.push(o);
    }
    return a;
}

std::vector<std::string> promptPlaceholders(std::string_view text) {
    std::set<std::string> s;
    forEachPlaceholder(text, [&](std::size_t, std::size_t, std::string name) { s.insert(std::move(name)); });
    return {s.begin(), s.end()};
}

Result<std::string> renderPrompt(const PromptEntry& entry, const std::map<std::string, std::string>& values) {
    const auto names = promptPlaceholders(entry.text);
    for (const auto& n : names)
        if (!values.count(n)) return fail("orch.prompt.missing_value", "prompt " + entry.id + " v" + std::to_string(entry.version) + " needs a value for {{" + n + "}}");
    for (const auto& [k, v] : values)
        if (std::find(names.begin(), names.end(), k) == names.end())
            return fail("orch.prompt.unknown_value", "prompt " + entry.id + " v" + std::to_string(entry.version) + " has no placeholder {{" + k + "}}");
    std::string out;
    std::size_t last = 0;
    forEachPlaceholder(entry.text, [&](std::size_t a, std::size_t b, const std::string& name) {
        out.append(entry.text, last, a - last);
        out += values.at(name);  // literal: never re-expanded
        last = b;
    });
    out.append(entry.text, last, std::string::npos);
    return out;
}

const std::vector<std::string>& planAvoidEngines() {
    static const std::vector<std::string> v = {"cpx_contrary_motion", "vl_register_aware", "vl_contrary_outer", "cnf_fugal_exposition", "expect_phrase_arch"};
    return v;
}

const std::vector<std::string>& planUnrealisedConstructs() {
    static const std::vector<std::string> v = {"FOLLOW", "VARIATION", "DEVELOPMENT", "ENERGY ... TO"};
    return v;
}

const std::vector<std::string>& songwriterGuideRoles() {
    static const std::vector<std::string> v = {"form_specialist", "melody_specialist", "bass_specialist", "rhythm_specialist", "orchestrator"};
    return v;
}

const PromptEntry* songwriterRoleExcerpt(std::string_view role, const std::vector<PromptEntry>& catalogue) {
    for (const auto& sent : kSentRoleTexts) {
        if (role != sent.role) continue;
        for (const auto& e : catalogue)
            if (e.id == "songwriter.role." + std::string(role) && e.version == sent.version) return &e;
    }
    return nullptr;
}

std::string roleCommentarySystem(std::string_view roleTitle, std::string_view guideRole) {
    const std::string title(roleTitle);
    if (const PromptEntry* excerpt = songwriterRoleExcerpt(guideRole)) {
        auto r = renderPrompt(*findPrompt("role.commentary.system", kRolePromptVersionGuide), {{"ROLE_TITLE", title}, {"ROLE_GUIDE", excerpt->text}});
        if (r.ok()) return r.value();
    }
    auto v1 = renderPrompt(*findPrompt("role.commentary.system", kRolePromptVersionHistorical), {{"ROLE_TITLE", title}});
    return v1.ok() ? v1.value() : std::string();
}

std::string composedPlanSystemPrompt(int version) {
    // What each version puts together; an unknown version is the kit (version 2).
    struct Parts {
        int version, plan;
        int guide = 0;         // songwriter.guide and mgl.reference.songwriting; 0 = without them
        bool ranges = false;   // the lint-clean reference and the ranges block
    };
    static constexpr Parts kParts[] = {
        {kPlanPromptVersionMg593, 1},
        {kPlanPromptVersionKit, 2},
        {kPlanPromptVersionGuide, 3, 1},
        {kPlanPromptVersionRanges, 2, 0, true},             // MG-3793
        {kPlanPromptVersionKitVoicing, 4},                  // MG-3829
        {kPlanPromptVersionGuideVoicing, 5, 2},
        {kPlanPromptVersionRangesVoicing, 4, 0, true},
        {kPlanPromptVersionKitDirections, 6},               // MG-3950
        {kPlanPromptVersionGuideDirections, 7, 3},
        {kPlanPromptVersionRangesDirections, 6, 0, true},
    };
    Parts parts = kParts[1];
    for (const Parts& p : kParts)
        if (p.version == version) parts = p;
    const std::string sep = "\n\n";
    std::string text = findPrompt("plan.system", parts.plan)->text + sep;
    if (parts.guide) text += findPrompt("songwriter.guide", parts.guide)->text + sep;
    text += parts.ranges ? mgl::modelReferenceLintClean() + sep + planRangesText() : mgl::modelReference();
    if (parts.guide) text += sep + findPrompt("mgl.reference.songwriting", parts.guide)->text;
    return text;
}

bool isStrongBeat(int beat, int beatsPerBar) { return beat == 1 || (beatsPerBar >= 4 && beat == 3); }

std::string formatChordSlots(const std::vector<MelodyChordSlot>& slots, int beatsPerBar, bool flats) {
    std::string out;
    for (const auto& s : slots) {
        out += "bar " + std::to_string(s.bar) + " beat " + std::to_string(s.beat) + (isStrongBeat(s.beat, beatsPerBar) ? " (strong)" : "") + ": " +
               (s.symbol.empty() ? std::string("no chord") : s.symbol);
        if (!s.pitchClasses.empty()) {
            out += " (";
            for (std::size_t i = 0; i < s.pitchClasses.size(); ++i) out += (i ? " " : "") + theory::spellPitchClass(((s.pitchClasses[i] % 12) + 12) % 12, flats);
            out += ")";
        }
        out += "\n";
    }
    return out;
}

ai::StructuredRequest criticDiffRequest(std::string_view planMgl, std::string_view revision, const std::vector<CriticFact>& facts,
                                        const std::vector<std::string>& locks, const std::string& model, int maxTokens) {
    std::string lockText;
    for (const auto& l : locks) lockText += (lockText.empty() ? "" : ", ") + l;
    std::string factText;
    for (const auto& f : facts) factText += f.id + (f.flagged ? " ! " : "   ") + f.text + "\n";
    if (factText.empty()) factText = "(no facts)\n";
    auto r = simpleRequest(model, renderOrDie("critic.mgl_diff.system", 1, {{"LOCKS", lockText.empty() ? std::string("none") : lockText}}),
                           renderOrDie("critic.mgl_diff.user", 1,
                                       {{"REV", std::string(revision)}, {"MGL_PLAN", std::string(planMgl)}, {"FACTS_BLOCK", factText}}),
                           maxTokens);
    r.outputSchema = criticDiffSchema();
    return r;
}

CriticDiffCheck checkCriticDiff(const Json& reply, std::string_view planMgl, std::string_view revision, const std::vector<CriticFact>& facts,
                                const std::vector<std::string>& locks) {
    CriticDiffCheck out;
    auto reject = [&](std::string why) {
        out.ok = false;
        out.changes.clear();
        out.reasons.push_back(std::move(why));
        return out;
    };
    if (!reply.isObject()) return reject("the reply is not a JSON object");
    if (reply["schema"].asString() != kCriticDiffSchema) return reject(std::string("schema must be ") + kCriticDiffSchema);
    if (reply["base_revision"].asString() != revision)
        return reject("base_revision '" + reply["base_revision"].asString() + "' is not the current revision '" + std::string(revision) + "'");
    const Json& changes = reply["changes"];
    if (!changes.isArray()) return reject("changes must be an array");
    if (changes.size() > kMaxCriticDiffChanges) return reject("at most 3 changes are allowed, got " + std::to_string(changes.size()));
    const auto keys = statementKeys(planMgl);
    std::size_t index = 0;
    for (const auto& c : changes.asArray()) {
        ++index;
        const std::string at = "change " + std::to_string(index) + ": ";
        if (!c.isObject()) return reject(at + "not an object");
        CriticDiffChange ch;
        ch.op = c["op"].asString();
        ch.statement = trim(c["statement"].asString());
        ch.newText = trim(c["new"].isString() ? c["new"].asString() : std::string());
        ch.expected = c["expected"].isString() ? c["expected"].asString() : std::string();
        if (ch.op != "replace" && ch.op != "add" && ch.op != "remove") return reject(at + "op must be replace, add or remove");
        if (!validKeyword(ch.statement)) return reject(at + "statement must be TRACK, THEME, HARMONY or SECTION with a name");
        const bool exists = keys.count(ch.statement) > 0;
        if ((ch.op == "replace" || ch.op == "remove") && !exists) return reject(at + ch.statement + " is not in the plan");
        if (ch.op == "add" && exists) return reject(at + ch.statement + " already exists; use replace");
        if (ch.op == "remove" && !ch.newText.empty()) return reject(at + "remove takes no new statement");
        if (ch.op != "remove") {
            const std::string& k = ch.statement;
            if (ch.newText.rfind(k, 0) != 0 || (ch.newText.size() > k.size() && !std::isspace(static_cast<unsigned char>(ch.newText[k.size()])) && ch.newText[k.size()] != '{'))
                return reject(at + "the new statement must start with " + k);
        }
        if (ch.expected.empty() || ch.expected.size() > 200) return reject(at + "expected must name the measured value it should move (at most 200 characters)");
        const Json& ev = c["evidence"];
        if (!ev.isArray() || ev.size() == 0) return reject(at + "every change cites at least one fact id");
        for (const auto& e : ev.asArray()) {
            const std::string id = e.isString() ? e.asString() : std::string();
            auto f = std::find_if(facts.begin(), facts.end(), [&](const CriticFact& x) { return x.id == id; });
            if (f == facts.end()) return reject(at + "cites " + (id.empty() ? std::string("a non-string id") : id) + ", which is not a given fact");
            if (!f->flagged) return reject(at + "cites " + id + ", which is in band (not marked !)");
            ch.evidence.push_back(id);
        }
        for (const auto& l : locks)
            if (ch.statement == l || nameOf(ch.statement) == l) return reject(at + ch.statement + " is locked");
        out.changes.push_back(std::move(ch));
    }
    out.ok = true;
    return out;
}

ai::StructuredRequest albumBibleRequest(std::string_view albumBrief, int tracks, std::string_view moodWords, const std::string& model, int maxTokens) {
    return simpleRequest(model, findPrompt("album.bible.system", 1)->text,
                         renderOrDie("album.bible.user", 1,
                                     {{"ALBUM_BRIEF", std::string(albumBrief)},
                                      {"N_TRACKS", std::to_string(tracks)},
                                      {"MOOD_WORDS", moodWords.empty() ? std::string("none") : std::string(moodWords)}}),
                         maxTokens);
}

ai::StructuredRequest trackListRequest(std::string_view bibleJson, std::string_view formTemplates, const std::string& model, int maxTokens) {
    return simpleRequest(model, findPrompt("album.tracklist.system", 1)->text,
                         renderOrDie("album.tracklist.user", 1, {{"BIBLE_JSON", std::string(bibleJson)}, {"FORM_TEMPLATES", std::string(formTemplates)}}),
                         maxTokens);
}

std::array<JudgeRun, 2> pairwiseJudgeRequests(std::string_view brief, std::string_view factsA, std::string_view factsB, std::uint64_t labelSeed,
                                              const std::string& model, int maxTokens) {
    static const std::string alphabet = "CDEFGHJKMNPQRSTVWXYZ23456789";
    std::uint64_t state = labelSeed;
    std::vector<std::string> labels;
    while (labels.size() < 4) {
        const std::uint64_t r = splitmix(state);
        std::string l = {alphabet[r % alphabet.size()], alphabet[(r / alphabet.size()) % alphabet.size()]};
        if (std::find(labels.begin(), labels.end(), l) == labels.end()) labels.push_back(l);
    }
    std::array<JudgeRun, 2> runs;
    for (int i = 0; i < 2; ++i) {
        JudgeRun& run = runs[static_cast<std::size_t>(i)];
        run.swapped = i == 1;
        run.firstLabel = labels[static_cast<std::size_t>(2 * i)];
        run.secondLabel = labels[static_cast<std::size_t>(2 * i + 1)];
        run.request = simpleRequest(model, findPrompt("judge.pairwise.system", 1)->text,
                                    renderOrDie("judge.pairwise.user", 1,
                                                {{"BRIEF", std::string(brief)},
                                                 {"L1", run.firstLabel},
                                                 {"FACTS_1", std::string(run.swapped ? factsB : factsA)},
                                                 {"L2", run.secondLabel},
                                                 {"FACTS_2", std::string(run.swapped ? factsA : factsB)}}),
                                    maxTokens);
    }
    return runs;
}

namespace {
std::string rangePitchName(int midi) {
    static const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    if (midi < 0 || midi > 127) return std::to_string(midi);
    return std::string(names[midi % 12]) + std::to_string(midi / 12 - 1);
}
std::string upper(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return s;
}
}  // namespace

std::string planRoleRangesText() {
    std::string out;
    for (TrackRole r : {TrackRole::Bass, TrackRole::Piano, TrackRole::Lead, TrackRole::Pad, TrackRole::Strings, TrackRole::Arpeggio,
                        TrackRole::Guitar, TrackRole::Winds, TrackRole::Brass, TrackRole::Chords, TrackRole::Other}) {
        const auto& d = theory::defaultInstrumentFor(r);
        out += (out.empty() ? "" : "\n") + ("- " + upper(roleName(r)) + ": " + rangePitchName(d.low) + ".." + rangePitchName(d.high) + " (" +
                                            std::to_string(d.low) + ".." + std::to_string(d.high) + ")");
    }
    return out;
}

const std::vector<PlanEngineMinimum>& planEngineMinimums() {
    static const std::vector<PlanEngineMinimum> v = [] {
        std::vector<PlanEngineMinimum> out;
        for (const auto& l : gen::measureCatalogLimits(gen::GeneratorRegistry::builtin())) {
            if (l.minBars <= 0 || l.minSpan < 0) continue;  // not measurable on the fixture
            if (l.minBars <= 1 && l.minSpan <= 12) continue;
            out.push_back({l.id, l.minBars, l.minSpan});
        }
        std::sort(out.begin(), out.end(), [](const PlanEngineMinimum& a, const PlanEngineMinimum& b) { return a.engine < b.engine; });
        return out;
    }();
    return v;
}

std::string planRangesText() {
    std::string engines;
    for (const auto& m : planEngineMinimums())
        engines += (engines.empty() ? "" : "\n") + ("- " + m.engine + ": " + std::to_string(m.minBars) + (m.minBars == 1 ? " bar, " : " bars, ") +
                                                    std::to_string(m.minSpan) + " semitones");
    return renderOrDie("plan.ranges", 1, {{"ROLE_RANGES", planRoleRangesText()}, {"ENGINE_MINIMUMS", engines.empty() ? "- none" : engines}});
}

const std::vector<PlanLesson>& planLessons() {
    static const std::vector<PlanLesson> lessons{
        {"register_floor_width", MG_LESSON_REGISTER, kPlanLessonsSource},
        {"stacking_bands", MG_LESSON_BANDS, kPlanLessonsSource},
        {"extended_chords", MG_LESSON_CHORDS, kPlanLessonsSource},
        {"steps_and_skips", MG_LESSON_STEPS, kPlanLessonsSource},
        {"chant_contour", MG_LESSON_CONTOUR, kPlanLessonsSource},
    };
    return lessons;
}

}  // namespace mg::orch
