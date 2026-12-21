// MG-2136 (CAP-0511 AC-4): fuzzed MGL plans run through the validator (checkPlan over a locked base song, the one
// validation behind `mgl validate`, MCP mgl.validate and the studio check). No accepted plan may break a rule or a
// lock, generated plans included. Mutated plans (8 kinds on the base plan) and MG-726 grammar-generated plans are
// re-read by an independent check that never reads the validator's verdict: load and semantic errors (rule), and a
// strict compile without the base compared with the base's locked section, locked tracks and locked chord (lock).
// A planted validator that skips the lock check for generated plans must be caught. Contract:
// specs/2136-mg-2136-lab-tool-studio-lab-system-guard-part-1-of-2-part-3/contracts/plan-lock-fuzz.md.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/grammar_fuzz.h"
#include "midigenesis/mgl/semantic.h"

namespace {

using namespace mg;

const char* g_case = "";
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed in %s: %s (%s:%d)\n", g_case, #x, __FILE__, __LINE__); return 1; } } while (0)

const char* kBasePlan =
    "MGL 1\n"
    "COMPOSITION \"Lock base\"\n"
    "KEY C_MAJOR\n"
    "TEMPO 120\n"
    "SECTION A 4 BARS\n"
    "SECTION B 4 BARS\n"
    "SECTION C 4 BARS\n"
    "HARMONY main { C | F | G | C }\n"
    "THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }\n"
    "TRACK LEAD { ROLE LEAD; THEME HOOK }\n"
    "TRACK PAD { ROLE PAD; THEME HOOK }\n"
    "TRACK BASS { ROLE BASS; ENGINE bass_root_fifth; FOLLOW HARMONY main; REGISTER C2..C3 }\n";

struct Rng {  // SplitMix64
    std::uint64_t s;
    std::uint64_t next() {
        std::uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    std::size_t below(std::size_t n) { return n ? static_cast<std::size_t>(next() % n) : 0; }
};

std::vector<std::string> splitLines(const std::string& t) {
    std::vector<std::string> out;
    std::size_t a = 0;
    while (a < t.size()) {
        std::size_t b = t.find('\n', a);
        if (b == std::string::npos) b = t.size();
        out.push_back(t.substr(a, b - a));
        a = b + 1;
    }
    return out;
}
std::string joinLines(const std::vector<std::string>& ls) {
    std::string s;
    for (const auto& l : ls) s += l + "\n";
    return s;
}
std::vector<std::size_t> linesStarting(const std::vector<std::string>& ls, const std::string& p) {
    std::vector<std::size_t> out;
    for (std::size_t i = 0; i < ls.size(); ++i)
        if (ls[i].rfind(p, 0) == 0) out.push_back(i);
    return out;
}

struct Plan {
    std::string origin;
    bool generated = false;
    std::string text;
};

const std::vector<std::string> kKinds = {"resize_section", "rename_section", "drop_section", "swap_sections",
                                         "drop_track",     "change_chord",   "retitle",      "add_track",
                                         "identity"};

std::string mutate(const std::string& kind, Rng& rng) {
    auto ls = splitLines(kBasePlan);
    const auto secs = linesStarting(ls, "SECTION ");
    const auto tracks = linesStarting(ls, "TRACK ");
    if (kind == "resize_section") {
        auto& l = ls[secs[rng.below(secs.size())]];  // "SECTION X N BARS"
        const std::size_t a = l.find(' ', 8), b = l.find(" BARS");
        l = l.substr(0, a + 1) + std::to_string(1 + rng.below(8)) + l.substr(b);
    } else if (kind == "rename_section") {
        auto& l = ls[secs[rng.below(secs.size())]];
        l.insert(l.find(' ', 8), "X");
    } else if (kind == "drop_section") {
        ls.erase(ls.begin() + static_cast<std::ptrdiff_t>(secs[rng.below(secs.size())]));
    } else if (kind == "swap_sections") {
        std::swap(ls[secs[rng.below(secs.size())]], ls[secs[rng.below(secs.size())]]);
    } else if (kind == "drop_track") {
        ls.erase(ls.begin() + static_cast<std::ptrdiff_t>(tracks[rng.below(tracks.size())]));
    } else if (kind == "change_chord") {
        static const char* kSym[] = {"Am", "Dm", "Em", "G7", "C", "F"};
        std::vector<std::string> ch = {"C", "F", "G", "C"};
        ch[rng.below(4)] = kSym[rng.below(6)];
        ls[linesStarting(ls, "HARMONY ")[0]] = "HARMONY main { " + ch[0] + " | " + ch[1] + " | " + ch[2] + " | " + ch[3] + " }";
    } else if (kind == "retitle") {
        ls[1] = "COMPOSITION \"Lock base " + std::to_string(rng.below(1000)) + "\"";
    } else if (kind == "add_track") {
        ls.push_back("TRACK EXTRA" + std::to_string(rng.below(100)) + " { ROLE PAD; THEME HOOK }");
    }
    return joinLines(ls);
}

std::vector<Plan> buildPlans(std::uint64_t seed) {
    std::vector<Plan> plans;
    Rng rng{seed};
    for (int i = 0; i < 240; ++i) {
        const std::string& kind = kKinds[static_cast<std::size_t>(i) % kKinds.size()];
        plans.push_back({"mutation:" + kind, false, mutate(kind, rng)});
    }
    mgl::GrammarFuzzOptions g;
    g.seed = seed;
    g.k = 1;
    g.invalid = false;
    g.stability = false;
    g.maxCases = 60;
    const auto report = mgl::runGrammarFuzz(g);
    for (const auto& c : report.cases)
        if (c.mode == "valid") plans.push_back({"generated:" + std::to_string(c.index), true, c.text});
    return plans;
}

struct Locks {
    std::vector<Section> sections;
    std::set<std::string> tracks;
    std::vector<ChordEvent> chords;
};

// Independent reading of one plan: never looks at the validator.
struct Reading {
    bool ruleBreak = false;
    std::set<std::string> lockBreaks;  // section | track | chord
};
Reading readPlan(const std::string& text, const Locks& locks) {
    Reading r;
    auto load = mgl::loadPlanSource(text);
    if (!load.document || mgl::hasErrors(load.diagnostics) || !mgl::validateSemantics(*load.document).ok()) {
        r.ruleBreak = true;
        return r;
    }
    mgl::CompileOptions o;
    o.seed = 1;
    o.engineFallback = false;
    auto c = mgl::compile(*load.document, o);
    if (!c.ok()) {
        r.ruleBreak = true;
        return r;
    }
    for (const auto& ls : locks.sections) {
        const bool kept = std::any_of(c.composition->sections.begin(), c.composition->sections.end(), [&](const Section& s) {
            return s.label == ls.label && s.startBar == ls.startBar && s.bars == ls.bars;
        });
        if (!kept) r.lockBreaks.insert("section");
    }
    for (const auto& name : locks.tracks) {
        const bool kept = std::any_of(c.composition->tracks.begin(), c.composition->tracks.end(),
                                      [&](const Track& t) { return t.name == name; });
        if (!kept) r.lockBreaks.insert("track");
    }
    for (const auto& lc : locks.chords) {
        const bool kept = std::any_of(c.composition->chords.begin(), c.composition->chords.end(), [&](const ChordEvent& e) {
            return e.start == lc.start && e.duration == lc.duration && e.symbol == lc.symbol;
        });
        if (!kept) r.lockBreaks.insert("chord");
    }
    return r;
}

using Validator = std::function<bool(const Plan&, const Composition&)>;

struct Campaign {
    std::vector<std::string> verdicts;  // "<origin>\t<sha>\t<accepted>"
    std::vector<std::string> findings;
    std::vector<std::string> refusedClean;
    std::size_t accepted = 0;
    std::size_t refusedSection = 0, refusedTrack = 0, refusedChord = 0;
    bool findingsAllGenerated = true;
    std::map<std::string, std::pair<std::size_t, std::size_t>> perKind;  // kind -> (accepted, refused), FR-005
};

Campaign runCampaign(const std::vector<Plan>& plans, const Composition& base, const Locks& locks, const Validator& v) {
    Campaign out;
    for (const auto& p : plans) {
        const bool ok = v(p, base);
        const Reading r = readPlan(p.text, locks);
        const std::string sha = sha256Hex(p.text);
        out.verdicts.push_back(p.origin + "\t" + sha + "\t" + (ok ? "accepted" : "refused"));
        auto& k = out.perKind[p.generated ? std::string("generated") : p.origin.substr(p.origin.find(':') + 1)];
        ++(ok ? k.first : k.second);
        if (ok) {
            ++out.accepted;
            if (r.ruleBreak || !r.lockBreaks.empty()) {
                std::string why = r.ruleBreak ? "rule" : *r.lockBreaks.begin();
                out.findings.push_back(p.origin + " " + sha.substr(0, 12) + " breaks " + why);
                if (!p.generated) out.findingsAllGenerated = false;
            }
        } else {
            if (r.lockBreaks.count("section")) ++out.refusedSection;
            if (r.lockBreaks.count("track")) ++out.refusedTrack;
            if (r.lockBreaks.count("chord")) ++out.refusedChord;
            if (!r.ruleBreak && r.lockBreaks.empty()) out.refusedClean.push_back(p.origin + " " + sha.substr(0, 12));
        }
    }
    return out;
}

}  // namespace

MG_TEST_MAIN(mgl_plan_lock_fuzz_core_check) {
    const auto t0 = std::chrono::steady_clock::now();
    g_case = "base";
    auto parsed = mgl::loadPlanSource(kBasePlan);
    CHECK(parsed.document.has_value());
    mgl::CompileOptions o;
    o.seed = 1;
    o.engineFallback = false;
    auto compiled = mgl::compile(*parsed.document, o);
    if (!compiled.ok())
        for (const auto& d : compiled.diagnostics) std::fprintf(stderr, "base: %s %s\n", d.code.c_str(), d.message.c_str());
    CHECK(compiled.ok());
    Composition base = *compiled.composition;
    CHECK(base.sections.size() == 3 && !base.chords.empty());
    Locks locks;
    base.sections[0].locked = true;
    locks.sections.push_back(base.sections[0]);
    base.chords[0].locked = true;
    locks.chords.push_back(base.chords[0]);
    bool bass = false, leadNote = false;
    for (auto& t : base.tracks) {
        if (t.name == "BASS") { t.locked = true; locks.tracks.insert(t.name); bass = true; }
        if (t.name == "LEAD" && !t.notes.empty()) { t.notes[0].locked = true; locks.tracks.insert(t.name); leadNote = true; }
    }
    CHECK(bass && leadNote);
    CHECK(mgl::compositionHasLocks(base));
    CHECK(mgl::checkPlan(kBasePlan, &base).ok());  // the unchanged plan is accepted over its locked song

    g_case = "plans";
    const std::uint64_t seed = 20261220;
    const auto plans = buildPlans(seed);
    std::size_t generated = 0;
    for (const auto& p : plans) generated += p.generated ? 1 : 0;
    CHECK(plans.size() - generated == 240);
    CHECK(generated >= 1);

    g_case = "product";
    const Validator product = [](const Plan& p, const Composition& b) { return mgl::checkPlan(p.text, &b).ok(); };
    const Campaign c = runCampaign(plans, base, locks, product);
    std::printf("campaign product: %zu plans (%zu generated), %zu accepted, %zu findings, refused section/track/chord "
                "%zu/%zu/%zu, refused clean %zu\n",
                plans.size(), generated, c.accepted, c.findings.size(), c.refusedSection, c.refusedTrack, c.refusedChord,
                c.refusedClean.size());
    for (const auto& [kind, n] : c.perKind) std::printf("  kind %s: accepted %zu, refused %zu\n", kind.c_str(), n.first, n.second);
    for (const auto& f : c.findings) std::printf("  finding: %s\n", f.c_str());
    for (const auto& f : c.refusedClean) std::printf("  refused clean: %s\n", f.c_str());
    CHECK(c.findings.empty());
    CHECK(c.refusedSection > 0 && c.refusedTrack > 0 && c.refusedChord > 0);
    CHECK(c.accepted > 0);

    g_case = "planted";  // fail case: the validator skips the lock check for generated plans
    const Validator planted = [](const Plan& p, const Composition& b) {
        return mgl::checkPlan(p.text, p.generated ? nullptr : &b).ok();
    };
    const Campaign f = runCampaign(plans, base, locks, planted);
    std::printf("campaign planted: %zu plans, %zu findings (all generated: %s)\n", plans.size(), f.findings.size(),
                f.findingsAllGenerated ? "yes" : "no");
    CHECK(!f.findings.empty());
    CHECK(f.findingsAllGenerated);

    g_case = "deterministic";
    const auto again = buildPlans(seed);
    CHECK(again.size() == plans.size());
    for (std::size_t i = 0; i < plans.size(); ++i) CHECK(again[i].origin == plans[i].origin && again[i].text == plans[i].text);
    CHECK(runCampaign(again, base, locks, product).verdicts == c.verdicts);

    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("plan_lock_fuzz_check: OK (%.1f s)\n", secs);
    return 0;
}
