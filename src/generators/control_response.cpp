// MG-1545 engine control-response report. See include/midigenesis/generators/control_response.h.
#include "midigenesis/generators/control_response.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <tuple>

#include "midigenesis/core/random.h"

namespace mg::gen {

namespace {

using NoteKey = std::tuple<Tick, Tick, int, int>;  // relative start, duration, pitch, velocity

int pcOf(int p) { return ((p % 12) + 12) % 12; }

// Notes per 0-based bar of the run, relative to the bar start, sorted.
std::map<int, std::vector<NoteKey>> byBar(const std::vector<Note>& notes, const StrategyInput& in, bool withVelocity) {
    std::map<int, std::vector<NoteKey>> m;
    for (const auto& n : notes) {
        const int bar = in.ctx.timeMap.tickToBar(n.start).bar - in.startBar;
        m[bar].emplace_back(n.start - in.ctx.barTick(in.startBar + bar), n.duration, n.pitch, withVelocity ? n.velocity : 0);
    }
    for (auto& [b, v] : m) std::stable_sort(v.begin(), v.end());
    return m;
}

std::set<std::pair<Tick, Tick>> grid(const std::vector<Note>& notes, const StrategyInput& in) {
    std::set<std::pair<Tick, Tick>> g;
    auto round = [&](Tick t) {
        const Tick step = std::max<Tick>(1, in.ctx.timeMap.ticksPerBeat(in.ctx.timeMap.tickToBar(t).bar) / 4);
        return (t + step / 2) / step * step;
    };
    for (const auto& n : notes) g.insert({round(n.start), round(n.end())});
    return g;
}

std::vector<NoteKey> sortedKeys(const std::vector<Note>& notes) {
    std::vector<NoteKey> v;
    for (const auto& n : notes) v.emplace_back(n.start, n.duration, n.pitch, n.velocity);
    std::stable_sort(v.begin(), v.end());
    return v;
}

// Dimensions in which b differs from a (pitch, onset, duration, velocity, count).
std::set<std::string> effects(const std::vector<Note>& a, const std::vector<Note>& b) {
    std::set<std::string> e;
    if (a.size() != b.size()) e.insert("count");
    const auto x = sortedKeys(a), y = sortedKeys(b);
    const std::size_t n = std::min(x.size(), y.size());
    for (std::size_t i = 0; i < n; ++i) {
        if (std::get<0>(x[i]) != std::get<0>(y[i])) e.insert("onset");
        if (std::get<1>(x[i]) != std::get<1>(y[i])) e.insert("duration");
        if (std::get<2>(x[i]) != std::get<2>(y[i])) e.insert("pitch");
        if (std::get<3>(x[i]) != std::get<3>(y[i])) e.insert("velocity");
    }
    return e;
}

double chordToneShare(const std::vector<Note>& notes, const Context& ctx) {
    int with = 0, tones = 0;
    for (const auto& n : notes) {
        const ChordEvent* ch = ctx.chordAt(n.start);
        if (!ch || ch->pitchClasses.empty()) continue;
        ++with;
        if (std::any_of(ch->pitchClasses.begin(), ch->pitchClasses.end(), [&](int c) { return pcOf(c) == pcOf(n.pitch); })) ++tones;
    }
    return with ? static_cast<double>(tones) / with : 0.0;
}

std::string bars(const std::vector<int>& v) {
    std::string s;
    for (int b : v) s += (s.empty() ? "" : ",") + std::to_string(b);
    return s.empty() ? "none" : s;
}

}  // namespace

Result<ControlResponseReport> controlResponse(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& input,
                                              const std::string& param, std::vector<double> values,
                                              const std::set<std::string>& declared, std::uint64_t seed) {
    using R = Result<ControlResponseReport>;
    auto info = reg.info(id);
    if (!info) return R::fail("control.unknown_engine", "no engine " + id);
    const auto& ps = info.value().params;
    // The shared op-parameter validator (as chart-morph --params): an unknown name, a value outside the range or a
    // fraction for a whole-number parameter is refused before anything runs.
    auto spec = std::find_if(ps.begin(), ps.end(), [&](const ParamSpec& p) { return p.name == param; });
    if (spec == ps.end()) return checkStrategyParam(info.value(), param, 0.0).error();  // params.unknown
    for (double v : values)
        if (auto st = checkStrategyParam(info.value(), param, v); !st) return st.error();
    if (values.empty()) {
        values = {spec->min, spec->def, spec->max};
        // A narrow whole-number range is probed at every value (rg_hemiola's variant: 1 and 2 are the two figures; on the fixture's seed the default already plays 2).
        if (spec->integer && spec->max - spec->min <= 8)
            for (double v = spec->min + 1; v < spec->max; v += 1) values.push_back(v);
    }
    ControlResponseReport rep;
    rep.engine = id;
    rep.param = param;
    rep.defaultValue = spec->def;
    auto runAt = [&](double v) {
        StrategyInput in = input;
        in.params[param] = v;
        return reg.run(id, in, RandomStream(seed));
    };
    auto base = runAt(spec->def);
    if (!base) return R::fail("control.default_failed", base.error().code + ": " + base.error().message);
    const auto baseBars = byBar(base.value(), input, true);
    const auto baseGrid = grid(base.value(), input);
    std::vector<double> order{spec->def};
    for (double v : values)
        if (v != spec->def) order.push_back(v);
    for (double v : order) {
        ControlSettingResult s;
        s.value = v;
        auto run = v == spec->def ? base : runAt(v);
        if (!run) {
            s.error = run.error().code + ": " + run.error().message;
            rep.settings.push_back(s);
            continue;
        }
        const auto& notes = run.value();
        s.ok = true;
        s.notes = static_cast<int>(notes.size());
        s.sameGridAsDefault = grid(notes, input) == baseGrid;
        const auto mine = byBar(notes, input, false);
        const auto mineV = byBar(notes, input, true);
        const auto first = mine.find(0);
        for (int b = 0; b < input.bars; ++b) {
            const auto it = mine.find(b);
            if (it == mine.end()) s.silentBars.push_back(b + 1);
            else if (b > 0 && first != mine.end() && it->second == first->second) s.restartBars.push_back(b + 1);
            const auto x = mineV.find(b);
            const auto y = baseBars.find(b);
            const bool same = (x == mineV.end() && y == baseBars.end()) || (x != mineV.end() && y != baseBars.end() && x->second == y->second);
            if (!same) s.changedBars.push_back(b + 1);
        }
        for (const auto& e : effects(base.value(), notes)) rep.measuredEffects.insert(e);
        rep.settings.push_back(s);
    }
    for (const auto& e : rep.measuredEffects)
        if (!declared.count(e)) rep.undeclaredEffects.insert(e);
    return rep;
}

std::vector<std::string> controlResponseLines(const ControlResponseReport& r) {
    std::vector<std::string> out;
    for (const auto& s : r.settings) {
        char v[32];
        std::snprintf(v, sizeof v, "%g", s.value);
        std::string line = r.engine + " " + r.param + "=" + v + (s.value == r.defaultValue ? " (default)" : "") + ": ";
        if (!s.ok) {
            out.push_back(line + "failed (" + s.error + ")");
            continue;
        }
        line += std::to_string(s.notes) + " notes; grid " + (s.sameGridAsDefault ? "same as default" : "differs") + "; changed bars " +
                bars(s.changedBars) + "; silent bars " + bars(s.silentBars) + "; restart bars " + bars(s.restartBars);
        out.push_back(line);
    }
    std::string m, u;
    for (const auto& e : r.measuredEffects) m += (m.empty() ? "" : ",") + e;
    for (const auto& e : r.undeclaredEffects) u += (u.empty() ? "" : ",") + e;
    out.push_back(r.engine + " " + r.param + " changes: " + (m.empty() ? "nothing" : m) + (u.empty() ? "" : "; undeclared: " + u));
    return out;
}

Result<ChordResponsivenessReport> chordResponsiveness(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& input,
                                                      int shift, std::uint64_t seed) {
    using R = Result<ChordResponsivenessReport>;
    StrategyInput moved = input;
    for (auto& ch : moved.ctx.chords) {
        ch.root = pcOf(ch.root + shift);
        for (auto& p : ch.pitchClasses) p = pcOf(p + shift);
        if (ch.bass >= 0) ch.bass = pcOf(ch.bass + shift);
    }
    auto a = reg.run(id, input, RandomStream(seed));
    if (!a) return R::fail(a.error().code, a.error().message);
    auto b = reg.run(id, moved, RandomStream(seed));
    if (!b) return R::fail(b.error().code, b.error().message);
    ChordResponsivenessReport r;
    r.notesA = static_cast<int>(a.value().size());
    r.notesB = static_cast<int>(b.value().size());
    r.shareA = chordToneShare(a.value(), input.ctx);
    r.shareB = chordToneShare(b.value(), moved.ctx);
    r.shareAUnderB = chordToneShare(a.value(), moved.ctx);
    r.pitchesChanged = effects(a.value(), b.value()).count("pitch") > 0 || r.notesA != r.notesB;
    return r;
}

// ---------------- MG-1545 wiring: JSON ----------------
const std::vector<std::string>& controlEffectNames() {
    static const std::vector<std::string> names = {"pitch", "onset", "duration", "velocity", "count"};
    return names;
}

Json controlResponseJson(const ControlResponseReport& r) {
    auto bars = [](const std::vector<int>& v) {
        Json a = Json::array();
        for (int b : v) a.push(Json(b));
        return a;
    };
    auto names = [](const std::set<std::string>& v) {
        Json a = Json::array();
        for (const auto& x : v) a.push(Json(x));
        return a;
    };
    Json j = Json::object();
    j["engine"] = r.engine;
    j["param"] = r.param;
    j["default"] = r.defaultValue;
    Json settings = Json::array();
    for (const auto& s : r.settings) {
        Json e = Json::object();
        e["value"] = s.value;
        e["ok"] = s.ok;
        if (!s.ok) e["error"] = s.error;
        e["notes"] = s.notes;
        e["same_grid_as_default"] = s.sameGridAsDefault;
        e["silent_bars"] = bars(s.silentBars);
        e["restart_bars"] = bars(s.restartBars);
        e["changed_bars"] = bars(s.changedBars);
        settings.push(e);
    }
    j["settings"] = settings;
    j["measured_effects"] = names(r.measuredEffects);
    j["undeclared_effects"] = names(r.undeclaredEffects);
    return j;
}

Json chordResponsivenessJson(const ChordResponsivenessReport& r, int shift) {
    Json j = Json::object();
    j["shift"] = shift;
    j["share_a"] = r.shareA;
    j["share_b"] = r.shareB;
    j["share_a_under_b"] = r.shareAUnderB;
    j["pitches_changed"] = r.pitchesChanged;
    j["notes_a"] = r.notesA;
    j["notes_b"] = r.notesB;
    return j;
}

}  // namespace mg::gen
