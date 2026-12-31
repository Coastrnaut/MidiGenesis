// MG-3589: verb requests, chart staleness and the whole-score event diff (see include/midigenesis/ai/verbs.h).
#include "midigenesis/ai/verbs.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_text.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/lock_send_check.h"
#include "verbs_internal.h"

namespace mg::ai::verbs {

namespace cp = mg::ws::chartproj;

// ---------------- names ----------------

const char* verbName(Verb v) {
    switch (v) {
        case Verb::Create: return "create";
        case Verb::Ask: return "ask";
        case Verb::SectionEdit: return "section_edit";
        case Verb::GlobalChange: return "global_change";
    }
    return "ask";
}

std::optional<Verb> verbFromName(std::string_view name) {
    for (Verb v : {Verb::Create, Verb::Ask, Verb::SectionEdit, Verb::GlobalChange})
        if (name == verbName(v)) return v;
    return std::nullopt;
}

const char* fieldName(Field f) {
    switch (f) {
        case Field::Pitch: return "pitch";
        case Field::Velocity: return "velocity";
        case Field::Length: return "length";
        case Field::Timing: return "timing";
        case Field::Program: return "program";
        case Field::Controllers: return "controllers";
    }
    return "pitch";
}

std::optional<Field> fieldFromName(std::string_view name) {
    for (Field f : {Field::Pitch, Field::Velocity, Field::Length, Field::Timing, Field::Program, Field::Controllers})
        if (name == fieldName(f)) return f;
    return std::nullopt;
}

const char* replyKindName(ReplyKind k) {
    switch (k) {
        case ReplyKind::ChartSong: return "chart_song";
        case ReplyKind::Fragment: return "fragment";
        case ReplyKind::ChartFull: return "chart_full";
        case ReplyKind::Text: return "text";
        case ReplyKind::Decline: return "decline";
    }
    return "text";
}

std::string VerbOutcome::text() const {
    std::string t = "ai.verb.outcome " + kind;
    if (!code.empty()) t += " " + code;
    if (!versionId.empty()) t += " " + versionId;
    return t + " call=" + (callRecordId.empty() ? std::string("none") : callRecordId);
}

namespace detail {

std::string lowerAscii(std::string_view s) {
    std::string o(s);
    for (auto& c : o) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return o;
}

std::vector<std::string> words(std::string_view s) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : s) {
        const auto u = static_cast<unsigned char>(ch);
        if (std::isalnum(u) || ch == '#' || ch == '/' || ch == '-') cur += static_cast<char>(std::tolower(u));
        else if (!cur.empty()) {
            out.push_back(cur);
            cur.clear();
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

namespace {

std::string firstWord(const std::string& label) {
    std::string w;
    for (char ch : label) {
        if (!std::isalpha(static_cast<unsigned char>(ch))) break;
        w += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return w;
}

// The known word a sentence word means: the word itself or its singular; "" when neither is known.
std::string knownStem(const std::string& word, const std::set<std::string>& known) {
    if (known.count(word)) return word;
    if (word.size() > 1 && word.back() == 's') {
        const std::string one = word.substr(0, word.size() - 1);
        if (known.count(one)) return one;
        if (one.size() > 1 && one.back() == 'e' && known.count(one.substr(0, one.size() - 1))) return one.substr(0, one.size() - 1);  // choruses
    }
    return {};
}

}  // namespace

NamedPart namedPart(std::string_view sentence, const Composition& song) {
    // Instrument word (singular) -> text looked for in the lane names. "lead" is left out: it is also a verb.
    static const std::map<std::string, std::string> kInstruments = {
        {"kick", "kick"},     {"snare", "snare"},   {"hat", "hat"},           {"hi-hat", "hat"},         {"hihat", "hat"},
        {"cymbal", "cymbal"}, {"tom", "toms"},      {"conga", "conga"},       {"bongo", "bongo"},        {"bass", "bass"},
        {"sub", "sub"},       {"guitar", "guitar"}, {"synth", "synth"},       {"piano", "piano"},        {"organ", "organ"},
        {"clav", "clavinet"}, {"clavinet", "clavinet"}, {"arp", "arpeggio"},  {"arpeggio", "arpeggio"},  {"trumpet", "trumpet"},
        {"sax", "sax"},       {"saxophone", "sax"}, {"trombone", "trombone"}, {"pad", "pad"},            {"string", "string"},
        {"choir", "choir"}};
    static const std::map<std::string, std::vector<TrackRole>> kFamilies = {{"drum", {TrackRole::Drums, TrackRole::Percussion}},
                                                                            {"percussion", {TrackRole::Percussion}},
                                                                            {"brass", {TrackRole::Brass}},
                                                                            {"horn", {TrackRole::Brass}}};
    std::set<std::string> labels, instruments;
    for (const auto& s : song.sections)
        if (const auto w = firstWord(s.label); !w.empty()) labels.insert(w);
    for (const auto& entry : kInstruments) instruments.insert(entry.first);
    for (const auto& entry : kFamilies) instruments.insert(entry.first);
    NamedPart part;
    std::vector<std::string> sectionWords, laneWords;
    auto note = [](std::vector<std::string>& to, const std::string& w) {
        if (std::find(to.begin(), to.end(), w) == to.end()) to.push_back(w);
    };
    auto join = [](const std::vector<std::string>& xs) {
        std::string t;
        for (const auto& x : xs) t += (t.empty() ? "" : ", ") + x;
        return t;
    };
    const auto w = words(sentence);
    for (std::size_t i = 0; i < w.size(); ++i) {
        if (const auto label = knownStem(w[i], labels); !label.empty()) {
            for (std::size_t k = 0; k < song.sections.size(); ++k)
                if (firstWord(song.sections[k].label) == label) part.sections.insert(k);
            note(sectionWords, label);
            continue;
        }
        std::string name = knownStem(w[i], instruments);
        if (name == "bass" && i + 1 < w.size() && knownStem(w[i + 1], instruments) == "drum") {
            name = "kick";  // "bass drum"
            ++i;
        }
        if (name.empty()) continue;
        bool found = false;
        for (std::size_t t = 0; t < song.tracks.size(); ++t) {
            const Track& tr = song.tracks[t];
            bool match = false;
            if (const auto f = kFamilies.find(name); f != kFamilies.end())
                match = std::find(f->second.begin(), f->second.end(), tr.role) != f->second.end() || (name == "drum" && tr.channel == kPercussionChannel);
            else match = lowerAscii(tr.name).find(kInstruments.at(name)) != std::string::npos;
            if (match) part.tracks.insert(t);
            found = found || match;
        }
        if (found) note(laneWords, name);
    }
    part.text = join(sectionWords);
    if (!laneWords.empty()) part.text += (part.text.empty() ? "" : "; ") + join(laneWords);
    return part;
}

std::string metaOf(const Composition& c, const char* key) {
    auto it = c.metadata.find(key);
    return it == c.metadata.end() ? std::string() : it->second;
}

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar + 1; }

std::string noteLine(const std::string& lane, const Composition& c, const Note& n) {
    return lane + " bar=" + std::to_string(barOf(c, n.start)) + " tick=" + std::to_string(n.start) + " len=" + std::to_string(n.duration) +
           " pitch=" + std::to_string(n.pitch) + " vel=" + std::to_string(n.velocity);
}

std::optional<chart::Dialect> dialectOf(const Composition& c) { return chart::dialectFromName(metaOf(c, cp::kDialectKey)); }

std::string laneCodeOf(chart::Dialect d, const std::string& trackName) {
    for (const auto& l : chart::dialectInfo(d).lanes)
        if (l.trackName == trackName) return l.code;
    return trackName;
}

const Track* trackOfLane(const Composition& c, chart::Dialect d, const std::string& code) {
    const auto* info = chart::dialectInfo(d).lane(code);
    if (!info) return nullptr;
    for (const auto& t : c.tracks)
        if (t.name == info->trackName) return &t;
    return nullptr;
}

std::pair<Tick, Tick> sectionTicks(const Composition& c, std::size_t k) {
    const auto& s = c.sections[k];
    return {c.timeMap.barToTick(s.startBar), c.timeMap.barToTick(s.startBar + s.bars)};
}

// "s<k>" -> 0-based index, or nullopt.
std::optional<std::size_t> occurrenceIndex(const Composition& c, std::string_view id) {
    if (id.size() < 2 || id[0] != 's') return std::nullopt;
    std::size_t k = 0;
    for (std::size_t i = 1; i < id.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(id[i]))) return std::nullopt;
        k = k * 10 + static_cast<std::size_t>(id[i] - '0');
        if (k > 100000) return std::nullopt;
    }
    if (k < 1 || k > c.sections.size()) return std::nullopt;
    return k - 1;
}

Result<Composition> expandText(std::string_view text, chart::Dialect dialect, const Composition* like) {
    chart::ExpandOptions opt;
    std::string writer = "unknown";
    if (like) {
        if (!metaOf(*like, cp::kBuildDateKey).empty()) opt.buildDate = metaOf(*like, cp::kBuildDateKey);
        if (!metaOf(*like, cp::kWriterKey).empty()) writer = metaOf(*like, cp::kWriterKey);
    }
    auto env = cp::chartEnvelope(text, dialect, writer, opt);
    if (!env.ok()) return env.error();
    return std::move(env).take().score;
}

bool sameTempos(const Composition& a, const Composition& b) {
    const auto& x = a.timeMap.tempos();
    const auto& y = b.timeMap.tempos();
    if (x.size() != y.size()) return false;
    for (std::size_t i = 0; i < x.size(); ++i)
        if (x[i].tick != y[i].tick || x[i].microsPerQuarter != y[i].microsPerQuarter) return false;
    return true;
}

bool sameMetres(const Composition& a, const Composition& b) {
    const auto& x = a.timeMap.meters();
    const auto& y = b.timeMap.meters();
    if (x.size() != y.size()) return false;
    for (std::size_t i = 0; i < x.size(); ++i)
        if (x[i].bar != y[i].bar || x[i].numerator != y[i].numerator || x[i].denominator != y[i].denominator) return false;
    return true;
}

}  // namespace detail

using namespace detail;

// ---------------- fields named in a sentence ----------------

std::vector<Field> fieldsNamedIn(std::string_view sentence) {
    std::set<Field> f;
    for (const auto& w : words(sentence)) {
        if (w == "pitch" || w == "transpose" || w == "higher" || w == "lower" || w == "raise" || w == "octave" || w == "semitone" ||
            w == "semitones" || w == "step" || w == "key")
            f.insert(Field::Pitch);
        if (w == "louder" || w == "softer" || w == "quieter" || w == "velocity" || w == "dynamics" || w == "accent" || w == "accents")
            f.insert(Field::Velocity);
        if (w == "longer" || w == "shorter" || w == "length" || w == "legato" || w == "staccato" || w == "sustain") f.insert(Field::Length);
        if (w == "timing" || w == "swing" || w == "earlier" || w == "later" || w == "shift" || w == "quantize" || w == "groove") f.insert(Field::Timing);
        if (w == "program" || w == "instrument" || w == "sound") f.insert(Field::Program);
        if (w == "cc" || w == "controller" || w == "controllers" || w == "bend" || w == "bends" || w == "pedal" || w == "modulation")
            f.insert(Field::Controllers);
    }
    return {f.begin(), f.end()};
}

std::optional<chart::Dialect> dialectNamedIn(std::string_view sentence) {
    for (const auto& w : words(sentence)) {
        if (w == "funk" || w == "funky") return chart::Dialect::Funk;
        if (w == "industrial" || w == "metal") return chart::Dialect::Industrial;
    }
    return std::nullopt;
}

// ---------------- FR-018 ----------------

std::string chartEventsText(const Composition& c) {
    std::string t;
    char buf[160];
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const Track& tr = c.tracks[i];
        t += "lane " + std::to_string(i) + " " + tr.name + " ch=" + std::to_string(tr.channel) + "\n";
        std::vector<std::tuple<Tick, Tick, int, int>> notes;
        for (const auto& n : tr.notes) notes.emplace_back(n.start, n.duration, n.pitch, n.velocity);
        std::sort(notes.begin(), notes.end());
        for (const auto& [s, d, p, v] : notes) {
            std::snprintf(buf, sizeof buf, "n %lld %lld %d %d\n", static_cast<long long>(s), static_cast<long long>(d), p, v);
            t += buf;
        }
        for (const auto& e : tr.controls) {
            std::snprintf(buf, sizeof buf, "c %lld %d %d %d\n", static_cast<long long>(e.tick), static_cast<int>(e.type), e.a, e.b);
            t += buf;
        }
    }
    for (const auto& x : c.timeMap.tempos()) t += "tempo " + std::to_string(x.tick) + " " + std::to_string(x.microsPerQuarter) + "\n";
    for (const auto& m : c.timeMap.meters())
        t += "metre " + std::to_string(m.bar) + " " + std::to_string(m.numerator) + "/" + std::to_string(m.denominator) + "\n";
    for (const auto& s : c.sections) t += "section " + s.label + " " + std::to_string(s.startBar) + " " + std::to_string(s.bars) + "\n";
    return t;
}

std::string ChartStaleness::summary() const {
    std::string s = "lanes ";
    for (std::size_t i = 0; i < lanes.size(); ++i) s += (i ? ", " : "") + lanes[i];
    s += "; bars ";
    for (std::size_t i = 0; i < bars.size(); ++i) s += (i ? ", " : "") + std::to_string(bars[i]);
    return s;
}

ChartStaleness chartStaleness(const Composition& song) {
    ChartStaleness out;
    auto src = cp::chartSourceOf(song);
    const auto dialect = dialectOf(song);
    if (!src.ok() || !dialect) return out;
    out.hasChart = true;
    auto expanded = expandText(src.value(), *dialect, &song);
    const std::string recorded = metaOf(song, kEventsShaKey);
    if (!recorded.empty()) out.stale = sha256Hex(chartEventsText(song)) != recorded;
    else out.stale = !expanded.ok() || chartEventsText(expanded.value()) != chartEventsText(song);
    if (!out.stale) return out;
    if (!expanded.ok()) {
        out.lanes.push_back("(the chart no longer builds)");
        return out;
    }
    const Composition& e = expanded.value();
    std::set<int> bars;
    for (std::size_t i = 0; i < std::max(song.tracks.size(), e.tracks.size()); ++i) {
        const Track* a = i < song.tracks.size() ? &song.tracks[i] : nullptr;
        const Track* b = i < e.tracks.size() ? &e.tracks[i] : nullptr;
        using Row = std::tuple<Tick, Tick, int, int>;
        std::multiset<Row> x, y;
        if (a) for (const auto& n : a->notes) x.insert({n.start, n.duration, n.pitch, n.velocity});
        if (b) for (const auto& n : b->notes) y.insert({n.start, n.duration, n.pitch, n.velocity});
        std::vector<Row> d;
        std::set_symmetric_difference(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(d));
        const bool ctl = !a || !b || a->controls != b->controls || a->name != b->name;
        if (d.empty() && !ctl) continue;
        out.lanes.push_back(a ? a->name : b->name);
        for (const auto& r : d) bars.insert(barOf(song, std::get<0>(r)));
    }
    out.bars.assign(bars.begin(), bars.end());
    return out;
}

// ---------------- SC-004 ----------------

std::size_t wholeScoreEventDiff(const Composition& a, const Composition& b, const edit::RegenScope& scope) {
    std::size_t diff = 0;
    auto inScope = [&](StableId track, Tick t) {
        return std::find(scope.tracks.begin(), scope.tracks.end(), track) != scope.tracks.end() && t >= scope.begin && t < scope.end;
    };
    const OwnedBars bars = ownedBars(a, scope.begin, scope.end);  // MG-5404: notes go by the bar they belong to, controllers by the tick
    auto noteInScope = [&](StableId track, const Note& n) {
        return std::find(scope.tracks.begin(), scope.tracks.end(), track) != scope.tracks.end() && bars.contains(n);
    };
    using Row = std::tuple<int, Tick, Tick, int, int>;  // kind, tick, dur/type, pitch/a, vel/b
    auto rows = [&](const Composition& c, StableId id) {
        std::multiset<Row> r;
        for (const auto& t : c.tracks) {
            if (t.id != id) continue;
            for (const auto& n : t.notes)
                if (!noteInScope(t.id, n)) r.insert({0, n.start, n.duration, n.pitch, n.velocity});
            for (const auto& e : t.controls)
                if (!inScope(t.id, e.tick)) r.insert({1, e.tick, static_cast<Tick>(e.type), e.a, e.b});
        }
        return r;
    };
    std::set<StableId> ids;
    for (const auto& t : a.tracks) ids.insert(t.id);
    for (const auto& t : b.tracks) ids.insert(t.id);
    for (StableId id : ids) {
        auto x = rows(a, id), y = rows(b, id);
        std::vector<Row> d;
        std::set_symmetric_difference(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(d));
        diff += d.size();
    }
    if (!sameTempos(a, b)) ++diff;
    if (!sameMetres(a, b)) ++diff;
    if (a.sections != b.sections) ++diff;
    if (a.tracks.size() != b.tracks.size()) ++diff;
    return diff;
}

// ---------------- requests ----------------

namespace {

Error verbError(std::string code, const std::string& what) { return Error{std::move(code), what + "; nothing was sent"}; }

// "140 bpm" / "140bpm"
std::optional<int> tempoIn(const std::vector<std::string>& w) {
    for (std::size_t i = 0; i < w.size(); ++i) {
        std::string num = w[i];
        bool joined = false;
        if (num.size() > 3 && num.compare(num.size() - 3, 3, "bpm") == 0) {
            num = num.substr(0, num.size() - 3);
            joined = true;
        }
        if (num.empty() || !std::all_of(num.begin(), num.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); })) continue;
        if (num.size() > 3) continue;
        if (joined || (i + 1 < w.size() && w[i + 1] == "bpm")) return std::stoi(num);
    }
    return std::nullopt;
}

std::optional<std::string> metreIn(const std::vector<std::string>& w) {
    for (const auto& x : w) {
        const auto slash = x.find('/');
        if (slash == std::string::npos || slash == 0 || slash + 1 >= x.size() || x.size() > 5) continue;
        if (std::all_of(x.begin(), x.end(), [](char c) { return c == '/' || std::isdigit(static_cast<unsigned char>(c)); })) return x;
    }
    return std::nullopt;
}

std::optional<std::string> keyIn(const std::vector<std::string>& w) {
    for (std::size_t i = 0; i + 2 < w.size(); ++i) {
        if (w[i] != "in") continue;
        const std::string& n = w[i + 1];
        if (n.empty() || n.size() > 2 || n[0] < 'a' || n[0] > 'g') continue;
        if (n.size() == 2 && n[1] != '#' && n[1] != 'b') continue;
        if (w[i + 2] == "major" || w[i + 2] == "minor") return n + " " + w[i + 2];
    }
    return std::nullopt;
}

std::optional<VerbQuestion> firstQuestion(const VerbInput& in) {
    const auto w = words(in.sentence);
    if ((in.verb == Verb::SectionEdit || in.verb == Verb::Ask) && in.song && in.scope.occurrenceId.empty() && !in.resolved.count("target")) {
        std::map<std::string, std::vector<std::size_t>> byWord;
        for (std::size_t k = 0; k < in.song->sections.size(); ++k) byWord[firstWord(in.song->sections[k].label)].push_back(k);
        for (const auto& x : w) {
            std::string stem = x;
            if (stem.size() > 1 && stem.back() == 's' && !byWord.count(stem)) stem.pop_back();
            auto it = byWord.find(stem);
            if (it == byWord.end() || it->first.empty() || it->second.size() < 2) continue;
            VerbQuestion q{"ambiguous_target", "target", "Which \"" + x + "\" do you mean?", {}};
            for (std::size_t k : it->second) q.choices.push_back("s" + std::to_string(k + 1) + " " + in.song->sections[k].label);
            return q;
        }
    }
    if (auto t = tempoIn(w); t && in.controls.tempo && *t != *in.controls.tempo && !in.resolved.count("tempo"))
        return VerbQuestion{"conflicting_control", "tempo",
                            "The sentence says " + std::to_string(*t) + " BPM but the tempo field says " + std::to_string(*in.controls.tempo) +
                                " BPM. Which one wins?",
                            {std::to_string(*t) + " BPM (sentence)", std::to_string(*in.controls.tempo) + " BPM (field)"}};
    if (auto k = keyIn(w); k && in.controls.key && *k != lowerAscii(*in.controls.key) && !in.resolved.count("key"))
        return VerbQuestion{"conflicting_control", "key", "The sentence says " + *k + " but the key field says " + *in.controls.key + ". Which one wins?",
                            {*k + " (sentence)", *in.controls.key + " (field)"}};
    if (auto m = metreIn(w); m && in.controls.metre && *m != *in.controls.metre && !in.resolved.count("metre"))
        return VerbQuestion{"conflicting_control", "metre", "The sentence says " + *m + " but the metre field says " + *in.controls.metre + ". Which one wins?",
                            {*m + " (sentence)", *in.controls.metre + " (field)"}};
    return std::nullopt;
}

std::string mapsText(const Composition& c, std::optional<chart::Dialect> d) {
    std::string t;
    for (const auto& x : c.timeMap.tempos()) {
        char buf[96];
        std::snprintf(buf, sizeof buf, "tempo tick=%lld us=%u bpm=%.3f\n", static_cast<long long>(x.tick), x.microsPerQuarter,
                      60000000.0 / static_cast<double>(x.microsPerQuarter ? x.microsPerQuarter : 1));
        t += buf;
    }
    for (const auto& m : c.timeMap.meters())
        t += "metre bar=" + std::to_string(m.bar + 1) + " " + std::to_string(m.numerator) + "/" + std::to_string(m.denominator) + "\n";
    for (std::size_t k = 0; k < c.sections.size(); ++k) {
        const auto& s = c.sections[k];
        const auto [b, e] = sectionTicks(c, k);
        t += "section s" + std::to_string(k + 1) + " \"" + s.label + "\" bars=" + std::to_string(s.startBar + 1) + "-" +
             std::to_string(s.startBar + s.bars) + " ticks=[" + std::to_string(b) + "," + std::to_string(e) + ")" + (s.locked ? " locked" : "") + "\n";
    }
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const auto& tr = c.tracks[i];
        t += "lane " + std::to_string(i + 1) + " " + (d ? laneCodeOf(*d, tr.name) : tr.name) + " \"" + tr.name + "\" channel=" +
             std::to_string(tr.channel + 1) + " notes=" + std::to_string(tr.notes.size()) + (tr.locked ? " locked" : "") + "\n";
    }
    return t;
}

std::string locksText(const Composition& c) {
    std::string t;
    for (const auto& tr : c.tracks) {
        if (tr.locked) t += "lane \"" + tr.name + "\" locked\n";
        std::set<int> bars;
        std::size_t n = 0;
        for (const auto& x : tr.notes)
            if (x.locked) {
                ++n;
                bars.insert(barOf(c, x.start));
            }
        if (n) {
            t += "notes \"" + tr.name + "\" " + std::to_string(n) + " locked in bars";
            for (int b : bars) t += " " + std::to_string(b);
            t += "\n";
        }
    }
    for (std::size_t k = 0; k < c.sections.size(); ++k)
        if (c.sections[k].locked) t += "section s" + std::to_string(k + 1) + " \"" + c.sections[k].label + "\" locked\n";
    return t.empty() ? "none\n" : t;
}

std::string mglOrNotes(const Composition& c) {
    auto d = mgl::decompile(c);
    if (d.ok()) {
        auto f = mgl::formatText(*d.document);
        if (f.ok()) return *f.text;
    }
    return chartEventsText(c);  // the notes as plain event lines when MGL cannot express them
}

std::string formatGuide(Verb v) {
    switch (v) {
        case Verb::Create:
            return "Reply with one complete MG Chart song between the lines BEGIN CHART and END CHART: SONG, TEMPO, METRE, KEY, "
                   "PAT definitions, SECTION lines with placements, and END OF SONG. If you cannot write it, reply DECLINE: and the reason.\n";
        case Verb::Ask:
            return "Answer in plain text. Name bars as \"bar N\" or \"bars N-M\" (from 1). You cannot change the song.\n";
        case Verb::SectionEdit:
            return "Reply with one block per placement you change: BEGIN EDIT <placement id>, then the complete new PAT definition for "
                   "that placement (same part), then END EDIT. Only that occurrence changes; its pattern is copied for it. Then repeat "
                   "BEGIN CONTEXT BEFORE ... END CONTEXT and BEGIN CONTEXT AFTER ... END CONTEXT exactly as given, and one line "
                   "REMOVED <event ids> (or REMOVED none). Change nothing outside the scope's lanes and ticks. If you cannot, reply "
                   "DECLINE: and the reason.\n";
        case Verb::GlobalChange:
            return "Reply with the complete revised chart between BEGIN CHART and END CHART. Change only the permitted fields; add, "
                   "remove or move no section, lane or tempo. If you cannot, reply DECLINE: and the reason.\n";
    }
    return {};
}

// Tightening (a): an interval that covers part of the notes one (...)xN repeat line wrote in one pass of its pattern
// (a looping pattern repeats the line once per pass; each pass is judged on its own).
std::optional<std::string> partialRepeat(const Composition& song, const chart::ChartDocument& doc, const VerbScope& scope,
                                         const std::vector<std::string>& useIds) {
    std::map<std::string, int> lineOfEvent;
    for (const auto& p : doc.patterns)
        for (const auto& e : p.events) lineOfEvent[e.id] = e.line;
    struct UseInfo {
        int startBar = 0;  // 0-based song bar of the placement's first bar
        int bars = 1;      // pattern length in bars
    };
    std::map<std::string, UseInfo> uses;
    for (std::size_t k = 0; k < doc.sections.size() && k < song.sections.size(); ++k)
        for (const auto& u : doc.sections[k].uses) {
            const chart::Pattern* p = doc.pattern(u.pattern);
            uses[u.id] = UseInfo{song.sections[k].startBar + std::max(u.a, 1) - 1, p ? std::max(p->bars, 1) : 1};
        }
    std::map<std::tuple<std::string, int, int>, std::pair<bool, bool>> seen;  // (use, line, pass) -> (in, out)
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) {
            if (n.motifId.rfind("chart:", 0) != 0) continue;
            const auto at = n.motifId.find('@');
            if (at == std::string::npos) continue;
            const std::string useId = n.motifId.substr(at + 1), eventId = n.motifId.substr(6, at - 6);
            if (std::find(useIds.begin(), useIds.end(), useId) == useIds.end()) continue;
            auto li = lineOfEvent.find(eventId);
            if (li == lineOfEvent.end() || li->second < 1 || static_cast<std::size_t>(li->second) > doc.lines.size()) continue;
            const std::string& raw = doc.lines[static_cast<std::size_t>(li->second - 1)];
            if (raw.find('(') == std::string::npos || raw.find(")x") == std::string::npos) continue;
            const UseInfo& u = uses[useId];
            const int pass = (song.timeMap.tickToBar(n.start).bar - u.startBar) / u.bars;
            auto& s = seen[{useId, li->second, pass}];
            (n.start >= scope.begin && n.start < scope.end ? s.first : s.second) = true;
        }
    for (const auto& [k, v] : seen)
        if (v.first && v.second)
            return "the interval covers part of the repeat on line " + std::to_string(std::get<1>(k)) + " (placement " + std::get<0>(k) + ")";
    return std::nullopt;
}

}  // namespace

std::string lockInTheWay(Verb verb, const VerbScope& scope, const Composition& song) {
    if (verb == Verb::Ask) return {};
    ws::SendReach reach;
    if (verb == Verb::Create) {
        reach.wholeSong = true;
        return ws::lockInTheWayOfSend(song, reach);
    }
    if (verb == Verb::SectionEdit) {
        const auto dialect = dialectOf(song);
        if (!dialect) return {};  // buildVerbRequest says so itself
        for (const auto& lane : scope.lanes)
            if (const Track* t = trackOfLane(song, *dialect, lane)) reach.tracks.push_back(t->id);
        reach.begin = scope.begin;
        reach.end = scope.end;
        reach.add = reach.remove = reach.pitch = reach.velocity = reach.length = reach.timing = reach.controllers = true;
        return ws::lockInTheWayOfSend(song, reach);
    }
    for (const Track& t : song.tracks) reach.tracks.push_back(t.id);
    reach.end = song.endTick();
    const auto permits = [&](Field f) { return std::find(scope.permittedFields.begin(), scope.permittedFields.end(), f) != scope.permittedFields.end(); };
    reach.pitch = permits(Field::Pitch);
    reach.velocity = permits(Field::Velocity);
    reach.length = permits(Field::Length);
    reach.timing = permits(Field::Timing);
    reach.controllers = permits(Field::Controllers);
    return ws::lockInTheWayOfSend(song, reach);
}

Result<VerbPrepared> buildVerbRequest(const VerbInput& in) {
    using R = Result<VerbPrepared>;
    if (in.sentence.empty() || in.sentence.size() > kMaxSentenceChars * 4)
        return verbError("ai.verb.sentence", "write a sentence of 1 to 4000 characters");
    {
        std::size_t chars = 0;
        for (unsigned char c : in.sentence)
            if ((c & 0xC0) != 0x80) ++chars;
        if (chars > kMaxSentenceChars) return verbError("ai.verb.sentence", "write a sentence of 1 to 4000 characters");
    }
    if (in.verb != Verb::Create && !in.song) return verbError("ai.verb.no_song", "open a song first");
    VerbRequest r;
    if (in.verb != Verb::Create) r.content = SongContent::of(*in.song, in.privateMarks);
    else if (in.privateMarks) r.content = SongContent::askedIn(in.privateMarks);
    else r.content = SongContent::noSong();  // Create with no song open: the person's sentence and brief only
    if (auto no = privateRefusal(r.content)) return *no;  // MG-4338: before the song is written into a text
    if (auto no = privateTextRefusal({in.sentence, in.brief})) return *no;  // a pasted text of a song with private parts
    r.verb = in.verb;
    r.sentence = in.sentence;
    r.baseRevision = in.baseRevision;
    r.baseToken = in.baseToken;
    r.scope = in.scope;
    std::string song, scopeText, context;
    if (in.verb != Verb::Create) {
        const Composition& c = *in.song;
        r.baseScoreHash = edit::canonicalEventHash(c);
        r.material = sendrights::materialOf(&c, r.baseScoreHash);  // MG-3449: never changes the request text
        auto src = cp::chartSourceOf(c);
        const auto dialect = dialectOf(c);
        const bool edits = in.verb == Verb::SectionEdit || in.verb == Verb::GlobalChange;
        if (edits && (!src.ok() || !dialect))
            return verbError("ai.verb.no_chart_source", "this song has no MG Chart text; Section edit and Global change work on chart songs (Ask works on any song)");
        ChartStaleness st = chartStaleness(c);
        if (edits && st.stale)
            return verbError("ai.verb.chart_stale", "the song's notes were edited after its chart was written (" + st.summary() +
                                                        "); the chart is out of date, so the AI would edit old notes");
        if (src.ok() && dialect && !st.stale) {
            r.songForm = "chart";
            r.chartText = src.value();
            r.dialect = *dialect;
            song = "SONG chart dialect=" + std::string(chart::dialectName(*dialect)) + "\n" + src.value();
            if (song.empty() || song.back() != '\n') song += "\n";
            song += "END SONG\n";
        } else {
            r.songForm = "mgl";
            r.chartStale = st.stale;
            song = "SONG mgl\n";
            if (st.stale) song += "NOTE the song's chart is out of date (" + st.summary() + "); these are the song's current notes as MGL text.\n";
            song += mglOrNotes(c);
            if (song.back() != '\n') song += "\n";
            song += "END SONG\n";
        }
        if (in.verb == Verb::SectionEdit) {
            const auto& sc = in.scope;
            auto occ = occurrenceIndex(c, sc.occurrenceId);
            if (sc.occurrenceId.empty() || sc.lanes.empty() || sc.begin >= sc.end || sc.begin < 0)
                return verbError("ai.verb.scope", "select the bars and lanes of one section occurrence");
            if (!occ) return verbError("ai.verb.unknown_target", "there is no section occurrence " + sc.occurrenceId);
            const auto [sb, se] = sectionTicks(c, *occ);
            if (sc.begin < sb || sc.end > se)
                return verbError("ai.verb.scope", "the selected ticks lie outside section occurrence " + sc.occurrenceId);
            for (const auto& lane : sc.lanes)
                if (!trackOfLane(c, r.dialect, lane)) return verbError("ai.verb.unknown_target", "there is no lane " + lane);
            const auto doc = chart::readChart(r.chartText, r.dialect);
            const auto& info = chart::dialectInfo(r.dialect);
            std::vector<std::string> useIds;
            if (*occ < doc.sections.size())
                for (const auto& u : doc.sections[*occ].uses) {
                    const chart::Pattern* p = doc.pattern(u.pattern);
                    if (!p) continue;
                    const std::string part = doc.aliasOf(p->part).value_or(p->part);
                    bool hits = false;
                    for (const auto& l : info.covers(part))
                        hits = hits || std::find(sc.lanes.begin(), sc.lanes.end(), l) != sc.lanes.end();
                    if (!hits) continue;
                    useIds.push_back(u.id);
                    r.placements.push_back(u.id + " " + u.pattern + " " + p->part);
                }
            if (useIds.empty())
                return verbError("ai.verb.unknown_target", "no placement of " + sc.occurrenceId + " plays the selected lanes");
            if (auto why = partialRepeat(c, doc, sc, useIds)) return verbError("ai.verb.unknown_target", *why + "; select the whole repeat");
            const int firstBar = barOf(c, sc.begin), lastBar = barOf(c, sc.end - 1);
            auto barLines = [&](int bar) {
                std::vector<std::string> out;
                if (bar < 1) return out;
                const Tick b = c.timeMap.barToTick(bar - 1), e = c.timeMap.barToTick(bar);
                if (b >= c.endTick()) return out;
                for (const auto& lane : sc.lanes) {
                    const Track* t = trackOfLane(c, r.dialect, lane);
                    std::vector<std::string> rows;
                    for (const auto& n : t->notes)
                        if (n.start >= b && n.start < e) rows.push_back(noteLine(lane, c, n));
                    std::sort(rows.begin(), rows.end());
                    out.insert(out.end(), rows.begin(), rows.end());
                }
                if (out.empty()) out.push_back("bar " + std::to_string(bar) + " empty");
                return out;
            };
            r.contextBefore = barLines(firstBar - 1);
            r.contextAfter = barLines(lastBar + 1);
            scopeText = "occurrence=" + sc.occurrenceId + " section=\"" + c.sections[*occ].label + "\" lanes=";
            for (std::size_t i = 0; i < sc.lanes.size(); ++i) scopeText += (i ? "," : "") + sc.lanes[i];
            scopeText += " ticks=[" + std::to_string(sc.begin) + "," + std::to_string(sc.end) + ") bars=" + std::to_string(firstBar) + "-" +
                         std::to_string(lastBar) + "\n";
            for (const auto& p : r.placements) scopeText += "placement " + p + "\n";
            context = "BEGIN CONTEXT BEFORE\n";
            for (const auto& l : r.contextBefore) context += l + "\n";
            context += "END CONTEXT\nBEGIN CONTEXT AFTER\n";
            for (const auto& l : r.contextAfter) context += l + "\n";
            context += "END CONTEXT\n";
        } else if (in.verb == Verb::GlobalChange) {
            if (in.scope.permittedFields.empty()) return verbError("ai.verb.scope", "choose the fields the change may touch");
            scopeText = "fields=";
            std::vector<Field> f = in.scope.permittedFields;
            std::sort(f.begin(), f.end());
            f.erase(std::unique(f.begin(), f.end()), f.end());
            r.scope.permittedFields = f;
            for (std::size_t i = 0; i < f.size(); ++i) scopeText += (i ? "," : "") + std::string(fieldName(f[i]));
            scopeText += "\n";
        } else {
            scopeText = in.scope.occurrenceId.empty() ? "selection=none\n" : "selection=" + in.scope.occurrenceId + "\n";
        }
    }
    // MG-4740: refused here, before the request is shown or paid for, when no answer could be stored.
    if (const Composition* open = in.verb == Verb::Create ? in.replaces : in.song)
        if (std::string why = lockInTheWay(in.verb, in.scope, *open); !why.empty()) return R::fail("ai.verb.locked", std::move(why));
    if (auto q = firstQuestion(in)) return R(VerbPrepared{std::move(q), std::nullopt});
    std::string t = "VERB " + std::string(verbName(in.verb)) + "\nSENTENCE\n" + in.sentence + "\nEND SENTENCE\n";
    if (in.verb != Verb::Create) {
        const Composition& c = *in.song;
        t += "BASE revision=" + (in.baseRevision.empty() ? std::string("none") : in.baseRevision) + " score=" + r.baseScoreHash + "\n";
        t += "SCOPE " + scopeText;
        t += context;
        t += "LOCKS\n" + locksText(c);
        t += "CRITIQUE\n" + (in.critique.empty() ? std::string("none") : in.critique) + "\nEND CRITIQUE\n";
        t += "MAPS\n" + mapsText(c, r.songForm == "chart" ? std::optional<chart::Dialect>(r.dialect) : std::nullopt);
        t += song;
    }
    if (in.verb == Verb::Create && !in.brief.empty()) {  // MG-3602: the approved brief
        t += "BRIEF\n" + in.brief;
        if (t.back() != '\n') t += "\n";
        t += "END BRIEF\n";
    }
    t += "FORMAT\n" + formatGuide(in.verb);
    if (t.size() > in.limitBytes)
        return verbError("ai.verb.context_overflow", "the request is " + std::to_string(t.size()) + " bytes, above the route's limit of " +
                                                         std::to_string(in.limitBytes) + " bytes; nothing is cut");
    r.text = std::move(t);
    r.textSha256 = sha256Hex(r.text);
    return R(VerbPrepared{std::nullopt, std::move(r)});
}

}  // namespace mg::ai::verbs
