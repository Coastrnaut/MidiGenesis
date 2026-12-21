// MG-3615 (F08) audited parameter units, included by catalog_metadata.cpp inside namespace mg::gen.
// unitsByName: the unit every strategy uses for a parameter name. unitOverrides: "strategy.param" where one strategy
// uses the same name with another unit. A name missing from both reads "unspecified" and fails catalog.f10_metadata.
namespace {
const std::map<std::string, std::string>& unitsByName() {
    static const std::map<std::string, std::string> units{
        {"a", "count (pulses per cycle)"},
        {"amount", "fraction 0..1"},
        {"ascending", "switch 0/1"},
        {"b", "count (pulses per cycle)"},
        {"cadence_on_chord", "switch 0/1"},
        {"chord_snap", "switch 0/1"},
        {"density", "notes per beat"},
        {"density_level", "level 0..1 (below 0 = off)"},
        {"depth", "count (recursion levels)"},
        {"energy", "level 0..1"},
        {"energy_velocity", "switch 0/1"},
        {"evolve", "probability"},
        {"figure_len", "count (notes)"},
        {"focal_position", "fraction of the phrase"},
        {"gate", "fraction of the step"},
        {"harmonicity", "weight ratio (chord tone : other)"},
        {"hat", "count (pulses per cycle)"},
        {"imag", "map parameter (imaginary part)"},
        {"kick", "count (pulses per cycle)"},
        {"leap_rate", "probability"},
        {"length", "count (notes)"},
        {"long_bias", "probability"},
        {"max_leap", "semitones"},
        {"max_step", "scale degrees"},
        {"motion", "semitones"},
        {"noise", "cost weight 0..1"},
        {"pedal", "switch 0/1 (tonic below 0.5, dominant from 0.5)"},
        {"phrase_bars", "bars"},
        {"pulses", "count (pulses per cycle)"},
        {"r", "map parameter"},
        {"rate", "onsets per beat"},
        {"register", "fraction of the register"},
        {"rest", "probability"},
        {"rules", "variant index (rule set 1 or 2)"},
        {"seq_step", "scale degrees"},
        {"sevenths", "probability"},
        {"spacing", "fraction 0..1 (close..open)"},
        {"span", "scale degrees"},
        {"statement_beats", "beats"},
        {"statements", "count (statements per phrase)"},
        {"step", "semitones"},
        {"surprises", "count (notes per two-bar phrase)"},
        {"step_bars", "bars"},
        {"swing", "fraction 0..1"},
        {"temperature", "softmax temperature"},
        {"unit_bars", "bars"},
        {"variant", "variant index"},
        {"variety", "count (distinct interval sizes)"},
        {"velocity", "scale factor (1 = unchanged)"},
        {"voices", "count (voices)"},
        {"window", "count (notes)"},
        {"window_bars", "bars"},
    };
    return units;
}
const std::map<std::string, std::string>& unitOverrides() {
    static const std::map<std::string, std::string> units{
        {"hp_modal_interchange.rate", "probability"},
        {"hp_secondary_dominant_chain.length", "count (chords)"},
        // Music P7 sensitivity run: a fractional variant gave no distinct output (the figure reads round(variant)).
        {"ra_reversible_palindrome.exact_retrograde", "switch (0 bar-order mirror, 1 exact note retrograde)"},  // MG-3788
        {"rg_hemiola.variant", "variant index (whole number; Music P7: fractions gave no distinct output)"},
        {"zipf_melody.rhythm", "choice (0 steady eighths, 1 Zipf note values, 2 long-short)"},  // MG-3787
    };
    return units;
}
// MG-1545 control effects on the generator surface: the note fields a parameter is declared to change when the
// strategy generates (catalog --control and MCP generator control compare their measurement with this when no
// declaration is given). A profile's existing-part edit fields (performance_edit) are a different surface.
const std::map<std::string, std::string>& controlEffectsByParam() {
    static const std::map<std::string, std::string> effects{
        // MG-3788: the exact retrograde replaces the second half by mirrored first-half notes, so its attacks, lengths,
        // pitches and accents all change; on an odd bar count the middle bar is mirrored too, so the count can change.
        {"ra_reversible_palindrome.exact_retrograde", "count duration onset pitch velocity"},
        // Music P9: variant picks which grouping comes first, so the generated figure moves its attacks (onset,
        // duration), its chord tones (pitch) and its accents (velocity). Existing-part edits stay duration velocity.
        {"rg_hemiola.variant", "duration onset pitch velocity"},
        // MG-3787: the rhythm choice moves every attack after the first (onset, duration); the same degree sequence then
        // falls at other times, so the pitch and accent heard at a given time change too, and
        // longer values fill the span with fewer notes (count).
        {"zipf_melody.rhythm", "count duration onset pitch velocity"},
    };
    return effects;
}
}  // namespace
