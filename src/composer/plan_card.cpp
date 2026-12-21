// Plan card (MG-451). Contract: specs/451-mg-451-plan-card/contracts/plan-card.md.
#include "midigenesis/composer/plan_card.h"

#include <algorithm>
#include <cmath>
#include <sstream>

#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/lead_composer.h"

namespace mg::composer {

namespace {

Error err(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

void expandBars(const std::vector<mgl::HarmonyBar>& bars, std::vector<std::string>& out, std::size_t cap) {
    for (const auto& b : bars) {
        if (out.size() >= cap) return;
        if (b.isGroup()) {
            for (int r = 0; r < b.repeat && out.size() < cap; ++r) expandBars(b.group, out, cap);
        } else {
            std::string s;
            for (const auto& c : b.chords) s += (s.empty() ? "" : " ") + c;
            out.push_back(s);
        }
    }
}

std::string number(double v) {
    std::ostringstream o;
    if (std::floor(v) == v) o << static_cast<long long>(v);
    else o << v;
    return o.str();
}

std::vector<std::pair<int, double>> tempoMap(const mgl::Document& p) {
    std::vector<std::pair<int, double>> out;
    for (const auto& t : p.tempos) out.emplace_back(t.at ? std::max(1, t.at->bar) : 1, t.bpm);
    if (out.empty()) out.emplace_back(1, 120.0);
    return out;
}

std::vector<std::pair<int, std::pair<int, int>>> meterMap(const mgl::Document& p) {
    std::vector<std::pair<int, std::pair<int, int>>> out;
    for (const auto& m : p.meters) out.push_back({m.bar ? std::max(1, *m.bar) : 1, {m.numerator, m.denominator}});
    if (out.empty()) out.push_back({1, {4, 4}});
    return out;
}

template <class T>
T inForce(const std::vector<std::pair<int, T>>& map, int bar) {
    T v = map.front().second;
    int best = -1;
    for (const auto& [b, x] : map)
        if (b <= bar && b >= best) {
            best = b;
            v = x;
        }
    return v;
}

std::string meterText(const std::pair<int, int>& m) { return std::to_string(m.first) + "/" + std::to_string(m.second); }

// MG-3776: each tempo point after the first, against the song tempo (the first), compared as the card prints them.
std::vector<PlanCardTempoChange> tempoChangesOf(const std::vector<std::pair<int, double>>& tempos) {
    std::vector<PlanCardTempoChange> out;
    for (std::size_t i = 1; i < tempos.size(); ++i) {
        PlanCardTempoChange t;
        t.bar = tempos[i].first;
        t.bpm = tempos[i].second;
        const std::string now = number(t.bpm);
        if (now == number(tempos[i - 1].second)) t.kind = TempoChangeKind::Unchanged;
        else if (now == number(tempos.front().second)) t.kind = TempoChangeKind::Reset;
        else t.kind = TempoChangeKind::Override;
        out.push_back(t);
    }
    return out;
}

// MG-3776: the cells where generation regroups a theme written in another metre (the compiler's own rule, MG-1400).
std::vector<PlanCardMetreConflict> metreConflictsOf(const mgl::Document& plan) {
    std::vector<PlanCardMetreConflict> out;
    const auto tl = mgl::buildTimeline(plan);
    if (!tl.ok()) return out;
    const auto arr = mgl::compileArrangement(plan, *tl.timeline);
    if (!arr.ok()) return out;
    const auto meters = meterMap(plan);
    for (const auto& cell : arr.arrangement->cells) {
        if (cell.muted || !cell.engine.empty() || cell.theme.empty() || cell.section >= arr.arrangement->sections.size()) continue;
        const auto& sec = arr.arrangement->sections[cell.section];
        if (!mgl::themeBars(plan, cell.theme, *tl.timeline, sec.startBar, sec.bars)) continue;
        const mgl::MeterStmt* m = mgl::themeMeter(plan, cell.theme);
        if (!m) continue;
        PlanCardMetreConflict c;
        c.section = sec.name;
        c.startBar = sec.startBar;
        c.bars = sec.bars;
        c.track = cell.track < arr.arrangement->tracks.size() ? arr.arrangement->tracks[cell.track].name : std::string();
        c.theme = cell.theme;
        c.themeMeter = {m->numerator, m->denominator};
        c.sectionMeter = inForce(meters, sec.startBar);
        for (int k = 0; k < sec.bars; ++k) {
            const auto bm = inForce(meters, sec.startBar + k);
            if (static_cast<long long>(bm.first) * m->denominator != static_cast<long long>(m->numerator) * bm.second) {
                c.sectionMeter = bm;
                break;
            }
        }
        out.push_back(std::move(c));
    }
    return out;
}

}  // namespace

std::string_view tempoChangeKindName(TempoChangeKind k) {
    switch (k) {
        case TempoChangeKind::Reset: return "reset";
        case TempoChangeKind::Override: return "override";
        case TempoChangeKind::Unchanged: return "unchanged";
    }
    return "override";
}

std::string_view planSourceName(PlanSource s) {
    switch (s) {
        case PlanSource::Accepted: return "accepted";
        case PlanSource::Detached: return "detached";
        case PlanSource::Preview: return "preview";
    }
    return "accepted";
}

std::optional<double> estimatePlanSeconds(const mgl::Document& plan) {
    int total = 0;
    for (const auto& s : plan.sections) total += std::max(0, s.bars);
    if (plan.sections.empty() || total == 0) return std::nullopt;
    const auto tempos = tempoMap(plan);
    const auto meters = meterMap(plan);
    double seconds = 0;
    for (int bar = 1; bar <= total; ++bar) {
        const auto m = inForce(meters, bar);
        const double bpm = inForce(tempos, bar);
        const double quarters = 4.0 * m.first / m.second;
        seconds += quarters * 60.0 / bpm;
    }
    return seconds;
}

std::string describeDuration(double seconds) {
    const long long total = std::llround(seconds);
    const long long m = total / 60, s = total % 60;
    std::string out = "about ";
    if (m > 0) out += std::to_string(m) + " min ";
    out += std::to_string(s) + " s (estimate)";
    return out;
}

Result<PlanCard> buildPlanCard(const mgl::Document& plan, PlanSource source, std::string detachReason) {
    PlanCard c;
    c.source = source;
    c.detachReason = std::move(detachReason);
    c.title = plan.title;
    if (plan.key) c.key = plan.key->tonic + " " + plan.key->mode;
    c.tempos = tempoMap(plan);
    if (plan.tempos.empty()) c.tempos.clear();
    c.meters = meterMap(plan);
    if (plan.meters.empty()) c.meters.clear();
    c.tempoChanges = tempoChangesOf(c.tempos);  // MG-3776
    c.metreConflicts = metreConflictsOf(plan);  // MG-3776
    int start = 1;
    for (const auto& s : plan.sections) {
        PlanCardSection cs;
        cs.name = s.name;
        cs.type = s.type;
        cs.startBar = start;
        cs.bars = s.bars;
        cs.energy = s.energy;
        cs.energyTo = s.energyTo;
        const mgl::HarmonyStmt* h = nullptr;
        for (const auto& hs : plan.harmonies)
            if ((s.harmony && hs.name == *s.harmony) || (!s.harmony && hs.name == "main")) h = &hs;
        if (h) {
            cs.harmony = h->name;
            std::vector<std::string> expanded;
            expandBars(h->bars, expanded, static_cast<std::size_t>(std::max(0, s.bars)) + 1);
            if (!expanded.empty())
                for (int b = 0; b < s.bars; ++b) {
                    if (cs.chordBars.size() < kMaxListedChordBars) cs.chordBars.push_back(expanded[static_cast<std::size_t>(b) % expanded.size()]);
                    else ++cs.moreBars;
                }
        }
        start += std::max(0, s.bars);
        c.sections.push_back(std::move(cs));
    }
    c.totalBars = start - 1;
    for (const auto& t : plan.themes) {
        PlanCardTheme ct;
        ct.name = t.name;
        ct.from = t.from;
        ct.motifLength = t.intervals ? t.intervals->steps.size() + 1 : t.motif.size();
        ct.development = t.development;
        for (const auto& tr : t.transforms) ct.transforms.push_back(tr.op);
        c.themes.push_back(std::move(ct));
    }
    for (const auto& t : plan.tracks) c.tracks.push_back({t.name, t.instrument, t.role, t.engine, t.theme});
    c.estimatedSeconds = estimatePlanSeconds(plan);

    // plain-language lines
    auto& L = c.lines;
    switch (source) {
        case PlanSource::Accepted: L.push_back("This is the accepted plan of the current version."); break;
        case PlanSource::Detached:
            L.push_back("This plan is detached: the music was edited after it, so it is shown for reference only" +
                        (c.detachReason.empty() ? std::string(".") : " (" + c.detachReason + ")."));
            break;
        case PlanSource::Preview: L.push_back("This is a preview planned offline from your brief; nothing has been saved or changed."); break;
    }
    if (c.title) L.push_back("Title: " + *c.title + ".");
    std::string setting;
    if (c.key) setting += "Key " + *c.key;
    if (!c.tempos.empty()) {
        setting += (setting.empty() ? "" : ", ") + std::string("tempo ") + number(c.tempos.front().second) + " BPM";
        for (const auto& t : c.tempoChanges) {  // MG-3776: a reset reads differently from an override
            const std::string at = " BPM at bar " + std::to_string(t.bar);
            if (t.kind == TempoChangeKind::Reset) setting += " returning to the song tempo of " + number(t.bpm) + at + " (tempo reset)";
            else if (t.kind == TempoChangeKind::Override) setting += " changing to " + number(t.bpm) + at + " (tempo override)";
            else setting += " staying at " + number(t.bpm) + at;
        }
    }
    if (!c.meters.empty()) {
        setting += (setting.empty() ? "" : ", ") + std::string("meter ") + std::to_string(c.meters.front().second.first) + "/" +
                   std::to_string(c.meters.front().second.second);
        for (std::size_t i = 1; i < c.meters.size(); ++i)
            setting += " changing to " + std::to_string(c.meters[i].second.first) + "/" + std::to_string(c.meters[i].second.second) +
                       " at bar " + std::to_string(c.meters[i].first);
    }
    if (!setting.empty()) L.push_back(setting + ".");
    if (c.sections.empty()) {
        L.push_back("The plan has no sections yet.");
    } else {
        L.push_back(std::to_string(c.sections.size()) + " sections, " + std::to_string(c.totalBars) + " bars, " +
                    describeDuration(*c.estimatedSeconds) + ".");
        for (const auto& s : c.sections) {
            std::string line = s.name + (s.type ? " (" + *s.type + ")" : "") + ": bars " + std::to_string(s.startBar) + "-" +
                               std::to_string(s.startBar + s.bars - 1) + ", " + std::to_string(s.bars) + " bars";
            if (s.energy) line += ", energy " + number(*s.energy) + (s.energyTo ? " rising to " + number(*s.energyTo) : "");
            if (s.chordBars.empty()) line += "; no chords set";
            else {
                line += "; chords";
                for (const auto& b : s.chordBars) line += " | " + b;
                line += " |";
                if (s.moreBars) line += " and " + std::to_string(s.moreBars) + " more bars";
            }
            L.push_back(line + ".");
        }
    }
    for (const auto& m : c.metreConflicts)  // MG-3776: named before generation
        L.push_back("Metre conflict in section " + m.section + " (bars " + std::to_string(m.startBar) + "-" + std::to_string(m.startBar + m.bars - 1) +
                    "): track " + m.track + " plays theme " + m.theme + ", written in " + meterText(m.themeMeter) + ", in " +
                    meterText(m.sectionMeter) + " bars; generation will fit each written bar into one bar of the section.");
    for (const auto& t : c.themes) {
        std::string line = "Theme " + t.name + ": " + std::to_string(t.motifLength) + " notes";
        if (t.from) line += ", derived from " + *t.from;
        if (t.development) line += ", developed by " + *t.development;
        if (!t.transforms.empty()) {
            line += ", transformed by";
            for (const auto& x : t.transforms) line += " " + x;
        }
        L.push_back(line + ".");
    }
    for (const auto& t : c.tracks) {
        std::string line = "Track " + t.name;
        if (t.instrument) line += ": " + *t.instrument;
        if (t.role) line += (t.instrument ? ", " : ": ") + *t.role;
        if (t.theme) line += ", plays theme " + *t.theme;
        L.push_back(line + ".");
    }

    auto text = mgl::formatText(plan);
    if (!text.ok()) return err("composer.plan.format", "The plan cannot be shown as MGL text.");
    c.advancedText = *text.text;
    return c;
}

bool advancedMatches(const PlanCard& card, const mgl::Document& plan) {
    auto parsed = mgl::parseText(card.advancedText);
    if (!parsed.ok()) return false;
    return mgl::sameAst(*parsed.document, plan) && mgl::dumpCanonical(*parsed.document) == mgl::dumpCanonical(plan);
}

Result<std::optional<PlanCard>> planCardForSong(ws::WorkspaceService& service, std::string_view branch) {
    auto snap = service.snapshot(branch);
    if (!snap.ok()) return snap.error();
    const auto& env = snap.value().envelope;
    if (env.planState == ws::PlanState::None || !env.plan) return std::optional<PlanCard>{};
    auto card = buildPlanCard(*env.plan, env.planState == ws::PlanState::Detached ? PlanSource::Detached : PlanSource::Accepted,
                              env.detachReason);
    if (!card.ok()) return card.error();
    return std::optional<PlanCard>(std::move(card).take());
}

Result<PlanCard> planCardFromBrief(const SongBrief& b) {
    if (briefIsEmpty(b)) return err("composer.brief.empty", "Describe the song or set at least one musical field first.");
    if (auto st = validateBrief(b); !st.ok()) return st.error();
    if (auto ref = briefArtistReference(b))
        return err("composer.brief.artist_reference", "The brief asks to imitate an artist or a work ('" + ref->substr(0, 80) + "').");
    auto lead = orch::planComposition(toCompositionBrief(b));
    if (!lead.ok()) return err("composer.plan.brief", "The offline planner could not plan this brief: " + lead.error.message);
    return buildPlanCard(lead.plan->plan, PlanSource::Preview);
}

orch::PlanDraft planDraftFromCard(const PlanCard& card, const std::optional<SongBrief>& brief) {
    orch::PlanDraft d = orch::defaultPlanDraft();
    if (brief) d.brief = toPlanBrief(*brief, d.brief);
    if (card.title && !card.title->empty()) d.name = *card.title;
    if (card.key) d.brief.key = *card.key;
    if (!card.tempos.empty() && std::isfinite(card.tempos.front().second))
        d.brief.tempoBpm = static_cast<int>(std::lround(card.tempos.front().second));
    if (!card.meters.empty()) {
        d.brief.meterNumerator = card.meters.front().second.first;
        d.brief.meterDenominator = card.meters.front().second.second;
    }
    if (card.estimatedSeconds && std::isfinite(*card.estimatedSeconds))
        d.brief.targetSeconds = static_cast<int>(std::lround(*card.estimatedSeconds));
    if (!card.sections.empty()) {
        d.sections.clear();
        for (const auto& s : card.sections) d.sections.push_back(orch::PlanSection{s.name, s.bars});
    }
    return d;
}

}  // namespace mg::composer
