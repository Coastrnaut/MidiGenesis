// MG-064 tempo fix (research RP-164 X8, 2026-12-03) Qt-free check: the prompt compiler reads a stated tempo in every
// documented phrasing ("120 bpm", "120BPM", "92 beats per minute", "tempo 140", "~100 bpm", ranges -> midpoint), refuses
// numbers that are not a tempo (years, "808", track numbers, a longer number ending in 3 digits), announces the default
// tempo when none is stated, and never changes a tempo the historical Round 1 grammar already read from a whole number.
// Written before the implementation (test-first).
//   prompt_tempo_check REPO   (REPO = source tree; reads docs/lab/engineering/protocol/prompts/tuning.json)
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/song.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

std::optional<double> tempoOf(const std::string& text, ai::PromptTempoGrammar g = ai::PromptTempoGrammar::Current) {
    return ai::compilePrompt(text, ai::PromptKeyGrammar::Current, g).tempo;
}
bool same(const std::optional<double>& a, double b) { return a && std::abs(*a - b) < 1e-9; }
std::string show(const std::optional<double>& t) { return t ? ai::formatBpm(*t) : std::string("none"); }

std::string readFile(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// Stated-tempo phrasings appended to the tuning prompts ({n} = the prompt's tempo hint, {lo}/{hi} = hint -+ 4).
const char* kTemplates[] = {
    "{t}, {n} bpm",
    "{t} at {n}BPM",
    "{t} at {n} beats per minute",
    "{t}, tempo {n}",
    "{t} at ~{n} bpm",
    "{t} ({lo}-{hi} bpm)",
    "{t}, tempo: {n}",
    "{t}, BPM: {n}",
    "{t} at {n}-bpm",
    "{t} at a tempo of {n}",
    "{t}, {lo} to {hi} BPM",
};
std::string fill(std::string tpl, const std::string& text, int n) {
    auto put = [&](const std::string& key, const std::string& v) {
        for (auto p = tpl.find(key); p != std::string::npos; p = tpl.find(key)) tpl.replace(p, key.size(), v);
    };
    put("{t}", text);
    put("{n}", std::to_string(n));
    put("{lo}", std::to_string(n - 4));
    put("{hi}", std::to_string(n + 4));
    return tpl;
}

struct Expect { const char* text; double bpm; const char* matched; bool range; };
const Expect kPhrasings[] = {
    {"house groove at 124 bpm", 124, "124 bpm", false},
    {"house groove at 124BPM", 124, "124BPM", false},
    {"lofi beat at 92 beats per minute", 92, "92 beats per minute", false},
    {"lofi beat at 92 beats a minute", 92, "92 beats a minute", false},
    {"cinematic chase, tempo 140", 140, "tempo 140", false},
    {"cinematic chase, Tempo: 140, in E minor", 140, "Tempo: 140", false},
    {"a march at a tempo of about 112", 112, "tempo of about 112", false},
    {"dub at ~100 bpm", 100, "100 bpm", false},
    {"funk around 104-bpm", 104, "104-bpm", false},
    {"BPM: 128 house groove", 128, "BPM: 128", false},
    {"bpm 92 lofi", 92, "bpm 92", false},
    {"ballad at 68.5 bpm", 68.5, "68.5 bpm", false},
    {"techno, 90-100 bpm", 95, "90-100 bpm", true},
    {"techno, 90 - 100 bpm", 95, "90 - 100 bpm", true},
    {"techno, 90\xE2\x80\x93" "100 bpm", 95, "90\xE2\x80\x93" "100 bpm", true},  // en dash
    {"techno, 90 to 100 BPM", 95, "90 to 100 BPM", true},
    {"downtempo, 90-95 bpm", 92.5, "90-95 bpm", true},
    {"swing at tempo 150-170", 160, "tempo 150-170", true},
    {"a 1990s pop song at 118 bpm", 118, "118 bpm", false},
    {"TR-808 kick pattern at 140 bpm", 140, "140 bpm", false},
    {"trap at 140 bpm, later 70 bpm", 140, "140 bpm", false},
    {"speed metal at 250 bpm", 250, "250 bpm", false},
};

// Controls: no tempo is stated, so none may be read (and the planner announces its default).
const char* kNoTempo[] = {
    "a 1990s pop song",
    "classic 808 bass and claps",
    "TR-808 groove for track 12 of the album",
    "a song for 2026",
    "a 1200 bpm blur",
    "progressive metal riff in 7/8",
    "tempo rubato piano piece",
    "a slow piano ballad",
    "upbeat chiptune with fast arpeggios",
    "downtempo chill for a rainy day",
    "3 bpm drone",
    "bpm unknown, just make it groove",
    "about 2 minutes long with 120 bars",
    "tempo 12/8 shuffle feel",
    "120 tracks of drums",
    "Opus 120 in D",
    "",
};
}  // namespace

MG_TEST_MAIN_ARGS(prompt_tempo_check, int argc, char** argv) {
    if (argc < 2) { std::printf("usage: prompt_tempo_check REPO\n"); return 2; }
    auto j = Json::parse(readFile(std::string(argv[1]) + "/docs/lab/engineering/protocol/prompts/tuning.json"));
    check(j.ok(), "tuning.json parses");
    if (!j.ok()) { std::printf("prompt_tempo_check: %d failures\n", failures); return 1; }
    const auto& ps = j.value()["prompts"].asArray();
    check(ps.size() == 30, "tuning set has 30 prompts");

    // 1. The 30 tuning texts state no tempo (their tempo is a separate hint): nothing is read, the default is announced.
    int textRound1 = 0, textCurrent = 0;
    for (const auto& p : ps) {
        const std::string id = p["id"].asString(), text = p["text"].asString();
        if (tempoOf(text, ai::PromptTempoGrammar::Round1)) ++textRound1;
        if (tempoOf(text)) ++textCurrent;
        ai::FallbackReport rep;
        auto plan = ai::planWithFallback(nullptr, text, 1, 1, &rep);
        check(plan.ok(), id + " plans");
        if (plan.ok()) {
            const auto preset = gen::findPreset(plan.value().genre);
            const std::string want = "notice: tempo not stated; using " + ai::formatBpm(preset.value().tempoDefault) + " BPM (default of preset " + plan.value().genre + ")";
            check(rep.tempoNote == want, id + " announced default: '" + rep.tempoNote + "' want '" + want + "'");
        }
    }
    std::printf("tuning texts with a tempo read: round1 %d/30, current %d/30 (the texts state none)\n", textRound1, textCurrent);
    check(textRound1 == 0 && textCurrent == 0, "no tempo read from the tuning texts");

    // 2. Each tuning prompt with its hint written in one of the documented phrasings.
    int statedRound1 = 0, statedCurrent = 0;
    for (std::size_t i = 0; i < ps.size(); ++i) {
        const int hint = static_cast<int>(ps[i]["hints"]["tempo"].asDouble());
        const std::string t = fill(kTemplates[i % std::size(kTemplates)], ps[i]["text"].asString(), hint);
        const auto r1 = tempoOf(t, ai::PromptTempoGrammar::Round1);
        const auto cur = tempoOf(t);
        if (same(r1, hint)) ++statedRound1;
        if (same(cur, hint)) ++statedCurrent;
        check(same(cur, hint), ps[i]["id"].asString() + " '" + t + "' -> " + std::to_string(hint) + " (got " + show(cur) + ")");
    }
    std::printf("tuning prompts with the hint written as a stated tempo, read correctly: round1 %d/30, current %d/30\n", statedRound1, statedCurrent);
    check(statedRound1 == 9, "the Round 1 grammar is unchanged (9 of 30 phrasings)");

    // 3. Further phrasings with the matched text and range flag.
    for (const auto& e : kPhrasings) {
        const auto c = ai::compilePrompt(e.text);
        check(same(c.tempo, e.bpm), std::string("'") + e.text + "' -> " + ai::formatBpm(e.bpm) + " (got " + show(c.tempo) + ")");
        check(c.tempoResolution.stated && c.tempoResolution.matched == e.matched && c.tempoResolution.range == e.range,
              std::string("'") + e.text + "' resolution matched '" + c.tempoResolution.matched + "' want '" + e.matched + "'");
    }
    // 4. Controls.
    for (const char* t : kNoTempo) {
        const auto c = ai::compilePrompt(t);
        check(!c.tempo && !c.tempoResolution.stated, std::string("no tempo in '") + t + "' (got " + show(c.tempo) + ")");
    }
    // 5. Golden stability: every tempo Round 1 reads from a number that starts a word is read identically.
    for (const char* t : {"calm ambient piece at 70 bpm in C major, 1 minute", "Create a dark progressive trance track at 132 BPM in D minor",
                          "lofi hip hop at 80 bpm", "jazz at 150 bpm in F major", "march in B flat major, 110 bpm", "pop song in Em at 120 bpm",
                          "calm ambient piece at 180 bpm, in C major and A minor", "dark progressive trance at 128 bpm", "lofi beat around 92bpm",
                          "Tempo 100.5 BPM, then faster", "speed metal at 250 bpm", "ambient at 70 bpm in C major, 1 minute", "dub at ~100 bpm"}) {
        const auto r1 = tempoOf(t, ai::PromptTempoGrammar::Round1);
        check(r1.has_value(), std::string("round1 reads a tempo in '") + t + "'");
        check(r1 && same(tempoOf(t), *r1), std::string("current keeps the round1 tempo of '") + t + "' (" + show(r1) + ", got " + show(tempoOf(t)) + ")");
    }
    // Round 1 behaviour stays pinned (benchmark grammar): the upper bound of a range and the tail of a longer number.
    check(same(tempoOf("techno, 90-100 bpm", ai::PromptTempoGrammar::Round1), 100), "round1 reads the range's upper bound");
    check(same(tempoOf("a 1200 bpm blur", ai::PromptTempoGrammar::Round1), 200), "round1 reads the tail of 1200");
    // 6. Announcements.
    {
        ai::FallbackReport rep;
        (void)ai::planWithFallback(nullptr, "house groove at 124 bpm", 1, 1, &rep);
        check(rep.tempoNote == "prompt tempo: 124 BPM (stated \"124 bpm\")", "stated note: '" + rep.tempoNote + "'");
        ai::FallbackReport r2;
        (void)ai::planWithFallback(nullptr, "techno, 90-100 bpm", 1, 1, &r2);
        check(r2.tempoNote == "prompt tempo: 95 BPM (stated \"90-100 bpm\", midpoint of the range)", "range note: '" + r2.tempoNote + "'");
        ai::FallbackReport r3;
        auto p3 = ai::planWithFallback(nullptr, "speed metal at 250 bpm", 1, 1, &r3);
        check(p3.ok() && p3.value().tempo == 200.0, "250 bpm clamped to 200");
        check(r3.tempoNote == "prompt tempo: 200 BPM (stated \"250 bpm\", clamped to 40-200 BPM)", "clamp note: '" + r3.tempoNote + "'");
        ai::FallbackReport r4;
        auto p4 = ai::planWithFallback(nullptr, "a song about the sea", 1, 1, &r4);
        check(p4.ok() && r4.tempoNote == "notice: tempo not stated; using " + ai::formatBpm(p4.value().tempo) + " BPM (default of preset progressive_trance)",
              "default note: '" + r4.tempoNote + "'");
    }
    // 7. Several different tempi: the first is used and the conflict is reported.
    {
        const auto c = ai::compilePrompt("trap at 140 bpm, later 70 bpm");
        bool flagged = false;
        for (const auto& f : c.conflicts) flagged = flagged || f.find("several tempi") != std::string::npos;
        check(flagged, "several tempi flagged");
    }
    check(ai::formatBpm(92) == "92" && ai::formatBpm(92.5) == "92.5" && ai::formatBpm(100.25) == "100.25", "formatBpm");

    if (failures) { std::printf("prompt_tempo_check: %d failures\n", failures); return 1; }
    std::printf("prompt_tempo_check: OK\n");
    return 0;
}
