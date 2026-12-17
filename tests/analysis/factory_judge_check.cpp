// MG-3657: the song factory judge. For every guard and read-back metric one planted failing song and one passing song
// (synthetic, made up for this test), then fingerprints and likeness. Cases: guards, readback, likeness.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/factory_judge.h"

using namespace mg;
namespace fj = mg::analysis::factory;

#define FJ_CHECK(x) do { if (!(x)) { std::printf("factory_judge_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr long long kSix = 120, kBar = 1920;  // PPQ 480, 4/4, 120 bpm: one bar is 2 seconds

fj::SongView song(chart::Dialect d, int bars = 60) {
    fj::SongView s;
    for (const auto& l : chart::dialectInfo(d).lanes) {
        s.laneCodes.push_back(l.code);
        s.expectedNames.push_back(l.trackName);
    }
    s.trackNames = s.expectedNames;
    // A quiet marker note at the start of every bar keeps the song as long as asked.
    for (int b = 0; b < bars; ++b) s.lanes["FX"].push_back({b * kBar, kSix, 60 + b % 12, 60 + b % 40});
    return s;
}
void add(fj::SongView& s, const std::string& lane, long long start, long long dur, int pitch, int vel) {
    s.lanes[lane].push_back({start, dur, pitch, vel});
    std::sort(s.lanes[lane].begin(), s.lanes[lane].end(), [](const auto& a, const auto& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
}
std::string verdict(const fj::Judgement& j, const std::string& code) {
    for (const auto& g : j.guards)
        if (g.code == code) return g.verdict;
    for (const auto& r : j.readback)
        if (r.code == code) return r.verdict;
    return "absent";
}
std::string funk(const fj::SongView& s, const std::string& code) { return verdict(fj::judgeSong(s, fj::profileFor(chart::Dialect::Funk)), code); }
std::string ind(const fj::SongView& s, const std::string& code) { return verdict(fj::judgeSong(s, fj::profileFor(chart::Dialect::Industrial)), code); }

int guards() {
    using chart::Dialect;
    const fj::SongView base = [] {
        auto s = song(Dialect::Funk);
        for (int b = 0; b < 60; ++b) {
            add(s, "BASS", b * kBar, kSix * 2, 36 + b % 7, 90);
            add(s, "KICK", b * kBar + 8 * kSix, kSix, 36, 100);
        }
        return s;
    }();
    // no END OF SONG
    FJ_CHECK(funk(base, "factory.judge.no_end") == "pass");
    { auto s = base; s.finished = false; FJ_CHECK(funk(s, "factory.judge.no_end") == "hold"); }
    // track names and order
    FJ_CHECK(funk(base, "factory.judge.track_layout") == "pass");
    { auto s = base; std::swap(s.trackNames[0], s.trackNames[1]); FJ_CHECK(funk(s, "factory.judge.track_layout") == "hold"); }
    // lanes used (funk 3, industrial 18)
    FJ_CHECK(funk(base, "factory.judge.few_lanes") == "pass");
    { auto s = song(Dialect::Funk); add(s, "BASS", 0, kSix, 40, 90); FJ_CHECK(funk(s, "factory.judge.few_lanes") == "hold"); }
    FJ_CHECK(ind(song(Dialect::Industrial), "factory.judge.few_lanes") == "hold");
    // length 90-300 s (funk)
    FJ_CHECK(funk(base, "factory.judge.length") == "pass");
    FJ_CHECK(funk(song(Dialect::Funk, 20), "factory.judge.length") == "hold");
    FJ_CHECK(funk(song(Dialect::Funk, 160), "factory.judge.length") == "hold");
    // silence over 2 s: hold, a remark when the chart's plan names it and it is 4 s or less
    FJ_CHECK(funk(base, "factory.judge.silence") == "pass");
    {
        auto s = base;
        for (auto& [c, ns] : s.lanes) std::erase_if(ns, [](const auto& n) { return n.start >= 10 * kBar && n.start < 20 * kBar; });
        FJ_CHECK(funk(s, "factory.judge.silence") == "hold");
        auto t = base;
        for (auto& [c, ns] : t.lanes) std::erase_if(ns, [](const auto& n) { return n.start >= 10 * kBar && n.start < 11 * kBar + kBar / 2; });
        t.comments = {"# 11 the band stops for a breath"};
        FJ_CHECK(funk(t, "factory.judge.silence") == "remark");
        t.comments.clear();
        FJ_CHECK(funk(t, "factory.judge.silence") == "hold");
    }
    // copied bars: funk holds over 60%, industrial over 35%
    {
        auto s = song(Dialect::Funk, 0);
        for (int b = 0; b < 60; ++b) add(s, "BASS", b * kBar, kSix, 40, 90);
        FJ_CHECK(funk(s, "factory.judge.copied_bars") == "hold");
        FJ_CHECK(funk(base, "factory.judge.copied_bars") != "hold");
        auto d = song(Dialect::Funk, 0);  // every bar different: a new marker pitch each bar
        for (int b = 0; b < 60; ++b) add(d, "FX", b * kBar, kSix, 30 + b, 70);
        FJ_CHECK(funk(d, "factory.judge.copied_bars") == "pass");
    }
    // equal chorus bars: 20 chorus bars of the same bass/scratch/kick rhythm hold (funk over 16)
    {
        auto s = base;
        s.sections = {{"Verse", 0, 20 * kBar}, {"Chorus 1", 20 * kBar, 40 * kBar}, {"Outro", 40 * kBar, 60 * kBar}};
        for (int b = 20; b < 40; ++b) add(s, "GTL", b * kBar + 2 * kSix, kSix / 2, 64, 80);
        FJ_CHECK(funk(s, "factory.judge.equal_chorus") == "hold");
        auto t = s;
        for (int b = 20; b < 40; b += 2) add(t, "GTL", b * kBar + 6 * kSix, kSix / 2, 64, 80);
        FJ_CHECK(funk(t, "factory.judge.equal_chorus") == "pass");
        auto pre = s;  // a pre-chorus is no chorus
        pre.sections[1].name = "Pre-chorus";
        FJ_CHECK(funk(pre, "factory.judge.equal_chorus") == "pass");
    }
    // held half-step clashes: funk remark over 40, industrial hold over 40
    {
        auto s = base;
        for (int b = 0; b < 45; ++b) {
            add(s, "EP", b * kBar, kBar, 60, 70);
            add(s, "ORGAN", b * kBar, kBar, 61, 70);
        }
        FJ_CHECK(funk(s, "factory.judge.clashes") == "remark");
        FJ_CHECK(funk(base, "factory.judge.clashes") == "pass");
        auto i = song(Dialect::Industrial);
        for (int b = 0; b < 45; ++b) {
            add(i, "PAD", b * kBar, kBar, 60, 70);
            add(i, "CHOIR", b * kBar, kBar, 61, 70);
        }
        FJ_CHECK(ind(i, "factory.judge.clashes") == "hold");
    }
    // sequencer or arpeggio off the chord (industrial)
    {
        auto i = song(Dialect::Industrial);
        for (int b = 0; b < 60; ++b) {
            add(i, "PAD", b * kBar, kBar, 60, 70);
            add(i, "PAD", b * kBar, kBar, 64, 70);
            for (int q = 0; q < 8; ++q) add(i, "ARP", b * kBar + q * 2 * kSix, kSix, 61, 80);
        }
        FJ_CHECK(ind(i, "factory.judge.machine_off") == "hold");
        auto ok = song(Dialect::Industrial);
        for (int b = 0; b < 60; ++b) {
            add(ok, "PAD", b * kBar, kBar, 60, 70);
            add(ok, "PAD", b * kBar, kBar, 64, 70);
            for (int q = 0; q < 8; ++q) add(ok, "ARP", b * kBar + q * 2 * kSix, kSix, 67, 80);
        }
        FJ_CHECK(ind(ok, "factory.judge.machine_off") == "pass");
        FJ_CHECK(funk(base, "factory.judge.machine_off") == "not_applicable");
    }
    // own parts (industrial): 13 independent parts pass, 2 hold
    {
        auto few = song(Dialect::Industrial);
        add(few, "BASS", 0, kSix, 40, 90);
        FJ_CHECK(ind(few, "factory.judge.own_parts") == "hold");
        auto many = song(Dialect::Industrial);
        const std::vector<std::string> parts = {"BASS", "SUB", "SEQ", "GTL", "GTR", "GTW", "GTS", "CLEAN", "LEAD", "LEAD2", "ARP", "STAB", "PAD"};
        for (std::size_t k = 0; k < parts.size(); ++k)
            for (int b = 0; b < 20; ++b)
                add(many, parts[k], b * kBar + static_cast<long long>(k) * kSix, kSix, 40 + static_cast<int>(k) * 3 + (b * (static_cast<int>(k) + 1)) % 5, 90);
        FJ_CHECK(ind(many, "factory.judge.own_parts") == "pass");
    }
    // flat loudness (funk): a snare at one loudness holds, a kick only remarks
    {
        auto s = base;
        for (int k = 0; k < 20; ++k) add(s, "SNARE", k * kBar + 4 * kSix, kSix, 38, 100);
        FJ_CHECK(funk(s, "factory.judge.flat_loudness") == "hold");
        auto t = base;
        for (int k = 0; k < 20; ++k) add(t, "SNARE", k * kBar + 4 * kSix, kSix, 38, 60 + 3 * k);
        for (auto& n : t.lanes["BASS"]) n.vel = 70 + static_cast<int>(n.start / kBar) % 40;  // the base's bass is flat too (a hold lane)
        FJ_CHECK(funk(t, "factory.judge.flat_loudness") == "remark");  // the base's kick is flat: a remark only
        for (auto& n : t.lanes["KICK"]) n.vel = 70 + static_cast<int>(n.start / kBar) % 40;
        FJ_CHECK(funk(t, "factory.judge.flat_loudness") == "pass");
        FJ_CHECK(ind(base, "factory.judge.flat_loudness") == "not_applicable");
    }
    // playable ranges (funk): 20 bass notes over the range hold, 2 only remark
    {
        auto s = base;
        for (int k = 0; k < 20; ++k) add(s, "TPT", k * kBar, kSix, 90, 90);
        FJ_CHECK(funk(s, "factory.judge.range") == "hold");
        auto t = base;
        for (int k = 0; k < 20; ++k) add(t, "TPT", k * kBar, kSix, k < 2 ? 90 : 70, 90);
        FJ_CHECK(funk(t, "factory.judge.range") == "remark");
        FJ_CHECK(funk(base, "factory.judge.range") == "pass");
    }
    // a stuck note over 8 bars (non-pad, non-drum) holds; a long pad note does not
    {
        auto s = base;
        add(s, "GTL", 0, 129 * kSix, 64, 80);
        FJ_CHECK(funk(s, "factory.judge.stuck_note") == "hold");
        auto t = base;
        add(t, "SYNPAD", 0, 200 * kSix, 64, 80);
        FJ_CHECK(funk(t, "factory.judge.stuck_note") == "pass");
    }
    // three hands: a remark over 4 moments
    {
        auto s = base;
        for (int k = 0; k < 6; ++k) {
            add(s, "SNARE", k * kBar, kSix, 38, 90);
            add(s, "HATS", k * kBar, kSix, 42, 90);
            add(s, "CYM", k * kBar, kSix, 49, 90);
        }
        FJ_CHECK(funk(s, "factory.judge.three_hands") == "remark");
        FJ_CHECK(funk(base, "factory.judge.three_hands") == "pass");
    }
    // the judge's whole output names its rules and constants
    {
        const auto j = fj::judgeSong(base, fj::profileFor(Dialect::Funk));
        const Json out = fj::judgementJson(j);
        FJ_CHECK(out["rules"].asString() == fj::kJudgeRules && out["guards"].size() == j.guards.size());
        FJ_CHECK(fj::profileConstantsJson(fj::profileFor(Dialect::Funk)).dump() != fj::profileConstantsJson(fj::profileFor(Dialect::Industrial)).dump());
    }
    return 0;
}

int readback() {
    using chart::Dialect;
    auto s0 = song(Dialect::Funk);
    // nothing to measure: not_measured, never pass
    FJ_CHECK(funk(s0, "readback.ghost_gap") == "not_measured");
    FJ_CHECK(funk(s0, "readback.hat_spread") == "not_measured");
    FJ_CHECK(funk(s0, "readback.chop_lengths") == "not_measured");
    FJ_CHECK(funk(s0, "readback.horn_stabs") == "not_measured");
    FJ_CHECK(funk(s0, "readback.swing") == "not_measured");
    FJ_CHECK(funk(s0, "readback.kick_bass_lock") == "not_measured");
    // ghost gap
    {
        auto s = s0, t = s0;
        for (int b = 0; b < 10; ++b) {
            add(s, "SNARE", b * kBar + 4 * kSix, kSix, 38, 105);  // beat 2
            add(s, "SNARE", b * kBar + 6 * kSix, kSix, 38, 30);   // ghost
            add(t, "SNARE", b * kBar + 4 * kSix, kSix, 38, 82);
            add(t, "SNARE", b * kBar + 6 * kSix, kSix, 38, 55);
        }
        FJ_CHECK(funk(s, "readback.ghost_gap") == "pass");
        FJ_CHECK(funk(t, "readback.ghost_gap") == "inspect");
        const auto j = fj::judgeSong(t, fj::profileFor(Dialect::Funk));
        const auto held = j.holds();
        FJ_CHECK(std::none_of(held.begin(), held.end(), [](const auto* g) { return g->code.rfind("readback", 0) == 0; }));
    }
    // hat spread
    {
        auto s = s0, t = s0;
        for (int k = 0; k < 20; ++k) {
            add(s, "HATS", k * 2 * kSix, kSix, 42, 60 + 3 * k);
            add(t, "HATS", k * 2 * kSix, kSix, 42, 90);
        }
        FJ_CHECK(funk(s, "readback.hat_spread") == "pass");
        FJ_CHECK(funk(t, "readback.hat_spread") == "inspect");
    }
    // chop lengths
    {
        auto s = s0, t = s0;
        for (int k = 0; k < 20; ++k) {
            add(s, "GTL", k * 2 * kSix, kSix / 2, 64, 80);
            add(t, "GTL", k * 2 * kSix, kSix, 64, 80);
        }
        FJ_CHECK(funk(s, "readback.chop_lengths") == "pass");
        FJ_CHECK(funk(t, "readback.chop_lengths") == "inspect");
    }
    // horn stab lengths
    {
        auto s = s0, t = s0;
        for (int k = 0; k < 10; ++k) {
            add(s, "TPT", k * kBar, kSix, 70, 90);
            add(t, "TPT", k * kBar, kSix / 4, 70, 90);
        }
        FJ_CHECK(funk(s, "readback.horn_stabs") == "pass");
        FJ_CHECK(funk(t, "readback.horn_stabs") == "inspect");
    }
    // swing: straight offbeat sixteenths against header swing 50 (pass) and 62 (inspect)
    {
        auto s = s0;
        for (int k = 0; k < 16; ++k) add(s, "HATS", k * 2 * kSix + kSix, kSix / 2, 42, 80);
        FJ_CHECK(funk(s, "readback.swing") == "pass");
        s.swing = 62;
        FJ_CHECK(funk(s, "readback.swing") == "inspect");
    }
    // kick/bass lock
    {
        auto s = s0, t = s0;
        for (int b = 0; b < 10; ++b) {
            add(s, "KICK", b * kBar, kSix, 36, 100);
            add(s, "BASS", b * kBar, kSix, 40, 90);
            add(t, "KICK", b * kBar, kSix, 36, 100);
            add(t, "BASS", b * kBar + 25, kSix, 40, 90);  // 26 ms late
        }
        FJ_CHECK(funk(s, "readback.kick_bass_lock") == "pass");
        FJ_CHECK(funk(t, "readback.kick_bass_lock") == "inspect");
    }
    // stuck notes over 4 bars (read-back) and keyswitches
    {
        auto s = s0;
        FJ_CHECK(funk(s, "readback.stuck_notes") == "pass");
        add(s, "GTL", 0, 65 * kSix, 64, 80);
        FJ_CHECK(funk(s, "readback.stuck_notes") == "inspect");
        FJ_CHECK(verdict(fj::judgeSong(s, fj::profileFor(Dialect::Funk)), "factory.judge.stuck_note") == "pass");
        auto t = s0;
        FJ_CHECK(funk(t, "readback.keyswitches") == "pass");
        add(t, "BASS", 0, kSix, 5, 80);
        FJ_CHECK(funk(t, "readback.keyswitches") == "inspect");
        FJ_CHECK(ind(t, "readback.keyswitches") == "not_measured");
    }
    return 0;
}

int likeness() {
    using chart::Dialect;
    fj::Riff a;
    a.size = 16;
    a.points = {{0, 0}, {3, 12}, {6, 3}, {8, 7}, {11, 12}, {14, 10}, {18, 0}, {24, 5}};
    // the same riff started 4 steps later and moved up a fourth: the steps from the first note change consistently
    fj::Riff b;
    b.size = 16;
    for (const auto& [s, p] : a.points) b.points.emplace_back((s + 4) % 32, p);
    std::sort(b.points.begin(), b.points.end());
    const int first = b.points.front().second;
    for (auto& [s, p] : b.points) p -= first;
    FJ_CHECK(fj::riffLikeness(a, b) > 0.99);
    fj::Riff c;
    c.size = 16;
    c.points = {{1, 0}, {2, 5}, {5, 7}, {9, 2}, {13, 9}, {30, 1}};
    FJ_CHECK(fj::riffLikeness(a, c) < fj::kRiffHold);
    fj::Riff d = a;
    d.size = 12;
    FJ_CHECK(fj::riffLikeness(a, d) == 0);
    const std::vector<std::pair<int, int>> hook = {{2, 2}, {-2, 2}, {5, 4}, {-3, 2}, {1, 1}, {2, 3}, {-7, 4}, {4, 2}, {3, 2}, {-1, 6}};
    FJ_CHECK(fj::hookLikeness(hook, hook) == 10);
    std::vector<std::pair<int, int>> other = hook;
    other[4] = {9, 9};
    FJ_CHECK(fj::hookLikeness(hook, other) == 5);

    // fingerprint of a song with a repeated two-bar bass riff and a chorus hook
    auto s = song(Dialect::Funk);
    s.sections = {{"Verse", 0, 20 * kBar}, {"Chorus", 20 * kBar, 30 * kBar}};
    for (int bar = 0; bar < 40; ++bar)
        for (int k = 0; k < 4; ++k) add(s, "BASS", bar * kBar + k * 4 * kSix + (bar % 2) * kSix, kSix, 36 + k * 2 + (bar % 2), 90);
    for (int bar = 20; bar < 30; ++bar)
        for (int k = 0; k < 4; ++k) add(s, "TALK", bar * kBar + k * 4 * kSix, 2 * kSix, 60 + (k * 3 + bar) % 7, 90);
    const auto fp = fj::fingerprintOf(s, fj::profileFor(Dialect::Funk));
    FJ_CHECK(!fp.riffs.empty() && fp.riffs.front().size == 16 && fp.riffs.front().points.size() >= 6);
    FJ_CHECK(fp.hook.size() >= 8 && fp.hook.size() <= 40);
    auto back = fj::fingerprintFromJson(fj::fingerprintJson(fp));
    FJ_CHECK(back.ok() && fj::fingerprintJson(back.value()).dump() == fj::fingerprintJson(fp).dump());
    FJ_CHECK(!fj::fingerprintFromJson(Json::parse(R"({"riffs": 3})").value()).ok());

    // the catalogue: the same song under another number is held twice (riff and hook); its own number is skipped
    const auto matches = fj::compareCatalogue(fp, {{"017", fp}, {"002", fj::Fingerprint{}}, {"005", fp}}, "005");
    FJ_CHECK(matches.size() == 2 && matches[0].kind == "riff" && matches[0].number == "017" && matches[0].value == 1.0);
    FJ_CHECK(matches[1].kind == "hook" && matches[1].number == "017" && matches[1].value >= fj::kHookHold);
    FJ_CHECK(fj::compareCatalogue(fp, {{"002", fj::Fingerprint{}}}, "005").empty());
    return 0;
}


// MG-3670: the unreadable rule under both sets, the warnings remark, and the constants hash per set.
int rulesets() {
    using chart::Dialect;
    auto s = song(Dialect::Funk);
    for (int b = 0; b < 60; ++b) add(s, "BASS", b * kBar, kSix * 2, 36 + b % 7, 60 + b % 40);
    const auto& p = fj::profileFor(Dialect::Funk);
    auto judged = [&](fj::RuleSet r, int errors, int warnings) {
        fj::ChartFindings f;
        for (int i = 0; i < errors; ++i) f.errors.push_back("chart.read.bad: line " + std::to_string(i + 3));
        for (int i = 0; i < warnings; ++i) f.warnings.push_back("chart.drum.uneven: line " + std::to_string(i + 9));
        return fj::judgeSong(s, p, r, f);
    };
    using R = fj::RuleSet;
    FJ_CHECK(verdict(judged(R::Strict, 0, 0), "factory.judge.unreadable") == "pass");
    FJ_CHECK(verdict(judged(R::Judge400, 0, 0), "factory.judge.unreadable") == "pass");
    FJ_CHECK(verdict(judged(R::Strict, 2, 0), "factory.judge.unreadable") == "hold");
    FJ_CHECK(verdict(judged(R::Judge400, 2, 0), "factory.judge.unreadable") == "remark");
    FJ_CHECK(verdict(judged(R::Judge400, 4, 0), "factory.judge.unreadable") == "remark");
    FJ_CHECK(verdict(judged(R::Judge400, 5, 0), "factory.judge.unreadable") == "hold");
    for (R r : {R::Strict, R::Judge400}) {
        const auto j = judged(r, 0, 6);
        FJ_CHECK(verdict(j, "factory.judge.warnings") == "remark" && verdict(j, "factory.judge.unreadable") == "pass");
        for (const auto* g : j.holds()) FJ_CHECK(g->code != "factory.judge.warnings");
    }
    // The same song under the two sets differs only in the unreadable verdict, the set name and the constants hash.
    Json a = fj::judgementJson(judged(R::Strict, 2, 1)), b = fj::judgementJson(judged(R::Judge400, 2, 1));
    FJ_CHECK(a["rule_set"].asString() == "judge-strict" && b["rule_set"].asString() == "judge-400");
    FJ_CHECK(a["constants_sha256"].asString() != b["constants_sha256"].asString() && a["constants_sha256"].asString().size() == 64);
    FJ_CHECK(a["guards"].size() == b["guards"].size());
    for (std::size_t i = 0; i < a["guards"].size(); ++i) {
        const Json& x = a["guards"].asArray()[i];
        const Json& y = b["guards"].asArray()[i];
        FJ_CHECK(x["rule"].asString() == "judge-strict/" + x["code"].asString() && y["rule"].asString() == "judge-400/" + y["code"].asString());
        if (x["code"].asString() != "factory.judge.unreadable") FJ_CHECK(x["verdict"].dump() == y["verdict"].dump() && x["message"].dump() == y["message"].dump());
    }
    FJ_CHECK(fj::ruleSetFromName("judge-400") == R::Judge400 && fj::ruleSetFromName("judge-strict") == R::Strict && !fj::ruleSetFromName("strict"));
    return 0;
}

// MG-3670: facts (roles, own, doubles) and the industrial tuning.
int facts() {
    using chart::Dialect;
    const std::vector<std::pair<int, std::string>> table = {{40, "standard E"}, {39, "E flat"}, {38, "drop D"}, {37, "drop C sharp"},
                                                            {36, "drop C"}, {35, "drop B"}, {34, "drop B flat"}, {33, "drop A"}};
    for (const auto& [low, name] : table) {
        auto i = song(Dialect::Industrial);
        for (int b = 0; b < 20; ++b) add(i, "GTL", b * kBar, kSix, low + (b % 3) * 5, 90);
        FJ_CHECK(fj::judgeSong(i, fj::profileFor(Dialect::Industrial)).tuning == name);
    }
    FJ_CHECK(fj::tuningOf(41).empty() && fj::tuningOf(32).empty());
    auto none = song(Dialect::Industrial);
    FJ_CHECK(fj::judgeSong(none, fj::profileFor(Dialect::Industrial)).tuning.empty());
    auto f = song(Dialect::Funk);
    for (int b = 0; b < 20; ++b) {
        add(f, "GTL", b * kBar, kSix, 38, 90);
        add(f, "BASS", b * kBar + 3 * kSix, kSix, 40 + b % 5, 90);
    }
    const auto jf = fj::judgeSong(f, fj::profileFor(Dialect::Funk));
    FJ_CHECK(jf.tuning.empty());
    const Json out = fj::judgementJson(jf);
    FJ_CHECK(out["facts"]["roles"].isObject() && out["facts"]["bars"].asInt() == jf.bars && out["facts"]["lanes"].asInt() == jf.lanesUsed);
    FJ_CHECK(!out["facts"].contains("tuning"));
    // An industrial lane that plays exactly what another plays is a double; an unused lane is empty.
    auto d = song(Dialect::Industrial);
    for (int b = 0; b < 20; ++b) {
        add(d, "GTL", b * kBar, kSix, 40 + b % 4, 90);
        add(d, "GTR", b * kBar, kSix, 40 + b % 4, 90);
    }
    const auto jd = fj::judgeSong(d, fj::profileFor(Dialect::Industrial));
    FJ_CHECK(jd.roles.at("GTR").rfind("deliberate double of", 0) == 0 || jd.roles.at("GTL").rfind("deliberate double of", 0) == 0);
    FJ_CHECK(jd.roles.at("CHOIR") == "empty" && jd.doubles >= 1);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_judge_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "guards") failed = guards();
    if (wanted == "readback") failed = readback();
    if (wanted == "likeness") failed = likeness();
    if (wanted == "rulesets") failed = rulesets();
    if (wanted == "facts") failed = facts();
    if (failed == 0) std::printf("factory_judge_check %s: OK\n", wanted.c_str());
    return failed;
}
