// MG-3327: see preview_outcomes.h.
#include "midigenesis/orchestration/preview_outcomes.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

namespace mg::orch {
namespace {

using HeardNote = std::tuple<int, Rational, Rational, int, int>;      // channel, start, length (quarter notes), pitch, velocity
using HeardValue = std::tuple<int, Rational, int>;                    // channel, start, program
using HeardControl = std::tuple<int, Rational, int, int, int>;        // channel, start, kind, number, value

// Everything heard, in a form that does not depend on the resolution or on which track holds an event.
struct Heard {
    std::vector<HeardNote> notes;
    std::vector<std::pair<Rational, std::uint32_t>> tempo;
    std::vector<HeardValue> programs;
    std::vector<HeardControl> controls;
    std::vector<std::string> sysex;
    bool operator==(const Heard&) const = default;
};

// Controllers whose order at one place matters (bank select, data entry and the parameter numbers) share one kind; every other
// controller is a kind of its own, so the order of two different controllers at one place makes no difference.
int controlKind(const ControlEvent& e) {
    constexpr int kOrdered = -1;
    if (e.type != ControlType::ControlChange) return 1000 * static_cast<int>(e.type) + (e.type == ControlType::PolyPressure ? e.a : 0);
    const bool ordered = e.a == 0 || e.a == 32 || e.a == 6 || e.a == 38 || (e.a >= 96 && e.a <= 101);
    return ordered ? kOrdered : e.a;
}

Heard heardOf(const PreviewInput& in) {
    const Composition& c = *in.song;
    Heard h;
    for (const auto& t : c.tracks) {
        if (t.muted) continue;
        for (const auto& n : t.notes)
            if (n.velocity > 0) h.notes.emplace_back(t.channel, c.timeMap.tickToQuarters(n.start), c.timeMap.tickToQuarters(n.duration), n.pitch, n.velocity);
    }
    std::sort(h.notes.begin(), h.notes.end());

    std::uint32_t tempo = 0;
    for (const auto& t : c.timeMap.tempos())
        if (t.microsPerQuarter != tempo) h.tempo.emplace_back(c.timeMap.tickToQuarters(t.tick), tempo = t.microsPerQuarter);

    std::set<int> channels;  // a channel without a heard note is not heard
    for (const auto& n : h.notes) channels.insert(std::get<0>(n));
    for (const int channel : channels) {
        std::vector<std::pair<Tick, int>> programs;
        for (const auto& t : c.tracks) {
            if (t.muted || t.channel != channel) continue;
            // As the MIDI export writes it: a program change at the start replaces the track's program.
            const bool own = std::any_of(t.controls.begin(), t.controls.end(), [](const ControlEvent& e) { return e.type == ControlType::ProgramChange && e.tick == 0; });
            if (!own && (!t.notes.empty() || t.program != 0)) programs.emplace_back(0, t.program);
            for (const auto& e : t.controls) {
                if (e.type == ControlType::ProgramChange) programs.emplace_back(e.tick, e.a);
                else h.controls.emplace_back(channel, c.timeMap.tickToQuarters(e.tick), controlKind(e), e.type == ControlType::ChannelPressure ? 0 : e.a, e.b);
            }
        }
        std::stable_sort(programs.begin(), programs.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::optional<int> now;
        for (const auto& [tick, program] : programs)
            if (now != program) h.programs.emplace_back(channel, c.timeMap.tickToQuarters(tick), *(now = program));
    }
    std::stable_sort(h.controls.begin(), h.controls.end(), [](const HeardControl& a, const HeardControl& b) {
        return std::tie(std::get<0>(a), std::get<1>(a), std::get<2>(a)) < std::tie(std::get<0>(b), std::get<1>(b), std::get<2>(b));
    });
    if (in.file) h.sysex = in.file->sysex;
    return h;
}

std::vector<std::string> changedIn(const Heard& a, const Heard& b) {
    std::vector<std::string> out;
    if (a.notes != b.notes) out.push_back("notes");
    if (a.tempo != b.tempo) out.push_back("tempo");
    if (a.programs != b.programs) out.push_back("programs");
    if (a.controls != b.controls || a.sysex != b.sysex) out.push_back("controllers");
    return out;
}

// Names, texts, sections, key and time signatures: what a reader sees and nobody hears.
bool metadataDiffers(const PreviewInput& a, const PreviewInput& b) {
    const auto meters = [](const Composition& c) {
        std::vector<std::tuple<int, int, int>> out;
        for (const auto& m : c.timeMap.meters()) out.emplace_back(m.bar, m.numerator, m.denominator);
        return out;
    };
    const auto names = [](const Composition& c) {
        std::vector<std::string> out;
        for (const auto& t : c.tracks) out.push_back(t.name);
        return out;
    };
    const auto sections = [](const Composition& c) {
        std::vector<std::tuple<std::string, int, int>> out;
        for (const auto& s : c.sections) out.emplace_back(s.label, s.startBar, s.bars);
        return out;
    };
    const Composition &x = *a.song, &y = *b.song;
    const bool files = a.file && b.file;  // the title of a file without a name is its file name, so the texts decide
    if ((!files && x.title != y.title) || names(x) != names(y) || meters(x) != meters(y) || sections(x) != sections(y)) return true;
    if (!(x.key == y.key) || x.keyDeclared != y.keyDeclared || x.keyChanges != y.keyChanges) return true;
    return files && a.file->texts != b.file->texts;
}

std::string textOf(const OutcomeReport& r) {
    std::string out;
    int number = 0;
    for (const auto& p : r.previews) {
        out += std::to_string(++number) + ". " + p.name + ": " + p.label;
        if (p.refusal) out += " ([" + p.refusal->code + "] " + p.refusal->message + ")";
        for (std::size_t i = 0; i < p.changedIn.size(); ++i) out += (i ? ", " : " in ") + p.changedIn[i];
        if (p.metadataDiffers) out += "; names or texts differ, which is not heard";
        out += "\n";
        for (const auto& e : p.engines)
            for (const auto& s : e.swaps) out += "  " + gen::engineSwapText(s) + "\n";
    }
    if (r.insufficient) out += "Fewer than two previews have notes, so nothing was compared.\n";
    return out;
}

}  // namespace

OutcomeReport labelPreviews(const std::vector<PreviewInput>& inputs, std::uint64_t seed) {
    OutcomeReport r;
    r.seed = seed;
    std::vector<Heard> outputs;  // the distinct ones
    Heard reference;
    int withNotes = 0;
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        const PreviewInput& in = inputs[i];
        PreviewRow row;
        row.name = in.name;
        row.kind = in.kind;
        row.engines = in.engines;
        if (!in.song) {
            row.label = "unavailable";
            row.refusal = in.refusal ? *in.refusal : Error{"preview.no_song", "the preview gave no song and no reason"};
            r.previews.push_back(std::move(row));
            continue;
        }
        Heard h = heardOf(in);
        row.notes = h.notes.size();
        if (h.notes.empty()) {
            row.label = "silent";
            r.previews.push_back(std::move(row));
            continue;
        }
        ++withNotes;
        auto it = std::find(outputs.begin(), outputs.end(), h);
        row.group = static_cast<int>(it - outputs.begin()) + 1;
        if (it == outputs.end()) outputs.push_back(h);
        if (!r.reference) {
            r.reference = i;
            reference = std::move(h);
            row.label = "reference";
        } else {
            row.changedIn = changedIn(reference, h);
            row.label = row.changedIn.empty() ? "identical" : "changed";
            row.metadataDiffers = metadataDiffers(inputs[*r.reference], in);
        }
        r.previews.push_back(std::move(row));
    }
    r.distinctOutputs = static_cast<int>(outputs.size());
    r.insufficient = withNotes < 2;
    return r;
}

Json toJson(const OutcomeReport& r) {
    Json out = Json::object();
    out["schema"] = "mg.preview.outcomes/1";
    out["seed"] = Json(r.seed);
    out["reference"] = r.reference ? Json(static_cast<std::int64_t>(*r.reference) + 1) : Json();
    std::map<std::string, int> counts{{"reference", 0}, {"identical", 0}, {"changed", 0}, {"silent", 0}, {"unavailable", 0}};
    Json rows = Json::array();
    for (const auto& p : r.previews) {
        ++counts[p.label];
        Json row = Json::object();
        row["name"] = p.name;
        row["kind"] = p.kind;
        row["label"] = p.label;
        row["notes"] = p.refusal ? Json() : Json(static_cast<std::int64_t>(p.notes));
        row["group"] = p.group ? Json(*p.group) : Json();
        row["metadata_differs"] = p.metadataDiffers;
        row["refusal"] = Json();
        if (p.refusal) {
            row["refusal"] = Json::object();
            row["refusal"]["code"] = p.refusal->code;
            row["refusal"]["message"] = p.refusal->message;
        }
        Json layers = Json::array();
        for (const auto& l : p.changedIn) layers.push(l);
        row["changed_in"] = std::move(layers);
        Json engines = Json::array();
        for (const auto& e : p.engines) {
            Json one = Json::object();
            one["track"] = e.track;
            one["declared"] = e.declared.empty() ? Json() : Json(e.declared);
            Json swaps = Json::array();
            for (const auto& s : e.swaps) {
                Json j = Json::object();
                j["section"] = s.section;
                j["from_bar"] = s.fromBar;
                j["to_bar"] = s.toBar;
                j["asked"] = s.asked;
                j["played"] = s.played.empty() ? Json() : Json(s.played);
                j["silent"] = s.played.empty();
                j["code"] = s.code;
                j["reason"] = s.reason;
                swaps.push(std::move(j));
            }
            one["swaps"] = std::move(swaps);
            engines.push(std::move(one));
        }
        row["engines"] = std::move(engines);
        rows.push(std::move(row));
    }
    out["previews"] = std::move(rows);
    Json summary = Json::object();
    for (const auto& [label, n] : counts) summary[label] = n;
    summary["distinct_outputs"] = r.distinctOutputs;
    summary["insufficient"] = r.insufficient;
    out["summary"] = std::move(summary);
    out["text"] = textOf(r);
    return out;
}

}  // namespace mg::orch
