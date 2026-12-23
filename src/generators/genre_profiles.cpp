// MG-250 genre profile catalog. Parameters are widely taught general-practice starting points (labelled per
// profile with the research register entries that inform them, see docs/lab/engineering/research/round2-musical-intelligence.md);
// they are not definitions of a genre and make no authenticity or listening claim. Only existing engines are used.
#include "midigenesis/generators/genre_profiles.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace mg::gen {

namespace {

using T = TrackRole;

GenreProfile make(GenrePreset p, const char* family, int num, int den, const char* feel, const char* harmony, const char* sources) {
    GenreProfile g;
    g.preset = std::move(p);
    g.family = family;
    g.meterNumerator = num;
    g.meterDenominator = den;
    g.rhythmicFeel = feel;
    g.harmonicTendency = harmony;
    g.sources = sources;
    return g;
}

constexpr const char* kGP = "general practice convention";

std::vector<GenreProfile> historicalProfiles() {
    struct Doc { const char* id; const char* family; const char* feel; const char* harmony; const char* sources; };
    static const Doc docs[] = {
        {"progressive_trance", "electronic", "straight four-on-the-floor pulse, off-beat octave bass", "minor key, i-VI-III-VII colour, two bars per chord", kGP},
        {"techno", "electronic", "machine-tight four-on-the-floor with MPC-style 16th swing", "static modal harmony, four bars per chord", kGP},
        {"ambient", "ambient", "no percussion; free, slow sustained textures", "consonant major harmony, four bars per chord", kGP},
        {"synthwave", "electronic", "backbeat drums with straight eighths", "minor-key pop grammar, two bars per chord", kGP},
        {"classical", "classical", "straight metre, Alberti figuration", "functional cadences per section", "S017"},
        {"cinematic", "classical", "half-time percussion under sustained strings", "functional minor harmony building to one climax", kGP},
        {"jazz", "jazz", "full 2:1 swing, walking quarter-note bass", "ii-V-I grammar with secondary dominants", "S049"},
        {"progressive_rock", "popular", "straight rock backbeat with 3+3+2 additive riffs", "dorian modal harmony", "S021"},
        {"piano_solo", "classical", "rubato-like humanization, two-hand texture", "functional major harmony", "S017"},
        {"experimental", "experimental", "Euclidean percussion layers", "dorian modal colour under chaotic and automaton material", "S054"},
    };
    std::vector<GenreProfile> out;
    const auto& presets = genrePresets();
    for (std::size_t i = 0; i < presets.size(); ++i) {
        const Doc& d = docs[i];
        auto g = make(presets[i], d.family, 4, 4, d.feel, d.harmony, d.sources);
        g.historical = true;
        out.push_back(std::move(g));
    }
    return out;
}

// MG-635 calibrated metric bands for the popular-song profiles: the range the profile's own songs (default request,
// seeds 1..8) fall in, widened by 0.05 and clamped to 0..1; synthetic engine output, not a corpus, and not a quality
// target. Measurement: .autonomy/evidence/MG-635/calibration.log; re-checked by CTest core.genre_presets.
void attachPopularSongBands(std::vector<GenreProfile>& v) {
    static const std::vector<std::pair<std::string, std::vector<GenreBand>>> bands = {
        {"pop", {{"harmony.chord_tone_ratio", 0.81, 0.97, "seeds 1..8 of the default request, observed 0.8655..0.9198 widened by 0.05"},
                 {"melody.stepwise_ratio", 0.36, 0.68, "seeds 1..8 of the default request, observed 0.4195..0.6236 widened by 0.05"},
                 {"melody.motif_recurrence", 0.77, 0.95, "seeds 1..8 of the default request, observed 0.8277..0.8918 widened by 0.05; hook repetition, general practice convention"},
                 {"rhythm.groove_consistency", 0.71, 0.85, "seeds 1..8 of the default request, observed 0.7693..0.7961 widened by 0.05"},
                 {"arrangement.section_contrast", 0.11, 0.25, "seeds 1..8 of the default request, observed 0.1682..0.1907 widened by 0.05; chorus contrast, S1257"}}},
        {"rock", {{"harmony.chord_tone_ratio", 0.76, 0.95, "seeds 1..8 of the default request, observed 0.8113..0.8917 widened by 0.05; melody may leave the chord, S1120"},
                 {"melody.stepwise_ratio", 0.19, 0.69, "seeds 1..8 of the default request, observed 0.2475..0.6327 widened by 0.05"},
                 {"melody.motif_recurrence", 0.87, 1.00, "seeds 1..8 of the default request, observed 0.9286..0.9519 widened by 0.05"},
                 {"rhythm.groove_consistency", 0.75, 0.91, "seeds 1..8 of the default request, observed 0.8030..0.8563 widened by 0.05"},
                 {"rhythm.accent_alignment", 0.58, 0.71, "seeds 1..8 of the default request, observed 0.6306..0.6508 widened by 0.05"}}},
        {"lofi_hiphop", {{"harmony.chord_tone_ratio", 0.92, 1.00, "seeds 1..8 of the default request, observed 0.9783..1.0000 widened by 0.05"},
                 {"melody.stepwise_ratio", 0.43, 0.61, "seeds 1..8 of the default request, observed 0.4824..0.5515 widened by 0.05"},
                 {"expression.microtiming", 0.95, 1.00, "seeds 1..8 of the default request, observed 1.0000..1.0000 widened by 0.05; relaxed placement, S1253"},
                 {"rhythm.syncopation", 0.69, 0.80, "seeds 1..8 of the default request, observed 0.7434..0.7487 widened by 0.05; light 16th swing, S1252"},
                 {"longform.repetition_balance", 0.08, 0.22, "seeds 1..8 of the default request, observed 0.1341..0.1680 widened by 0.05; loop form, S1250"}}},
        {"rnb", {{"harmony.chord_tone_ratio", 0.90, 1.00, "seeds 1..8 of the default request, observed 0.9510..1.0000 widened by 0.05"},
                 {"melody.stepwise_ratio", 0.67, 0.84, "seeds 1..8 of the default request, observed 0.7208..0.7803 widened by 0.05"},
                 {"expression.microtiming", 0.95, 1.00, "seeds 1..8 of the default request, observed 1.0000..1.0000 widened by 0.05; laid-back placement, S1253"},
                 {"rhythm.syncopation", 0.81, 0.93, "seeds 1..8 of the default request, observed 0.8692..0.8770 widened by 0.05"},
                 {"harmony.chromaticism", 0.15, 0.25, "seeds 1..8 of the default request, observed 0.2000..0.2000 widened by 0.05; extended chords, S1256"}}},
        {"trap", {{"harmony.chord_tone_ratio", 0.75, 0.90, "seeds 1..8 of the default request, observed 0.8047..0.8435 widened by 0.05"},
                 {"melody.stepwise_ratio", 0.25, 0.40, "seeds 1..8 of the default request, observed 0.3000..0.3460 widened by 0.05"},
                 {"rhythm.groove_consistency", 0.66, 0.80, "seeds 1..8 of the default request, observed 0.7138..0.7411 widened by 0.05; near-quantized grid, S1253"},
                 {"longform.repetition_balance", 0.58, 0.73, "seeds 1..8 of the default request, observed 0.6310..0.6776 widened by 0.05; static loop, S1255"},
                 {"rhythm.syncopation", 0.32, 0.43, "seeds 1..8 of the default request, observed 0.3731..0.3785 widened by 0.05"}}},
    };
    for (auto& g : v)
        for (const auto& [id, b] : bands)
            if (g.preset.id == id) g.bands = b;
}

std::vector<GenreProfile> newProfiles() {
    std::vector<GenreProfile> v;
    // ------------------------------------------------------------------ electronic
    v.push_back(make({"house", "House", "Four-on-the-floor club groove with a syncopated bass line, repeated keyboard stabs and long sustained pads.",
                      118, 128, 124, {0, "minor"}, "intro:16,groove1:32,breakdown:16,groove2:32,outro:16", "pop", 2,
                      {{T::Drums, "drums_four_on_floor", "", 0.0}, {T::Bass, "bass_syncopated", "synth_bass", 0.3},
                       {T::Chords, "comp_ostinato", "electric_piano", 0.3}, {T::Pad, "pad_voice_led", "synth_pad", 0.0}},
                      "swing_16th", 0.25, {0.2, 0.3, 0.2, 8, 0.3}, {"tempo 118-128 BPM", "kick on every beat, light 16th swing", "32-bar grooves around a breakdown"}},
                     "electronic", 4, 4, "kick on every quarter, light 16th swing, syncopated bass", "minor pop progressions, two bars per chord", kGP));
    v.push_back(make({"deep_house", "Deep house", "Warmer, slower club groove: laid-back bass, extended seventh-chord comping and evolving pads.",
                      116, 124, 120, {9, "minor"}, "intro:16,groove1:32,breakdown:16,groove2:32,outro:16", "jazz", 4,
                      {{T::Drums, "drums_four_on_floor", "", 0.0}, {T::Bass, "gv_laid_back_bass", "synth_bass", 0.0},
                       {T::Piano, "comp_comping", "electric_piano", 0.3}, {T::Pad, "pad_evolving_sparse", "", 0.0}},
                      "laid_back", 0.5, {0.3, 0.3, 0.2, 10, 0.3}, {"tempo 116-124 BPM", "laid-back bass behind the kick", "minor seventh chords, four bars per chord"}},
                     "electronic", 4, 4, "four-on-the-floor with the bass placed slightly behind the beat", "minor-key seventh chords from the jazz grammar, slow harmonic rhythm", "S020"));
    v.push_back(make({"drum_and_bass", "Drum and bass", "Fast broken-beat drums over a sustained sub-bass, atmospheric pads and a fragmented lead.",
                      160, 180, 172, {4, "minor"}, "intro:16,drop1:32,breakdown:16,drop2:32,outro:16", "pop", 4,
                      {{T::Drums, "drums_breakbeat", "", 0.0}, {T::Bass, "bass_pedal", "synth_bass", 0.3},
                       {T::Pad, "ambient_texture", "", 0.0}, {T::Lead, "motif_fragmentation", "synth_lead", 0.6}},
                      "straight", 0.0, {0.2, 0.3, 0.2, 6, 0.3}, {"tempo 160-180 BPM", "syncopated breakbeat over long bass notes", "two drops framing a breakdown"}},
                     "electronic", 4, 4, "fast syncopated breakbeat, half-speed bass motion", "sparse minor harmony, four bars per chord", kGP));
    v.push_back(make({"halftime_bass", "Half-time bass", "Heavy half-time backbeat, syncopated bass, riser builds and random arpeggio bursts in the drops.",
                      135, 145, 140, {5, "phrygian"}, "intro:16,build1:8,drop1:16,breakdown:16,build2:8,drop2:16,outro:8", "modal", 4,
                      {{T::Drums, "drums_half_time", "", 0.0}, {T::Bass, "bass_syncopated", "synth_bass", 0.3},
                       {T::Lead, "riser_build", "square_lead", 0.55}, {T::Arpeggio, "arp_random", "arp_synth", 0.6}},
                      "straight", 0.0, {0.2, 0.3, 0.2, 6, 0.2}, {"tempo 135-145 BPM", "snare on beat three (half time)", "build-drop pairs"}},
                     "electronic", 4, 4, "half-time backbeat (snare on three) at a fast tempo", "phrygian minor colour, static four-bar chords", kGP));
    v.push_back(make({"breakbeat", "Breakbeat", "Varied sampled-style breakbeats, a tresillo bass, a swung guitar riff and voice-led pads.",
                      125, 140, 132, {2, "dorian"}, "intro:8,verse1:16,chorus1:16,breakdown:8,chorus2:16,outro:8", "modal", 2,
                      {{T::Drums, "pc_breakbeat_variation", "", 0.0}, {T::Bass, "tresillo_bass", "synth_bass", 0.3},
                       {T::Guitar, "groove_swing_riff", "clean_guitar", 0.4}, {T::Pad, "pad_voice_led", "synth_pad", 0.0}},
                      "pushed", 0.5, {0.3, 0.4, 0.2, 10, 0.4}, {"tempo 125-140 BPM", "breakbeat variations, pushed feel", "dorian riffs"}},
                     "electronic", 4, 4, "breakbeat variations played slightly ahead of the beat; 3+3+2 tresillo bass", "dorian modal vamp, two bars per chord", "S021"));
    v.push_back(make({"uk_two_step", "Two-step garage", "Skippy broken-beat drums with heavy 16th swing, push-pull bass, block chords and call-and-response hooks.",
                      128, 136, 132, {11, "minor"}, "intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,outro:8", "jazz", 2,
                      {{T::Drums, "drums_broken_beat", "", 0.0}, {T::Bass, "gv_push_pull", "synth_bass", 0.3},
                       {T::Chords, "comp_block", "electric_piano", 0.3}, {T::Lead, "call_response", "synth_lead", 0.5}},
                      "swing_16th", 0.75, {0.3, 0.4, 0.2, 10, 0.4}, {"tempo 128-136 BPM", "skipping kick pattern, strong 16th swing", "minor seventh chords"}},
                     "electronic", 4, 4, "two-step kick pattern skipping beats, strong 16th swing", "minor seventh chords from the jazz grammar", "S020"));
    v.push_back(make({"electro", "Electro", "Drum-machine layers, arpeggiated bass, up-down arpeggios and a Euclidean lead riff.",
                      120, 130, 126, {7, "minor"}, "intro:8,a1:16,b:16,a2:16,outro:8", "trance", 2,
                      {{T::Drums, "euclid_drum_layers", "", 0.0}, {T::Bass, "bass_arpeggiated", "synth_bass", 0.0},
                       {T::Arpeggio, "arp_updown", "arp_synth", 0.4}, {T::Lead, "euclidean_melody", "square_lead", 0.5}},
                      "mpc_58", 0.25, {0.1, 0.2, 0.1, 4, 0.2}, {"tempo 120-130 BPM", "machine-like 16ths with slight swing", "arpeggiated minor harmony"}},
                     "electronic", 4, 4, "machine-quantised 16ths with a light MPC-style swing", "minor i-VI-III-VII colour", "S021"));
    v.push_back(make({"downtempo", "Downtempo", "Relaxed pulse, delayed-root bass, broken electric-piano chords and a drifting flute line.",
                      85, 105, 95, {2, "minor"}, "intro:8,a1:16,b:16,a2:16,outro:16", "ambient", 4,
                      {{T::Drums, "drums_ambient_pulse", "", 0.3}, {T::Bass, "bi_delayed_root", "electric_bass", 0.0},
                       {T::Piano, "comp_broken", "electric_piano", 0.0}, {T::Lead, "pink_noise_melody", "flute", 0.4}},
                      "laid_back", 0.5, {0.5, 0.5, 0.3, 15, 0.6}, {"tempo 85-105 BPM", "soft pulse, laid back", "slow consonant minor harmony"}},
                     "electronic", 4, 4, "soft pulse with relaxed, slightly late placement", "consonant minor harmony, four bars per chord", "S055"));
    v.push_back(make({"trip_hop", "Trip-hop", "Slow heavy drums, anticipating bass, sustained strings and an arched lead in harmonic minor.",
                      70, 90, 80, {7, "harmonic_minor"}, "intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,outro:16", "classical", 2,
                      {{T::Drums, "pc_ostinato_development", "", 0.0}, {T::Bass, "bi_syncopated_anticipation", "synth_bass", 0.0},
                       {T::Strings, "pad_voice_led", "strings", 0.4}, {T::Lead, "expect_phrase_arch", "synth_lead", 0.5}},
                      "laid_back", 0.75, {0.4, 0.5, 0.3, 12, 0.6}, {"tempo 70-90 BPM", "heavy, late-placed drums", "harmonic-minor dominant colour"}},
                     "electronic", 4, 4, "slow, heavy and strongly laid-back drum ostinato", "harmonic minor with raised leading tone, functional minor grammar", kGP));
    v.push_back(make({"chiptune", "Chiptune", "Bright square-wave lead, rapid arpeggios standing in for chords, arpeggiated bass and simple drum patterns.",
                      140, 160, 150, {0, "major"}, "intro:4,a1:16,b:16,a2:16,outro:4", "pop", 1,
                      {{T::Drums, "euclid_drum_layers", "", 0.0}, {T::Bass, "bass_arpeggiated", "synth_bass", 0.0},
                       {T::Arpeggio, "arp_up", "square_lead", 0.0}, {T::Lead, "contour_wave", "square_lead", 0.0}},
                      "straight", 0.0, {0.0, 0.1, 0.0, 0, 0.1}, {"tempo 140-160 BPM", "rigid grid, no humanization", "one chord per bar"}},
                     "electronic", 4, 4, "rigid quantised grid with almost no humanization", "major pop progressions, one chord per bar", kGP));
    // ------------------------------------------------------------------ acoustic
    v.push_back(make({"folk_waltz", "Folk waltz", "Triple-metre song with waltz guitar accompaniment, root-fifth bass and an arching flute melody.",
                      84, 112, 96, {7, "major"}, "intro:4,verse1:16,chorus1:16,verse2:16,chorus2:16,outro:4", "pop", 2,
                      {{T::Guitar, "at_waltz", "nylon_guitar", 0.0}, {T::Bass, "bass_root_fifth", "cello", 0.0}, {T::Lead, "contour_arch", "flute", 0.0}},
                      "straight", 0.0, {0.5, 0.5, 0.3, 15, 0.7}, {"3/4 metre, 84-112 BPM", "bass on beat one, chords on two and three", "diatonic major harmony"}},
                     "acoustic", 3, 4, "3/4 with strong downbeat and light beats two and three", "diatonic major, two bars per chord", kGP));
    v.push_back(make({"bluegrass_breakdown", "Bluegrass breakdown", "Fast duple-metre string-band tune: alternating bass-chord guitar, root-fifth bass and a chord-tone fiddle line.",
                      150, 200, 180, {7, "mixolydian"}, "intro:4,a1:16,b1:16,a2:16,solo:16,a3:16", "modal", 2,
                      {{T::Guitar, "at_ragtime_alternating", "clean_guitar", 0.0}, {T::Bass, "bass_root_fifth", "electric_bass", 0.0},
                       {T::Lead, "chord_tone_weighted", "violin", 0.0}},
                      "straight", 0.0, {0.3, 0.4, 0.2, 8, 0.4}, {"2/4 metre, 150-200 BPM", "boom-chick alternating accompaniment", "mixolydian flat-seven colour"}},
                     "acoustic", 2, 4, "fast 2/4 with alternating bass note and off-beat chord", "mixolydian I-bVII-IV colour", kGP));
    v.push_back(make({"celtic_jig", "Jig", "Compound-duple dance tune in repeated eight-bar strains over a strummed ostinato and a drone bass.",
                      100, 130, 116, {2, "dorian"}, "a1:8,a2:8,b1:8,b2:8,a3:8,b3:8", "modal", 2,
                      {{T::Lead, "ornamented_phrase", "flute", 0.0}, {T::Guitar, "comp_ostinato", "nylon_guitar", 0.0}, {T::Bass, "drone_fifths", "cello", 0.0}},
                      "straight", 0.0, {0.4, 0.5, 0.3, 12, 0.5}, {"6/8 metre, 100-130 BPM", "running groups of three eighths", "dorian drone-based harmony"}},
                     "acoustic", 6, 8, "6/8: two dotted-quarter beats of three eighths", "dorian modal harmony over a fifth drone", kGP));
    v.push_back(make({"slip_jig", "Slip jig", "Compound-triple dance tune with an inverted-arch fiddle line, broken guitar chords and a pedal bass.",
                      100, 125, 112, {4, "minor"}, "a1:8,a2:8,b1:8,b2:8", "pop", 1,
                      {{T::Lead, "contour_inverted_arch", "violin", 0.0}, {T::Guitar, "comp_broken", "nylon_guitar", 0.0}, {T::Bass, "bass_pedal", "cello", 0.0}},
                      "straight", 0.0, {0.4, 0.5, 0.3, 12, 0.5}, {"9/8 metre, 100-125 BPM", "three groups of three eighths", "minor, one chord per bar"}},
                     "acoustic", 9, 8, "9/8: three dotted-quarter beats per bar", "natural minor, one chord per bar", kGP));
    v.push_back(make({"singer_songwriter", "Singer-songwriter", "Intimate verse-chorus song: broken guitar patterns, a vocal-range melody line, bass and brushes entering later.",
                      70, 100, 84, {2, "major"}, "intro:4,verse1:16,chorus1:8,verse2:16,chorus2:8,bridge:8,chorus3:8,outro:4", "pop", 2,
                      {{T::Guitar, "at_broken_contrary", "nylon_guitar", 0.0}, {T::Lead, "antecedent_consequent", "clarinet", 0.0},
                       {T::Bass, "bass_root_fifth", "electric_bass", 0.5}, {T::Drums, "pc_brush_accents", "", 0.6}},
                      "straight", 0.0, {0.5, 0.6, 0.3, 18, 0.8}, {"tempo 70-100 BPM", "sparse, building arrangement", "diatonic major with a bridge"}},
                     "acoustic", 4, 4, "straight eighths, arrangement grows from guitar alone to full band", "diatonic major pop, bridge contrast", kGP));
    v.push_back(make({"country_shuffle", "Country shuffle", "Shuffled backbeat, root-fifth two-beat bass, comping guitar and a call-and-answer lead with an instrumental solo.",
                      100, 130, 112, {7, "major"}, "intro:4,verse1:16,chorus1:16,verse2:16,chorus2:16,solo:8,chorus3:16,outro:4", "pop", 2,
                      {{T::Drums, "drums_rock", "", 0.0}, {T::Bass, "bass_root_fifth", "electric_bass", 0.0},
                       {T::Guitar, "comp_comping", "clean_guitar", 0.0}, {T::Lead, "question_answer", "clean_guitar", 0.5}},
                      "shuffle", 0.75, {0.4, 0.4, 0.2, 12, 0.5}, {"tempo 100-130 BPM", "shuffled eighths", "I-IV-V major harmony"}},
                     "acoustic", 4, 4, "shuffled eighths over a backbeat, two-beat bass", "major I-IV-V emphasis", kGP));
    // ------------------------------------------------------------------ jazz
    v.push_back(make({"bebop", "Bebop", "Very fast swing: chromatic walking bass, comping piano, rhythmically rotated lead lines over one chord per bar.",
                      160, 200, 190, {10, "major"}, "head1:32,solo1:32,solo2:32,head2:32", "jazz", 1,
                      {{T::Drums, "drums_ambient_pulse", "", 0.0}, {T::Bass, "bi_chromatic_walk", "electric_bass", 0.0},
                       {T::Piano, "comp_comping", "acoustic_piano", 0.0}, {T::Lead, "motif_rhythm_rotation", "trumpet", 0.0}},
                      "swing_8th", 1.0, {0.4, 0.5, 0.3, 12, 0.4}, {"tempo 160-200 BPM", "head-solos-head", "fast harmonic rhythm, chromatic approaches"}},
                     "jazz", 4, 4, "full swing at a very fast tempo, walking bass with chromatic approach notes", "ii-V-I grammar, one chord per bar", "S049"));
    v.push_back(make({"cool_jazz", "Cool jazz", "Relaxed light swing with brushes, a pedal-to-walking bass, sparse comping and lyrical contrasting periods.",
                      100, 140, 120, {3, "major"}, "a1:8,a2:8,b1:8,a3:8,solo:32,a4:8,a5:8,b2:8,a6:8", "jazz", 2,
                      {{T::Drums, "pc_brush_accents", "", 0.0}, {T::Bass, "bi_pedal_to_walking", "electric_bass", 0.0},
                       {T::Piano, "at_sparse_comping_response", "acoustic_piano", 0.0}, {T::Lead, "phrase_contrasting_period", "trumpet", 0.0}},
                      "swing_8th", 0.5, {0.5, 0.5, 0.3, 15, 0.6}, {"tempo 100-140 BPM", "light swing with brushes", "AABA chorus around a solo"}},
                     "jazz", 4, 4, "light, partial swing with brush accents", "major seventh chords, ii-V motion", "S049"));
    v.push_back(make({"bossa_nova", "Bossa nova", "Gentle straight-eighth groove: tresillo-like bass, nylon guitar ostinato, brushes and a descending flute melody.",
                      110, 140, 128, {2, "major"}, "intro:4,a1:16,b:16,a2:16,outro:4", "jazz", 2,
                      {{T::Drums, "pc_brush_accents", "", 0.0}, {T::Bass, "tresillo_bass", "electric_bass", 0.0},
                       {T::Guitar, "comp_ostinato", "nylon_guitar", 0.0}, {T::Lead, "contour_descending", "flute", 0.0}},
                      "straight", 0.0, {0.4, 0.4, 0.3, 10, 0.6}, {"tempo 110-140 BPM", "straight syncopated eighths", "extended major seventh harmony"}},
                     "jazz", 4, 4, "straight (unswung) syncopated eighths, 3+3+2 bass", "jazz-grammar seventh chords in major", "S021"));
    v.push_back(make({"jazz_waltz", "Jazz waltz", "Swung triple metre: walking bass, waltz piano comping and descending sequential melody, with a solo chorus.",
                      120, 180, 150, {5, "major"}, "a1:8,a2:8,b:8,a3:8,solo:32,a4:8", "jazz", 2,
                      {{T::Drums, "drums_ambient_pulse", "", 0.0}, {T::Bass, "bass_walking", "electric_bass", 0.0},
                       {T::Piano, "at_waltz", "acoustic_piano", 0.0}, {T::Lead, "motif_sequence_down", "flute", 0.0}},
                      "swing_8th", 0.75, {0.4, 0.5, 0.3, 12, 0.5}, {"3/4 metre, 120-180 BPM", "swung eighths in three", "ii-V-I in major"}},
                     "jazz", 3, 4, "swung eighths in 3/4, one bass note per beat", "ii-V-I grammar, two bars per chord", "S049"));
    v.push_back(make({"jazz_blues", "Jazz blues", "Twelve-bar choruses with a shuffle feel, call-and-response bass and lead, and comping piano.",
                      100, 160, 126, {5, "mixolydian"}, "intro:4,chorus1:12,chorus2:12,solo1:12,solo2:12,chorus3:12,outro:4", "modal", 4,
                      {{T::Drums, "pc_call_response", "", 0.0}, {T::Bass, "bi_call_response", "electric_bass", 0.0},
                       {T::Piano, "comp_comping", "acoustic_piano", 0.0}, {T::Lead, "call_response", "trumpet", 0.0}},
                      "shuffle", 1.0, {0.4, 0.5, 0.3, 12, 0.5}, {"tempo 100-160 BPM", "12-bar choruses", "dominant mixolydian colour"}},
                     "jazz", 4, 4, "full shuffle with call-and-response phrasing", "dominant (mixolydian) colour from the modal grammar; not a fixed blues chord sequence", kGP));
    v.push_back(make({"modal_jazz", "Modal jazz", "Long static dorian harmonies, common-tone piano voicings, walking bass and a lead that expands its intervals.",
                      110, 150, 132, {2, "dorian"}, "a1:16,a2:16,b:16,a3:16,solo:64", "modal", 8,
                      {{T::Drums, "drums_ambient_pulse", "", 0.0}, {T::Bass, "bass_walking", "electric_bass", 0.0},
                       {T::Piano, "vl_common_tone", "acoustic_piano", 0.0}, {T::Lead, "motif_interval_expansion", "trumpet", 0.0}},
                      "swing_8th", 1.0, {0.4, 0.5, 0.3, 12, 0.5}, {"tempo 110-150 BPM", "eight bars per chord", "dorian modal vamps"}},
                     "jazz", 4, 4, "full swing over long modal vamps", "dorian modal harmony, eight bars per chord", "S049"));
    v.push_back(make({"latin_jazz", "Latin jazz", "Son-clave percussion timeline, tresillo bass, piano ostinato and metrically displaced trumpet lines.",
                      170, 200, 184, {9, "minor"}, "intro:8,a1:16,b:16,a2:16,solo:32,outro:8", "jazz", 2,
                      {{T::Percussion, "clave_son", "", 0.0}, {T::Bass, "tresillo_bass", "electric_bass", 0.0},
                       {T::Piano, "comp_ostinato", "acoustic_piano", 0.0}, {T::Lead, "motif_metric_displacement", "trumpet", 0.0}},
                      "straight", 0.0, {0.3, 0.4, 0.2, 8, 0.4}, {"tempo 170-200 BPM", "3-2 son clave timeline", "minor seventh chords"}},
                     "jazz", 4, 4, "straight eighths organised by a son-clave timeline", "minor jazz grammar, two bars per chord", "S021"));
    // ------------------------------------------------------------------ classical
    v.push_back(make({"chorale", "Chorale", "Four-part homophonic hymn texture: four-bar phrases ending in cadences, contrary outer voices.",
                      60, 84, 72, {2, "major"}, "phrase1:4,phrase2:4,phrase3:4,phrase4:4,phrase5:4,phrase6:4,phrase7:4,phrase8:4", "classical", 1,
                      {{T::Chords, "vl_contrary_outer", "choir", 0.0}, {T::Bass, "bi_contrary_to_lead", "cello", 0.0},
                       {T::Lead, "search_cadence_target", "choir", 0.0}},
                      "straight", 0.0, {0.3, 0.4, 0.2, 10, 0.7}, {"tempo 60-84 BPM", "four-bar phrases with cadences", "one chord per bar, functional"}},
                     "classical", 4, 4, "even quarter-note chords with phrase-end pauses", "functional major harmony, one chord per bar, cadence per phrase", "S048"));
    v.push_back(make({"baroque_fugue", "Fugal texture", "Imitative exposition, florid counterpoint and a walking continuo-style bass between episodes.",
                      72, 100, 84, {9, "minor"}, "exposition:8,episode1:4,middle:8,episode2:4,final:8", "classical", 1,
                      {{T::Piano, "cnf_fugal_exposition", "acoustic_piano", 0.0}, {T::Strings, "motif_inversion_answer", "strings", 0.0},
                       {T::Bass, "bass_walking", "cello", 0.0}},
                      "straight", 0.0, {0.2, 0.3, 0.2, 6, 0.4}, {"tempo 72-100 BPM", "steady motor rhythm", "minor functional harmony"}},
                     "classical", 4, 4, "steady continuous motion in all voices", "functional minor, one chord per bar", "S001"));
    v.push_back(make({"minuet", "Minuet and trio", "Triple-metre dance in rounded binary strains with a contrasting trio and da capo return.",
                      96, 132, 112, {7, "major"}, "minuet_a:8,minuet_b:8,trio_a:8,trio_b:8,return_a:8,return_b:8", "classical", 1,
                      {{T::Piano, "comp_block", "acoustic_piano", 0.0}, {T::Lead, "phrase_sentence", "violin", 0.0},
                       {T::Bass, "bass_root_fifth", "cello", 0.0}, {T::Strings, "pad_voice_led", "strings", 0.0}},
                      "straight", 0.0, {0.3, 0.4, 0.2, 10, 0.6}, {"3/4 metre, 96-132 BPM", "eight-bar strains", "sentence-structured melody"}},
                     "classical", 3, 4, "moderate 3/4 with downbeat emphasis", "functional major harmony, one chord per bar", "S017"));
    v.push_back(make({"nocturne", "Nocturne", "Slow lyrical piano piece: wide broken-chord left hand under an ornamented right-hand melody, ternary with coda.",
                      50, 72, 60, {1, "major"}, "a1:8,b:8,a2:8,coda:4", "classical", 1,
                      {{T::Piano, "comp_broken", "acoustic_piano", 0.0, "Left hand"}, {T::Lead, "ornamented_phrase", "acoustic_piano", 0.0, "Right hand"}},
                      "straight", 0.0, {0.6, 0.6, 0.4, 25, 0.9}, {"12/8 metre, 50-72 BPM", "broken-chord left hand", "ternary form with coda"}},
                     "classical", 12, 8, "slow 12/8 with flexible expressive timing", "functional major harmony, one chord per bar", "S017"));
    v.push_back(make({"sonata_allegro", "Sonata-allegro", "Exposition with two thematic areas, development and recapitulation: contrary-motion strings, compound-period violin theme.",
                      110, 150, 132, {0, "major"}, "theme1:16,transition:8,theme2:16,closing:8,development:24,recap1:16,recap2:16,coda:8", "classical", 2,
                      {{T::Strings, "vl_register_aware", "strings", 0.0}, {T::Lead, "phrase_compound_period", "violin", 0.0},
                       {T::Bass, "bass_root_fifth", "cello", 0.0}, {T::Winds, "pad_voice_led", "clarinet", 0.5}},
                      "straight", 0.0, {0.3, 0.4, 0.2, 10, 0.6}, {"tempo 110-150 BPM", "exposition-development-recapitulation", "periodic themes"}},
                     "classical", 4, 4, "brisk straight metre", "functional major harmony, two bars per chord", "S017"));
    v.push_back(make({"march", "March", "Duple-metre march in strains with a trio: snare figures, block brass chords, root-fifth bass and a repeated trumpet motif.",
                      104, 124, 116, {10, "major"}, "intro:4,strain1:16,strain2:16,trio1:16,interlude:8,trio2:16", "classical", 2,
                      {{T::Drums, "pc_phrase_boundary_fills", "", 0.0}, {T::Brass, "comp_block", "brass_section", 0.0},
                       {T::Bass, "bass_root_fifth", "cello", 0.0}, {T::Lead, "motif_repetition", "trumpet", 0.0}},
                      "straight", 0.0, {0.2, 0.3, 0.2, 6, 0.3}, {"2/4 metre, 104-124 BPM", "strains and trio", "functional major harmony"}},
                     "classical", 2, 4, "strict 2/4 with fills at phrase boundaries", "functional major harmony, tonic-dominant emphasis", kGP));
    v.push_back(make({"renaissance_polyphony", "Modal polyphony", "Flowing modal counterpoint for voices: species-style lines in imitation over a sustained bass.",
                      60, 90, 72, {2, "dorian"}, "point1:12,point2:12,point3:12,point4:12", "modal", 2,
                      {{T::Lead, "first_species_counterpoint", "choir", 0.0}, {T::Strings, "canon_at_octave", "choir", 0.0},
                       {T::Bass, "bass_pedal", "cello", 0.0}},
                      "straight", 0.0, {0.3, 0.4, 0.3, 10, 0.7}, {"tempo 60-90 BPM", "points of imitation", "dorian modal harmony"}},
                     "classical", 4, 4, "even, unaccented flowing pulse", "dorian modal harmony, two bars per chord", "S001"));
    // ------------------------------------------------------------------ ambient
    v.push_back(make({"dark_ambient", "Dark ambient", "Very slow low drones, evolving sparse strings and a wandering cello line in phrygian minor.",
                      50, 70, 60, {1, "phrygian"}, "emerge:16,drift:32,dissolve:16", "ambient", 8,
                      {{T::Pad, "drone_fifths", "synth_pad", 0.0}, {T::Strings, "pad_evolving_sparse", "strings", 0.0},
                       {T::Lead, "brownian_bridge_melody", "cello", 0.3}},
                      "straight", 0.0, {0.6, 0.5, 0.4, 25, 0.8}, {"tempo 50-70 BPM", "no pulse", "phrygian, eight bars per chord"}},
                     "ambient", 4, 4, "no percussion, no perceptible pulse", "phrygian minor, eight bars per chord", kGP));
    v.push_back(make({"drone_meditation", "Drone meditation", "A sustained open-fifth drone with a slow melody drawn from the harmonic series.",
                      40, 60, 48, {2, "mixolydian"}, "emerge:32,bloom:32,dissolve:32", "modal", 16,
                      {{T::Pad, "drone_fifths", "", 0.0}, {T::Lead, "harmonic_series_melody", "flute", 0.0}},
                      "straight", 0.0, {0.6, 0.5, 0.4, 25, 0.9}, {"tempo 40-60 BPM", "drone throughout", "sixteen bars per chord"}},
                     "ambient", 4, 4, "free time over a constant drone", "mixolydian, sixteen bars per chord", kGP));
    v.push_back(make({"ambient_piano", "Ambient piano", "Spacious piano in a two-voice bell-like technique over soft voice-led pads, lydian colour.",
                      56, 76, 66, {5, "lydian"}, "a1:16,b:16,a2:16,coda:8", "ambient", 4,
                      {{T::Piano, "tintinnabuli", "acoustic_piano", 0.0}, {T::Pad, "pad_voice_led", "synth_pad", 0.0}},
                      "straight", 0.0, {0.6, 0.6, 0.4, 25, 0.9}, {"tempo 56-76 BPM", "sparse sustained piano", "lydian, four bars per chord"}},
                     "ambient", 4, 4, "slow sustained notes, rubato-like humanization", "lydian major, four bars per chord", kGP));
    v.push_back(make({"generative_ambient", "Generative ambient", "Automaton pad texture, phase-shifting arpeggios, a Zipf-weighted flute line and a drone bass.",
                      60, 90, 72, {9, "minor"}, "emerge:16,drift1:32,bloom:32,drift2:32,dissolve:16", "ambient", 4,
                      {{T::Pad, "life_texture", "", 0.0}, {T::Arpeggio, "ax_phase_shift", "arp_synth", 0.0},
                       {T::Lead, "zipf_melody", "flute", 0.3}, {T::Bass, "drone_fifths", "synth_bass", 0.0}},
                      "straight", 0.0, {0.5, 0.5, 0.4, 20, 0.8}, {"tempo 60-90 BPM", "process-driven texture", "minor, four bars per chord"}},
                     "ambient", 4, 4, "slowly phasing arpeggio layers without drums", "consonant minor, four bars per chord", "S054, S058"));
    // ------------------------------------------------------------------ experimental
    v.push_back(make({"serial_twelve_tone", "Twelve-tone serial", "Twelve-tone row and its retrograde inversion in two voices with block chords; harmony is only a backdrop.",
                      72, 108, 88, {0, "minor"}, "a1:16,b:16,a2:16", "classical", 2,
                      {{T::Lead, "twelve_tone_row", "clarinet", 0.0}, {T::Strings, "twelve_tone_retrograde_inversion", "strings", 0.0},
                       {T::Piano, "comp_block", "acoustic_piano", 0.4}},
                      "straight", 0.0, {0.3, 0.4, 0.2, 10, 0.5}, {"tempo 72-108 BPM", "row forms in two voices", "ternary layout"}},
                     "experimental", 4, 4, "straight metre with irregular row-driven rhythm", "pitch material from the row; chords from the minor grammar as backdrop", kGP));
    v.push_back(make({"minimalist_process", "Minimalist process", "Phasing piano patterns, additive melodic process and a pedal bass over long static harmony.",
                      120, 160, 140, {4, "major"}, "process1:32,process2:32,process3:32,process4:32", "ambient", 8,
                      {{T::Piano, "phasing_process", "acoustic_piano", 0.0}, {T::Lead, "additive_process", "flute", 0.0},
                       {T::Bass, "bass_pedal", "cello", 0.0}},
                      "straight", 0.0, {0.1, 0.2, 0.1, 4, 0.2}, {"tempo 120-160 BPM", "audible gradual process", "eight bars per chord"}},
                     "experimental", 4, 4, "steady pulse, patterns drift by phase and addition", "static consonant major, eight bars per chord", "S058, S059"));
    v.push_back(make({"stochastic_sieve", "Stochastic sieve", "Sieve-derived pitch sets, Poisson percussion onsets and Levy-flight string gestures in quintuple metre.",
                      60, 120, 90, {11, "phrygian"}, "cloud1:24,cloud2:24,cloud3:24", "modal", 4,
                      {{T::Lead, "xenakis_sieve", "clarinet", 0.0}, {T::Percussion, "poisson_onsets", "", 0.0},
                       {T::Strings, "levy_flight_melody", "strings", 0.0}},
                      "straight", 0.0, {0.2, 0.3, 0.2, 8, 0.3}, {"5/4 metre, 60-120 BPM", "probabilistic onsets", "phrygian backdrop"}},
                     "experimental", 5, 4, "5/4 with probabilistic (Poisson) onsets", "sieve pitch sets over a phrygian modal backdrop", "S052"));
    v.push_back(make({"fractal_lsystem", "L-system fractal", "Melody, arpeggio and bass each grown from a different L-system over lydian harmony.",
                      80, 120, 100, {7, "lydian"}, "axiom:8,gen1:16,gen2:32,gen3:16", "ambient", 2,
                      {{T::Lead, "lsys_koch_melody", "synth_lead", 0.0}, {T::Arpeggio, "lsys_plant_branching", "arp_synth", 0.0},
                       {T::Bass, "lsys_dragon_turns", "synth_bass", 0.0}},
                      "straight", 0.0, {0.2, 0.3, 0.2, 8, 0.3}, {"tempo 80-120 BPM", "self-similar rhythm", "lydian, two bars per chord"}},
                     "experimental", 4, 4, "self-similar rhythms from rewriting systems", "lydian major backdrop, two bars per chord", "S053"));
    v.push_back(make({"polymetric_additive", "Polymetric additive", "Additive 7/8 riffs, Euclidean drum layers, Stern-Brocot cross-rhythms and grouped bass.",
                      100, 150, 126, {9, "dorian"}, "intro:8,a1:16,b:16,a2:16,outro:8", "modal", 2,
                      {{T::Drums, "euclid_drum_layers", "", 0.0}, {T::Guitar, "additive_meter_riff", "clean_guitar", 0.0},
                       {T::Lead, "is_stern_brocot_polyrhythm", "synth_lead", 0.0}, {T::Bass, "rg_additive_grouping", "synth_bass", 0.0}},
                      "straight", 0.0, {0.2, 0.3, 0.2, 8, 0.3}, {"7/8 metre, 100-150 BPM", "2+2+3 groupings", "dorian modal"}},
                     "experimental", 7, 8, "7/8 additive groupings against cross-rhythms", "dorian modal harmony, two bars per chord", "S021"));
    v.push_back(make({"spectral_drift", "Spectral drift", "Endlessly rising Shepard-style line, Fourier-contour strings and a sustained texture over slow functional harmony.",
                      50, 80, 64, {0, "major"}, "emerge:16,bloom:32,rise:16,dissolve:16", "classical", 4,
                      {{T::Lead, "shepard_ascent", "synth_lead", 0.0}, {T::Pad, "ambient_texture", "synth_pad", 0.0},
                       {T::Strings, "fourier_contour", "strings", 0.3}},
                      "straight", 0.0, {0.4, 0.4, 0.3, 15, 0.7}, {"tempo 50-80 BPM", "no percussion", "slow functional backdrop"}},
                     "experimental", 4, 4, "no pulse emphasis; continuous glissando-like ascent", "functional major backdrop, four bars per chord", kGP));
    // ------------------------------------------------------------------ popular
    v.push_back(make({"funk", "Funk", "Syncopated sixteenth groove: breakbeat drums, syncopated bass, ghost-note guitar and complementary brass stabs on a dorian vamp.",
                      95, 115, 104, {4, "dorian"}, "intro:4,verse1:16,chorus1:8,verse2:16,chorus2:8,bridge:8,vamp:16,outro:4", "modal", 4,
                      {{T::Drums, "drums_breakbeat", "", 0.0}, {T::Bass, "bass_syncopated", "electric_bass", 0.0},
                       {T::Guitar, "gv_ghost_variation", "clean_guitar", 0.0}, {T::Brass, "rg_complementary", "brass_section", 0.55}},
                      "swing_16th", 0.5, {0.3, 0.5, 0.2, 10, 0.4}, {"tempo 95-115 BPM", "dense syncopated 16ths, moderate swing", "dorian one-chord vamps"}},
                     "popular", 4, 4, "syncopated 16ths with ghost notes and moderate swing", "dorian vamp, four bars per chord", "S020"));
    v.push_back(make({"boom_bap", "Boom-bap", "Sample-style hip-hop beat with heavy swing, root-fifth bass, block keyboard chords and a sparse hook melody.",
                      84, 96, 90, {9, "minor"}, "intro:4,verse1:16,hook1:8,verse2:16,hook2:8,verse3:16,hook3:8,outro:4", "jazz", 2,
                      {{T::Drums, "pc_breakbeat_variation", "", 0.0}, {T::Bass, "bass_root_fifth", "synth_bass", 0.0},
                       {T::Piano, "comp_block", "electric_piano", 0.0}, {T::Lead, "motif_repetition", "flute", 0.5}},
                      "mpc_58", 0.75, {0.3, 0.4, 0.2, 10, 0.3}, {"tempo 84-96 BPM", "heavy MPC-style swing", "looped minor seventh chords"}},
                     "popular", 4, 4, "strong MPC-style 16th swing, kick and snare backbeat", "minor seventh chords from the jazz grammar, two bars per chord", kGP));
    // ------------------------------------------------------------------ MG-635 popular-song presets
    // Conventions cite the research register (docs/lab/engineering/research/studio-research-notes.md maps each one to its locator).
    // Bands are attached by attachPopularSongBands() from the calibration recorded in .autonomy/evidence/MG-635/.
    v.push_back(make({"pop", "Pop", "Verse-prechorus-chorus song: backbeat drums, root-fifth bass, broken piano chords, a pad that thickens the choruses and a repeated hook melody.",
                      96, 124, 112, {0, "major"}, "intro:4,verse1:16,prechorus1:8,chorus1:16,verse2:16,prechorus2:8,chorus2:16,bridge:8,chorus3:16,outro:4", "pop", 1,
                      {{T::Drums, "drums_rock", "", 0.3}, {T::Bass, "bass_root_fifth", "electric_bass", 0.0},
                       {T::Piano, "comp_broken", "acoustic_piano", 0.0}, {T::Pad, "pad_voice_led", "synth_pad", 0.45},
                       {T::Lead, "motif_repetition", "synth_lead", 0.0}},
                      "straight", 0.0, {0.3, 0.4, 0.2, 10, 0.5},
                      {"tempo 96-124 BPM", "verse, prechorus, chorus and bridge; the chorus is thicker and higher (S1257)",
                       "diatonic major with frequent IV, one chord per bar (S1258)", "a short hook motif repeated in every chorus"}},
                     "popular", 4, 4, "straight backbeat, snare on two and four, eighth-note bass", "diatonic major grammar, IV and vi colour, one chord per bar",
                     "S1257; S1258"));
    v.push_back(make({"rock", "Rock", "Guitar-band song: straight rock backbeat, an octave bass under a repeated guitar chord figure, a call-and-response lead and a solo section.",
                      100, 140, 120, {4, "major"}, "intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,solo:16,chorus3:16,outro:8", "pop", 1,
                      {{T::Drums, "drums_rock", "", 0.0}, {T::Bass, "bass_octave", "electric_bass", 0.0},
                       {T::Guitar, "comp_ostinato", "clean_guitar", 0.0}, {T::Lead, "call_response", "clean_guitar", 0.3}},
                      "straight", 0.0, {0.4, 0.5, 0.2, 12, 0.5},
                      {"tempo 100-140 BPM", "verse-chorus form with a solo before the last chorus (S1257)",
                       "major-key grammar where IV most often precedes the tonic (S1258, S1121)", "the lead may stand apart from the chords in verses (S1120)"}},
                     "popular", 4, 4, "straight backbeat played as a live band, bass following the kick", "diatonic major with strong IV-I motion, one chord per bar",
                     "S1258; S1121; S1120; S1257"));
    v.push_back(make({"lofi_hiphop", "Lo-fi hip-hop", "Slow, sparse loop-based beat: lightly swung breakbeat drums, a laid-back bass, a seventh-chord electric piano loop and a sparse falling melody.",
                      60, 84, 74, {5, "major"}, "intro:4,loop1:16,loop2:16,break:8,loop3:16,outro:4", "jazz", 1,
                      {{T::Drums, "drums_breakbeat", "", 0.3}, {T::Bass, "gv_laid_back_bass", "electric_bass", 0.0},
                       {T::Piano, "comp_comping", "electric_piano", 0.0}, {T::Lead, "contour_descending", "clean_guitar", 0.5}},
                      "swing_16th", 0.25, {0.5, 0.5, 0.3, 15, 0.6},
                      {"tempo 60-84 BPM with sparse drums (S1250)", "light sixteenth swing near 1.2:1 (S1252)",
                       "relaxed, off-grid placement (S1253)", "a short seventh-chord loop, one chord per bar"}},
                     "popular", 4, 4, "slow breakbeat with light sixteenth swing and relaxed placement", "seventh chords from the jazz grammar in a short repeating loop",
                     "S1250; S1251; S1252; S1253"));
    v.push_back(make({"rnb", "R&B", "Slow groove song: laid-back drums, ghost-note electric piano, an anticipating bass, extended-chord loops, strings in the choruses and an ornamented lead.",
                      60, 100, 80, {3, "major"}, "intro:4,verse1:16,chorus1:16,verse2:16,chorus2:16,bridge:8,chorus3:16,outro:8", "jazz", 1,
                      {{T::Drums, "drums_broken_beat", "", 0.0}, {T::Bass, "bi_syncopated_anticipation", "electric_bass", 0.0},
                       {T::Piano, "gv_ghost_variation", "electric_piano", 0.0}, {T::Strings, "pad_voice_led", "strings", 0.45},
                       {T::Lead, "ornamented_phrase", "synth_lead", 0.0}},
                      "laid_back", 0.25, {0.5, 0.5, 0.3, 14, 0.6},
                      {"tempo 60-100 BPM", "short loops of extended chords over an independent bass (S1256)",
                       "elastic, laid-back placement (S1253)", "strings thicken the choruses"}},
                     "popular", 4, 4, "laid-back groove with ghost notes and an anticipating bass", "seventh and extended chords from the jazz grammar, one chord per bar",
                     "S1256; S1253"));
    v.push_back(make({"trap", "Trap", "Sparse half-time beat at a doubled tempo: snare on beat three, a triplet percussion layer, long sub-bass notes, a dark minor ostinato and a short lead.",
                      130, 160, 140, {1, "minor"}, "intro:8,hook1:16,verse1:16,hook2:16,verse2:16,hook3:16,outro:8", "pop", 2,
                      {{T::Drums, "drums_half_time", "", 0.0}, {T::Percussion, "rg_hemiola", "", 0.3},
                       {T::Bass, "bass_pedal", "synth_bass", 0.0}, {T::Chords, "comp_ostinato", "electric_piano", 0.0},
                       {T::Lead, "contour_inverted_arch", "synth_lead", 0.4}},
                      "straight", 0.0, {0.1, 0.2, 0.1, 4, 0.2},
                      {"programmed 130-160 BPM, felt at half speed with the snare on beat three (S1254)", "triplet figures over the grid, no swing (S1254, S1255)",
                       "close to quantized timing (S1253)", "sparse, slow-feeling beat (S1255)"}},
                     "popular", 4, 4, "half-time snare at a doubled tempo, straight grid with triplet figures", "natural minor, two bars per chord, dark static loop",
                     "S1254; S1255; S1253"));
    // ------------------------------------------------------------------ MG-3743 heavy presets (general genre traits only)
    v.push_back(make({"industrial_metal", "Industrial metal", "Mechanical heavy song: a machine-tight four-on-the-floor kit, a metallic percussion layer, a static low synth-bass pedal, a distorted guitar ostinato and a short synth hook.",
                      100, 150, 128, {4, "phrygian"}, "intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,breakdown:8,chorus3:16,outro:8", "modal", 4,
                      {{T::Drums, "drums_four_on_floor", "", 0.0}, {T::Percussion, "euclid_drum_layers", "", 0.3},
                       {T::Bass, "bass_pedal", "synth_bass", 0.0}, {T::Guitar, "comp_ostinato", "distortion_guitar", 0.0},
                       {T::Lead, "motif_repetition", "synth_lead", 0.6}},
                      "straight", 0.0, {0.1, 0.2, 0.1, 4, 0.2},
                      {"tempo 100-150 BPM", "drum-machine pulse with close to quantized timing", "a static low pedal under a distorted guitar ostinato",
                       "phrygian colour, four bars per chord", "a breakdown before the last chorus"}},
                     "electronic", 4, 4, "machine-tight four-on-the-floor with a metallic percussion layer", "static phrygian harmony, four bars per chord", kGP));
    v.push_back(make({"metal", "Metal", "Fast heavy band song: straight rock drums, a low root-fifth picked bass, a distorted guitar riff, an overdriven lead riff and a solo section.",
                      100, 180, 150, {4, "minor"}, "intro:8,riff:8,verse1:16,chorus1:16,verse2:16,chorus2:16,solo:16,chorus3:16,outro:8", "modal", 2,
                      {{T::Drums, "drums_rock", "", 0.0}, {T::Bass, "bass_root_fifth", "picked_bass", 0.0},
                       {T::Guitar, "comp_ostinato", "distortion_guitar", 0.0}, {T::Lead, "additive_meter_riff", "overdriven_guitar", 0.3}},
                      "straight", 0.0, {0.2, 0.3, 0.1, 6, 0.3},
                      {"tempo 100-180 BPM", "fast straight drums", "low minor riffs on distorted guitars", "a solo section before the last chorus"}},
                     "popular", 4, 4, "fast straight rock drums with the bass on the kick", "natural minor riffs, two bars per chord", kGP));
    attachPopularSongBands(v);
    return v;
}

std::string formSignature(const GenrePreset& p) {
    auto f = p.form.find(':') != std::string::npos ? parseForm(p.form) : formTemplate(p.form);
    if (!f) return "invalid";
    int total = 0;
    for (const auto& s : f.value()) total += s.bars;
    return std::to_string(f.value().size()) + "x" + std::to_string(total);
}

}  // namespace

const std::vector<GenreProfile>& genreProfiles() {
    static const std::vector<GenreProfile> all = [] {
        auto v = historicalProfiles();
        for (auto& g : newProfiles()) v.push_back(std::move(g));
        return v;
    }();
    return all;
}

const std::vector<std::string>& genreProfileIds() {
    static const std::vector<std::string> ids = [] {
        std::vector<std::string> out;
        for (const auto& g : genreProfiles()) out.push_back(g.preset.id);
        return out;
    }();
    return ids;
}

Result<GenreProfile> findGenreProfile(const std::string& id) {
    for (const auto& g : genreProfiles())
        if (g.preset.id == id) return g;
    return Result<GenreProfile>::fail("song.unknown_preset", "unknown genre preset '" + id + "'");
}

const std::vector<std::string>& genreFamilies() {
    static const std::vector<std::string> f = {"electronic", "acoustic", "jazz", "classical", "ambient", "experimental", "popular"};
    return f;
}

std::vector<std::string> genreDescriptor(const GenreProfile& g) {
    const auto& p = g.preset;
    std::vector<std::string> roles;
    std::string drum = "none", bass = "none", melodic;
    for (const auto& r : p.roles) {
        roles.push_back(roleName(r.role));
        if (r.role == TrackRole::Drums && drum == "none") drum = r.strategy;
        if (r.role == TrackRole::Bass && bass == "none") bass = r.strategy;
    }
    auto lead = std::find_if(p.roles.begin(), p.roles.end(), [](const RoleSpec& r) { return r.role == TrackRole::Lead; });
    if (lead == p.roles.end())
        lead = std::find_if(p.roles.begin(), p.roles.end(), [](const RoleSpec& r) { return r.role != TrackRole::Drums && r.role != TrackRole::Bass; });
    melodic = lead == p.roles.end() ? "none" : lead->strategy;
    std::sort(roles.begin(), roles.end());
    std::string roleSet;
    for (const auto& r : roles) roleSet += (roleSet.empty() ? "" : "+") + r;
    std::ostringstream groove;
    groove << p.groove << "@" << std::round(p.grooveAmount * 4.0) / 4.0;
    return {g.family,
            std::to_string(g.meterNumerator) + "/" + std::to_string(g.meterDenominator),
            std::to_string(static_cast<int>(std::floor(p.tempoDefault / 20.0))),
            groove.str(),
            p.grammar,
            p.defaultKey.scale,
            std::to_string(p.barsPerChord),
            formSignature(p),
            roleSet,
            drum,
            bass,
            melodic};
}

int descriptorHamming(const GenreProfile& a, const GenreProfile& b) {
    auto x = genreDescriptor(a), y = genreDescriptor(b);
    int d = 0;
    for (std::size_t i = 0; i < x.size(); ++i) d += x[i] != y[i];
    return d;
}

ComposeRequest profileRequest(const GenreProfile& p, std::uint64_t seed) {
    ComposeRequest r;
    r.title = p.preset.name;
    r.preset = p.preset.id;
    r.tempo = p.preset.tempoDefault;
    r.key = p.preset.defaultKey;
    r.meterNumerator = p.meterNumerator;
    r.meterDenominator = p.meterDenominator;
    r.seed = seed;
    return r;
}

}  // namespace mg::gen
