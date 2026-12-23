// MG-3593 (chart_check, design v2 F1): stable codes and severities for the MG Chart reader's and expansion's
// diagnostics. The wording stays the builder's (parity, MG-3570); this one ordered table maps each fixed wording to a
// code. A code or severity change is a new check rules version (kCheckRules in chart_check.h).
#include <string_view>

#include "midigenesis/mgl/chart.h"

namespace mg::chart {

const char* severityName(Severity s) {
    switch (s) {
        case Severity::Error: return "error";
        case Severity::Warning: return "warning";
        case Severity::Note: return "note";
    }
    return "error";
}

const char* phaseName(Phase p) {
    switch (p) {
        case Phase::Read: return "read";
        case Phase::Expand: return "expand";
        case Phase::Check: return "check";
    }
    return "read";
}

namespace {

enum class Match { Prefix, Contains };

struct Rule {
    Match match;
    const char* text;
    const char* code;
    Severity severity;
};

constexpr Severity E = Severity::Error;
constexpr Severity W = Severity::Warning;
constexpr Severity N = Severity::Note;

// Reader wordings (src/mgl/chart_reader.cpp), first match wins: longer and more specific wordings come first.
constexpr Rule kRead[] = {
    // MG-3599 (version 2 only; version-1 text never produces these wordings)
    {Match::Prefix, "CHART: ", "chart.version.unknown", E},
    {Match::Prefix, "CHORDS: cannot read the chord", "chart.chords.symbol", E},
    {Match::Prefix, "CHORDS: two chords", "chart.chords.overlap", E},
    {Match::Prefix, "CHORDS: ", "chart.chords.bars", E},
    {Match::Prefix, "note: KEY needs the notes of the scale", "chart.note.key_scale", N},
    {Match::Prefix, "note: own part ", "chart.note.own_part_lane", N},
    {Match::Prefix, "note: sound changes are not used", "chart.note.program", N},
    // MG-3695: CHART 3 only, a SOUND or PROGRAM line that writes nothing into the MIDI.
    {Match::Prefix, "warning: SOUND writes nothing", "chart.directive.no_effect", W},
    {Match::Prefix, "warning: PROGRAM writes nothing", "chart.directive.no_effect", W},
    {Match::Prefix, "note: ", "chart.note.other", N},
    {Match::Prefix, "no END OF SONG line", "chart.syntax.truncated", E},
    {Match::Prefix, "cannot read this line (", "chart.syntax.line", E},
    {Match::Prefix, "cannot read the place", "chart.syntax.place", E},
    {Match::Prefix, "cannot read note '", "chart.syntax.note", E},
    {Match::Prefix, "cannot read the note ", "chart.syntax.note", E},
    {Match::Prefix, "cannot read ", "chart.syntax.note", E},
    {Match::Prefix, "note out of range: ", "chart.range.midi_note", E},
    {Match::Prefix, "not a number: ", "chart.syntax.number", E},
    {Match::Prefix, "unknown option '", "chart.syntax.option", E},
    {Match::Prefix, "metre should look like", "chart.syntax.metre", E},
    {Match::Prefix, "tempo out of range", "chart.range.tempo", E},
    {Match::Prefix, "SWING is 45 to 75", "chart.range.swing", E},
    {Match::Prefix, "PART lines are not used here", "chart.dialect.part_line", E},
    {Match::Prefix, "line outside a PAT or SECTION", "chart.syntax.outside", E},
    {Match::Prefix, "unknown lane ", "chart.lane.unknown", E},
    {Match::Prefix, "PAT needs a name and a known lane", "chart.lane.unknown", E},
    {Match::Contains, " is not a lane for a copy of ", "chart.lane.copy_kind", E},
    {Match::Prefix, "G lines are for", "chart.lane.line_kind", E},
    {Match::Prefix, "M lines are for", "chart.lane.line_kind", E},
    {Match::Prefix, "S lines are for", "chart.lane.line_kind", E},
    {Match::Prefix, "A lines are for", "chart.lane.line_kind", E},
    {Match::Prefix, "unknown drum", "chart.instrument.unknown_drum", E},
    {Match::Prefix, "values go from 0 to 127", "chart.range.value", E},
    {Match::Prefix, "PUMP is 0 to 127", "chart.range.value", E},
    {Match::Prefix, "a derived lane looks like", "chart.syntax.derive", E},
    {Match::Prefix, "steps= needs a KEY line", "chart.reference.key_missing", E},
    {Match::Prefix, "no pattern called ", "chart.reference.unknown_pattern", E},
    {Match::Contains, " exists already", "chart.reference.duplicate_pattern", E},
    {Match::Prefix, "late= is -50 to 50", "chart.range.late", E},
    {Match::Prefix, "unit and len must be above 0", "chart.range.unit", E},
    {Match::Prefix, "bar out of range", "chart.range.bars", E},
    {Match::Prefix, "BARS out of range", "chart.range.bars", E},
    {Match::Prefix, "bars out of range", "chart.range.bars", E},
    {Match::Contains, ", but there are only ", "chart.range.bars", E},
    {Match::Contains, " needs 4 numbers", "chart.syntax.control", E},
    {Match::Contains, " needs 3 numbers", "chart.syntax.control", E},
    {Match::Contains, " needs 5 numbers", "chart.syntax.control", E},
    {Match::Prefix, "drum grids use only", "chart.syntax.grid_char", E},
    {Match::Prefix, "this grid uses only", "chart.syntax.grid_char", E},
    {Match::Prefix, "anvil grids use only", "chart.syntax.grid_char", E},
    {Match::Prefix, "too long", "chart.range.length", E},
    {Match::Prefix, "unknown pattern line '", "chart.syntax.unknown_word", E},
    {Match::Prefix, "unknown word: ", "chart.syntax.unknown_word", E},
    {Match::Prefix, "G needs 'grid : notes'", "chart.syntax.grid", E},
    {Match::Prefix, "no rests in the note list", "chart.syntax.grid_notes", E},
    {Match::Prefix, "no notes given", "chart.syntax.grid_notes", E},
    {Match::Prefix, "the last note has no length", "chart.syntax.melody", E},
    {Match::Prefix, "length must be above 0", "chart.syntax.melody", E},
    {Match::Prefix, "step or length", "chart.syntax.exact", E},
    {Match::Prefix, "SECTION needs", "chart.syntax.section", E},
    {Match::Prefix, "TEMPO bar speed", "chart.syntax.tempo", E},
    {Match::Prefix, "nothing to play", "chart.syntax.use", E},
    {Match::Prefix, "fade should look like", "chart.syntax.fade", E},
    // C4 bookkeeping: the written chart and the built music disagree.
    // MG-4253: the one code with two severities: filled with rests, or refused (ReadOptions::wholeDrumRows).
    {Match::Prefix, "the drum row stops inside a bar: ", "chart.count.bar_steps", W},
    {Match::Contains, " hits but ", "chart.count.hits_notes", E},
    {Match::Prefix, "drum row has ", "chart.count.bar_steps", E},
    {Match::Contains, " steps long, bars here have ", "chart.count.bar_fill", E},
};

// Expansion wordings (src/mgl/chart_expand.cpp): the builder's remarks; it built the song anyway.
constexpr Rule kExpand[] = {
    {Match::Prefix, "note: KIT over removes ", "chart.note.over_kit", N},  // MG-4187, before the generic "note: " row
    {Match::Prefix, "note: LAYER into ", "chart.note.layer_skipped", N},  // MG-4187
    {Match::Prefix, "note: ", "chart.note.overlap", N},
    {Match::Contains, " sixteenths, the section ", "chart.count.metre_mismatch", W},
    {Match::Contains, ": no notes start in bar ", "chart.note.empty_bars", N},
    {Match::Contains, " is pushed before the song's start by late=", "chart.note.early_start", N},  // MG-4037
    {Match::Contains, " is never used", "chart.reference.unused_pattern", W},
    {Match::Prefix, "LAYER names a section ", "chart.reference.unknown_section", E},
    {Match::Contains, " zero-length notes written (", "chart.write.zero_length_note", W},  // MG-3726
};

bool matches(const Rule& r, std::string_view m) {
    const std::string_view t(r.text);
    return r.match == Match::Prefix ? m.substr(0, t.size()) == t : m.find(t) != std::string_view::npos;
}

}  // namespace

void classifyDiagnostic(Diagnostic& d) {
    const std::string_view m(d.message);
    if (d.phase == Phase::Expand) {
        for (const auto& r : kExpand)
            if (matches(r, m)) {
                d.code = r.code;
                d.severity = r.severity;
                return;
            }
        d.code = "chart.expand.other";
        d.severity = Severity::Warning;
        return;
    }
    for (const auto& r : kRead)
        if (matches(r, m)) {
            d.code = r.code;
            d.severity = r.severity;
            return;
        }
    d.code = "chart.read.other";
    d.severity = Severity::Error;
}

}  // namespace mg::chart
