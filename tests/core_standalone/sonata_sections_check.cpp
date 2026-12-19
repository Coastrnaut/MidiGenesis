// MG-1464: the af_sonata engine realises the sections of the classical_sonata_allegro template (af::sonataFormNotes,
// used by composeSong for a part with engine af_sonata in a sonata form). Test core.engine.sonata_sections:
//   1. plan over the template's sections (C major, register 60..84, seed 5): every bar of theme1 and recap_theme1 is
//      the same statement; theme2 bar k has recap_theme2 bar k's rhythm and every note four scale steps higher;
//      the transition starts at home and its last bar is four steps above its first; development bars differ from both
//      themes; the coda's last bar starts at home; exposition_repeat (80 bars = the exposition) repeats the exposition;
//   2. isSonataForm holds for the template and not for a verse-chorus template; sonataRole maps an unknown label to
//      development; a bar sum different from the span is form.infeasible;
//   3. a song with the template and Strings on af_sonata (humanize off) reports the plan, theme1 and recap_theme1 open
//      with the same pitch classes, and theme2 / recap_theme2 open with the same rhythm.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/generators/algorithmic_form.h"
#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

using Ev = std::tuple<Tick, Tick, int>;  // offset in bar, duration, pitch

std::vector<Ev> barEvents(const std::vector<Note>& notes, const TimeMap& tm, int bar) {
    const Tick a = tm.barToTick(bar), b = tm.barToTick(bar + 1);
    std::vector<Ev> v;
    for (const auto& n : notes)
        if (n.start >= a && n.start < b) v.emplace_back(n.start - a, n.duration, n.pitch);
    std::sort(v.begin(), v.end());
    return v;
}

int rank(const std::vector<int>& sp, int pitch) {
    auto it = std::find(sp.begin(), sp.end(), pitch);
    return it == sp.end() ? -1000 : static_cast<int>(it - sp.begin());
}

bool sameRhythm(const std::vector<Ev>& x, const std::vector<Ev>& y) {
    if (x.size() != y.size()) return false;
    for (std::size_t i = 0; i < x.size(); ++i)
        if (std::get<0>(x[i]) != std::get<0>(y[i]) || std::get<1>(x[i]) != std::get<1>(y[i])) return false;
    return true;
}

// Every note of x is `steps` scale steps above the matching note of y (same rhythm).
bool stepsAbove(const std::vector<int>& sp, const std::vector<Ev>& x, const std::vector<Ev>& y, int steps) {
    if (!sameRhythm(x, y) || x.empty()) return false;
    for (std::size_t i = 0; i < x.size(); ++i)
        if (rank(sp, std::get<2>(x[i])) - rank(sp, std::get<2>(y[i])) != steps) return false;
    return true;
}

}  // namespace

MG_TEST_MAIN_ARGS(sonata_sections_check, int, char**) {
    auto t = findArrangementTemplate("classical_sonata_allegro");
    CHECK(t.ok());
    std::vector<af::SonataSpan> spans;
    std::vector<std::string> labels;
    std::map<std::string, int> start;
    int total = 0;
    for (const auto& s : t.value().sections) {
        spans.push_back({s.label, s.bars});
        labels.push_back(s.label);
        start[s.label] = total;
        total += s.bars;
    }
    auto bars = [&](const std::string& l) {
        for (const auto& s : spans) if (s.label == l) return s.bars;
        return 0;
    };
    // 2. recognition
    CHECK(af::isSonataForm(labels));
    auto pop = findArrangementTemplate("song_key_lift");
    CHECK(pop.ok());
    std::vector<std::string> popLabels;
    for (const auto& s : pop.value().sections) popLabels.push_back(s.label);
    CHECK(!af::isSonataForm(popLabels));
    CHECK(af::sonataRole("cadenza") == "development");
    CHECK(af::sonataRole("recap_theme2") == "recap_theme2");

    StrategyInput in;
    in.role = TrackRole::Lead;
    in.startBar = 0;
    in.bars = total;
    in.low = 60;
    in.high = 84;
    RandomStream rng(5);
    auto plan = af::sonataFormNotes(spans, in, rng);
    CHECK(plan.ok());
    const auto& notes = plan.value();
    const TimeMap& tm = in.ctx.timeMap;
    std::vector<int> sp;
    for (int p = 60; p <= 84; ++p)
        if (theory::inScale(p, 0, in.ctx.scale())) sp.push_back(p);

    // 1. theme 1 = recapitulated theme 1, every bar
    const auto t1 = barEvents(notes, tm, start["theme1"]);
    CHECK(!t1.empty());
    for (int k = 0; k < bars("theme1"); ++k) CHECK(barEvents(notes, tm, start["theme1"] + k) == t1);
    for (int k = 0; k < bars("recap_theme1"); ++k) CHECK(barEvents(notes, tm, start["recap_theme1"] + k) == t1);
    // theme 2: four steps above the recapitulated theme 2, which is at home
    const auto r2 = barEvents(notes, tm, start["recap_theme2"]);
    for (int k = 0; k < bars("theme2"); ++k) CHECK(stepsAbove(sp, barEvents(notes, tm, start["theme2"] + k), r2, 4));
    for (int k = 0; k < bars("recap_theme2"); ++k) CHECK(barEvents(notes, tm, start["recap_theme2"] + k) == r2);
    CHECK(r2 != t1);
    // transition: from home to the dominant
    const auto tr0 = barEvents(notes, tm, start["transition"]);
    const auto trN = barEvents(notes, tm, start["transition"] + bars("transition") - 1);
    CHECK(stepsAbove(sp, trN, tr0, 4));
    const auto intro = barEvents(notes, tm, start["introduction"]);
    CHECK(tr0 == intro);  // the transition's first bar is the theme-1 fragment at home
    // development: fragments, never either theme
    for (int k = 0; k < bars("development"); ++k) {
        const auto d = barEvents(notes, tm, start["development"] + k);
        CHECK(!d.empty() && d != t1 && d != r2);
        CHECK(stepsAbove(sp, d, intro, 4 - k % 4));
    }
    // coda: theme 1, the last bar the fragment at home
    CHECK(barEvents(notes, tm, start["coda"]) == t1);
    CHECK(barEvents(notes, tm, start["coda"] + bars("coda") - 1) == intro);
    // retransition: dominant, last bar at home
    CHECK(stepsAbove(sp, barEvents(notes, tm, start["retransition"]), intro, 4));
    CHECK(barEvents(notes, tm, start["retransition"] + bars("retransition") - 1) == intro);
    // exposition repeat = exposition
    CHECK(bars("exposition_repeat") == bars("theme1") + bars("transition") + bars("theme2") + bars("closing"));
    for (int k = 0; k < bars("exposition_repeat"); ++k)
        CHECK(barEvents(notes, tm, start["exposition_repeat"] + k) == barEvents(notes, tm, start["theme1"] + k));
    // bar sum check
    in.bars = total + 1;
    RandomStream rng2(5);
    auto bad = af::sonataFormNotes(spans, in, rng2);
    CHECK(!bad.ok() && bad.error().code == "form.infeasible");

    // 3. song generation
    ComposeRequest req;
    req.title = "Sonata";
    req.preset = "pop";
    req.form = "classical_sonata_allegro";
    req.roles = {TrackRole::Strings};
    req.strategyOverride[TrackRole::Strings] = "af_sonata";
    req.seed = 9;
    req.humanize = false;
    ComposeReport rep;
    auto song = composeSong(req, &rep);
    if (!song.ok()) std::fprintf(stderr, "%s: %s\n", song.error().code.c_str(), song.error().message.c_str());
    CHECK(song.ok());
    bool noted = false;
    for (const auto& n : rep.notes) noted = noted || n.find("af_sonata realises the sonata sections") != std::string::npos;
    CHECK(noted);
    const Composition& c = song.value();
    const Track* strings = nullptr;
    for (const auto& tr : c.tracks)
        if (tr.role == TrackRole::Strings) strings = &tr;
    CHECK(strings != nullptr);
    auto pcs = [](const std::vector<Ev>& v) {
        std::vector<int> o;
        for (const auto& e : v) o.push_back(std::get<2>(e) % 12);
        return o;
    };
    const auto s1 = barEvents(strings->notes, c.timeMap, start["theme1"]);
    const auto s1r = barEvents(strings->notes, c.timeMap, start["recap_theme1"]);
    CHECK(!s1.empty() && sameRhythm(s1, s1r) && pcs(s1) == pcs(s1r));
    CHECK(sameRhythm(barEvents(strings->notes, c.timeMap, start["theme2"]), barEvents(strings->notes, c.timeMap, start["recap_theme2"])));
    std::printf("sonata_sections_check: OK\n");
    return 0;
}
