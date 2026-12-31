// MG-3362: see control_sweep.h.
#include "midigenesis/orchestration/control_sweep.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

#include "midigenesis/ai/ai.h"
#include "midigenesis/analysis/experiment_stats.h"

namespace mg::orch {
namespace {

constexpr std::uint64_t kFirstSeed = 20261203;  // the project's experiment seed base

std::string place(Tick tick, int ppq) {
    const Rational at(tick, ppq);
    return std::to_string(at.num) + "/" + std::to_string(at.den);
}

std::string two(double v) {
    char text[32];
    std::snprintf(text, sizeof text, "%.2f", v);
    return text;
}

Json six(double v) { return Json(std::round(v * 1e6) / 1e6); }
Json six(const std::optional<double>& v) { return v ? six(*v) : Json(); }

SweepCell makeCell(const SweepControl& control, const SweepDesign& design, const std::string& preset, std::uint64_t seed) {
    SweepCell cell;
    cell.preset = preset;
    cell.seed = seed;
    ai::ConstraintSet asked;
    asked.genre = preset;
    const auto plan = ai::planFromConstraints(asked, seed);
    if (!plan.ok()) {
        cell.songs.resize(design.settings.size());
        cell.failure = plan.error().code + ": " + plan.error().message;
        return cell;
    }
    for (const double setting : design.settings) {
        gen::ComposeRequest request = ai::requestFromPlan(plan.value(), seed);
        control.apply(request, setting);
        const auto song = gen::composeSong(request);
        if (song.ok()) {
            cell.songs.push_back(readSweepSong(song.value()));
        } else {
            cell.songs.push_back(std::nullopt);
            if (cell.failure.empty()) cell.failure = song.error().code + ": " + song.error().message;
        }
    }
    return cell;
}

void findMoved(const SweepCell& cell, const std::vector<double>& settings, std::vector<SweepMoved>& moved) {
    const auto first = std::find_if(cell.songs.begin(), cell.songs.end(), [](const auto& s) { return s.has_value(); });
    if (first == cell.songs.end()) return;
    for (const auto& [name, field] : {std::pair{"key", &SweepSong::key}, {"metre", &SweepSong::metre}, {"sections", &SweepSong::sections}, {"tempo", &SweepSong::tempo}}) {
        SweepMoved m{name, cell.preset, cell.seed, {}};
        for (std::size_t i = 0; i < cell.songs.size(); ++i)
            if (cell.songs[i] && (*cell.songs[i]).*field != (**first).*field) m.settings.push_back(settings[i]);
        if (!m.settings.empty()) moved.push_back(std::move(m));
    }
}

// The mean over parts of each part's mean velocity, using only the parts that have notes at every setting.
std::vector<std::optional<double>> loudnessOf(const SweepCell& cell) {
    std::map<std::string, std::size_t> seen;
    for (const auto& song : cell.songs)
        if (song)
            for (const auto& [part, unused] : song->partVelocity) ++seen[part];
    std::vector<std::optional<double>> out;
    for (const auto& song : cell.songs) {
        double sum = 0;
        int parts = 0;
        if (song)
            for (const auto& [part, velocity] : song->partVelocity)
                if (seen[part] == cell.songs.size()) {
                    sum += velocity;
                    ++parts;
                }
        out.push_back(parts ? std::optional<double>(sum / parts) : std::nullopt);
    }
    return out;
}

const std::vector<std::string>& verdictOrder() {
    static const std::vector<std::string> order{"off_target", "undetermined", "inert", "reversed", "weak", "responsive"};
    return order;
}

std::string textOf(const SweepReport& r) {
    std::string out;
    for (const auto& c : r.controls) {
        out += c.id + ": " + c.verdict;
        for (std::size_t i = 0; i < c.namedPresets.size(); ++i) out += (i ? ", " : " in ") + c.namedPresets[i];
        out += "\n";
        for (const auto& p : c.presets)
            out += "  " + p.preset + ": " + p.verdict + (p.medianRho ? ", median rho " + two(*p.medianRho) : std::string()) + ", " + std::to_string(p.available) +
                   " of " + std::to_string(p.cells) + " seeds\n";
        for (const auto& m : c.moved) {
            out += "  " + m.field + " also moved in " + m.preset + ", seed " + std::to_string(m.seed) + ", at";
            for (const double s : m.settings) out += " " + two(s);
            out += "\n";
        }
        if (c.verdict == "responsive") out += "  A higher setting makes the music busier (more notes per bar).\n";
    }
    return out + "creativity: not swept: it acts as steps\n";
}

}  // namespace

const std::vector<SweepControl>& shippedSweepControls() {
    static const std::vector<SweepControl> controls{
        {"complexity", [](gen::ComposeRequest& r, double s) { ai::applyWizardDials(r, s, 0.5); }, 1},
        {"energy",
         [](gen::ComposeRequest& r, double s) {
             for (auto& section : r.sections) section.energy = s;
         },
         1}};
    return controls;
}

SweepDesign sweepDesign(int settings, int seeds, std::vector<std::string> presets) {
    SweepDesign d;
    for (int i = 0; i < settings; ++i) d.settings.push_back(static_cast<double>(i) / (settings - 1));
    for (int i = 0; i < seeds; ++i) d.seeds.push_back(kFirstSeed + static_cast<std::uint64_t>(i));
    d.presets = std::move(presets);
    return d;
}

SweepSong readSweepSong(const Composition& c) {
    SweepSong s;
    std::size_t notes = 0;
    std::map<std::string, int> names;
    for (const auto& t : c.tracks) {
        if (t.notes.empty()) continue;
        notes += t.notes.size();
        long long sum = 0;
        for (const auto& n : t.notes) sum += n.velocity;
        s.partVelocity.emplace_back(t.name + "#" + std::to_string(++names[t.name]), static_cast<double>(sum) / static_cast<double>(t.notes.size()));
    }
    const int bars = c.totalBars();
    if (bars > 0) s.notesPerBar = static_cast<double>(notes) / bars;
    for (const auto& t : c.timeMap.tempos()) s.tempo += place(t.tick, c.timeMap.ppq()) + "=" + std::to_string(t.microsPerQuarter) + ";";
    for (const auto& m : c.timeMap.meters()) s.metre += std::to_string(m.bar) + "=" + std::to_string(m.numerator) + "/" + std::to_string(m.denominator) + ";";
    s.key = std::to_string(c.key.tonic) + " " + c.key.scale + ";";
    for (const auto& k : c.keyChanges) s.key += std::to_string(k.bar) + "=" + std::to_string(k.key.tonic) + " " + k.key.scale + ";";
    s.sections = std::to_string(c.sections.size()) + ";";
    for (const auto& x : c.sections) s.sections += x.label + "=" + std::to_string(x.startBar) + "+" + std::to_string(x.bars) + ";";
    return s;
}

ControlVerdict judgeSweep(const std::string& id, int sign, const SweepDesign& design, std::vector<SweepCell> cells) {
    ControlVerdict out;
    out.id = id;
    for (auto& cell : cells) {
        cell.available = cell.songs.size() == design.settings.size() && std::all_of(cell.songs.begin(), cell.songs.end(), [](const auto& s) { return s.has_value(); });
        cell.loudness = loudnessOf(cell);
        cell.rho.reset();
        if (!cell.available) continue;
        std::vector<double> target;
        for (const auto& s : cell.songs) target.push_back(s->notesPerBar);
        const bool same = std::all_of(target.begin(), target.end(), [&](double v) { return v == target.front(); });
        cell.rho = same ? 0.0 : xstats::spearman(design.settings, target);
    }
    for (const auto& cell : cells) findMoved(cell, design.settings, out.moved);
    for (const auto& preset : design.presets) {
        PresetVerdict p;
        p.preset = preset;
        std::vector<double> rhos;
        bool inert = true;
        for (const auto& cell : cells) {
            if (cell.preset != preset) continue;
            ++p.cells;
            if (!cell.available) continue;
            ++p.available;
            rhos.push_back(*cell.rho);
            for (const auto& s : cell.songs) inert = inert && s->notesPerBar == cell.songs.front()->notesPerBar;
        }
        if (!rhos.empty()) p.medianRho = xstats::median(rhos);
        const double effect = p.medianRho.value_or(0.0) * sign;
        const bool leaks = std::any_of(out.moved.begin(), out.moved.end(), [&](const SweepMoved& m) { return m.preset == preset; });
        // A tiny allowance, so that a rho of exactly 0.8 in decimal is not lost to its binary form.
        constexpr double kEdge = 1e-9;
        if (leaks) p.verdict = "off_target";
        else if (p.available * 2 < p.cells || p.available == 0) p.verdict = "undetermined";
        else if (inert) p.verdict = "inert";
        else if (effect <= -kResponsiveRho + kEdge) p.verdict = "reversed";
        else if (effect < kResponsiveRho - kEdge) p.verdict = "weak";
        else p.verdict = "responsive";
        out.presets.push_back(std::move(p));
    }
    for (const auto& verdict : verdictOrder()) {
        for (const auto& p : out.presets)
            if (p.verdict == verdict) out.namedPresets.push_back(p.preset);
        if (out.namedPresets.empty()) continue;
        out.verdict = verdict;
        break;
    }
    if (out.verdict == "responsive") out.namedPresets.clear();
    out.cells = std::move(cells);
    return out;
}

bool SweepReport::pass() const {
    return !controls.empty() && std::all_of(controls.begin(), controls.end(), [](const auto& c) { return c.verdict == "responsive"; });
}

SweepReport sweepControls(const std::vector<SweepControl>& controls, const SweepDesign& design) {
    SweepReport r;
    r.design = design;
    for (const auto& control : controls) {
        std::vector<SweepCell> cells;
        for (const auto& preset : design.presets)
            for (const auto seed : design.seeds) cells.push_back(makeCell(control, design, preset, seed));
        r.controls.push_back(judgeSweep(control.id, control.sign, design, std::move(cells)));
    }
    return r;
}

Json toJson(const SweepReport& r) {
    Json out = Json::object();
    out["schema"] = "mg.lab.sweep/1";
    Json design = Json::object(), settings = Json::array(), seeds = Json::array(), presets = Json::array();
    for (const double s : r.design.settings) settings.push(six(s));
    for (const auto s : r.design.seeds) seeds.push(Json(s));
    for (const auto& p : r.design.presets) presets.push(p);
    design["settings"] = std::move(settings);
    design["seeds"] = std::move(seeds);
    design["presets"] = std::move(presets);
    out["design"] = std::move(design);
    out["target"] = "notes_per_bar";
    Json controls = Json::array();
    for (const auto& c : r.controls) {
        Json j = Json::object();
        j["id"] = c.id;
        j["verdict"] = c.verdict;
        Json named = Json::array(), perPreset = Json::array(), cells = Json::array(), moved = Json::array();
        for (const auto& p : c.namedPresets) named.push(p);
        for (const auto& p : c.presets) {
            Json one = Json::object();
            one["preset"] = p.preset;
            one["verdict"] = p.verdict;
            one["cells"] = p.cells;
            one["available_cells"] = p.available;
            one["median_rho"] = six(p.medianRho);
            perPreset.push(std::move(one));
        }
        for (const auto& cell : c.cells) {
            Json one = Json::object(), target = Json::array(), loudness = Json::array();
            one["preset"] = cell.preset;
            one["seed"] = Json(cell.seed);
            one["available"] = cell.available;
            one["failure"] = cell.failure.empty() ? Json() : Json(cell.failure);
            one["rho"] = six(cell.rho);
            for (const auto& s : cell.songs) target.push(s ? six(s->notesPerBar) : Json());
            for (const auto& l : cell.loudness) loudness.push(six(l));
            one["notes_per_bar"] = std::move(target);
            one["loudness"] = std::move(loudness);
            cells.push(std::move(one));
        }
        for (const auto& m : c.moved) {
            Json one = Json::object(), at = Json::array();
            one["field"] = m.field;
            one["preset"] = m.preset;
            one["seed"] = Json(m.seed);
            for (const double s : m.settings) at.push(six(s));
            one["settings"] = std::move(at);
            moved.push(std::move(one));
        }
        j["named_presets"] = std::move(named);
        j["presets"] = std::move(perPreset);
        j["cells"] = std::move(cells);
        j["moved"] = std::move(moved);
        controls.push(std::move(j));
    }
    out["controls"] = std::move(controls);
    Json creativity = Json::object();
    creativity["id"] = "creativity";
    creativity["reason"] = "not swept: it acts as steps";
    Json skipped = Json::array();
    skipped.push(std::move(creativity));
    out["not_swept"] = std::move(skipped);
    out["pass"] = r.pass();
    out["text"] = textOf(r);
    return out;
}

}  // namespace mg::orch
