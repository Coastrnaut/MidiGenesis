// MG-1966: mgl.silent_span, mgl.precondition_parity, ai.plan_brief_precheck and mgl.phrase_end_report
// (specs/1966-mg-1966-mgl-plan-and-diagnostics-system-guard-part-1-of-2). One program, one case per test:
//   guard_part1_check <case> <fixtures dir tests/fixtures/mgl>
// Planned plans and scripted planner replies only; no provider is contacted. Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/phrase_ends.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/song_flags.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

std::string fx;  // tests/fixtures/mgl

std::string readText(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

std::optional<mgl::Document> parseFile(const std::string& rel) {
    auto p = mgl::parseAny(readText(fx + "/" + rel));
    check(p.ok() && p.document.has_value(), "parses: " + rel);
    if (!p.ok() || !p.document) return std::nullopt;
    return *p.document;
}

std::optional<Composition> compileFile(const std::string& rel) {
    auto doc = parseFile(rel);
    if (!doc) return std::nullopt;
    auto r = mgl::compile(*doc);
    check(r.ok(), "compiles: " + rel);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::printf("  %s %s\n", d.code.c_str(), d.message.c_str());
        return std::nullopt;
    }
    return *r.composition;
}

std::vector<mgl::SongFlag> spans(const Composition& c) {
    std::vector<mgl::SongFlag> out;
    for (const auto& f : mgl::songFlags(c))
        if (f.code == mgl::kFlagSilentSpan) out.push_back(f);
    return out;
}

// ---------------- US1 ----------------
Composition silentSong(int bars, std::vector<int> soundingBars) {
    Composition c;
    c.sections.push_back(Section{"A", "verse", 0, bars});
    Track t;
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    for (int b : soundingBars) t.notes.push_back(Note{0, c.timeMap.barToTick(b), 480, 60, 90});
    c.tracks.push_back(t);
    return c;
}

void caseSilentSpan() {
    if (auto c = compileFile("mg1966/silent_9_16.mgl")) {
        const auto s = spans(*c);
        check(s.size() == 1 && s[0].bar == 9 && !s[0].countsApart, "silent_9_16: one span at bar 9, a hint");
        check(!s.empty() && s[0].message == "bars 9-16: no note starts on any track", "silent_9_16 message: " + (s.empty() ? "" : s[0].message));
        check(!mgl::countsApart(spans(*c)), "a silent span counts nothing apart");
    }
    if (auto c = compileFile("mg1966/one_onset_12.mgl")) check(spans(*c).empty(), "one_onset_12: a note starts in bar 12, no span");
    if (auto c = compileFile("mg1966/short_12.mgl")) check(spans(*c).empty(), "short_12: bars 9-12 are not a full span");
    if (auto c = compileFile("mg1966/pickup_silent.mgl")) {
        const auto s = spans(*c);
        check(s.size() == 1 && s[0].bar == 9, "pickup_silent: bars 9-16 of the bar map (pickup excluded)");
    }
    if (auto c = compileFile("mg1966/held_9_16.mgl")) {
        // The held note starts in bar 1 and sounds through bar 9 and later: only note starts count.
        check(spans(*c).size() == 1, "held_9_16: a held note is no note start");
    }
    {  // A held note built by hand: it starts in bar 8 (index 7) and lasts to bar 16.
        Composition c = silentSong(24, {0, 1, 2, 3, 4, 5, 6, 16, 17, 18, 19, 20, 21, 22, 23});
        c.tracks[0].notes.push_back(Note{0, c.timeMap.barToTick(7), c.timeMap.barToTick(16) - c.timeMap.barToTick(7), 48, 90});
        const auto s = spans(c);
        check(s.size() == 1 && s[0].bar == 9, "hand-made held note: bars 9-16 flagged");
    }
    {
        Composition c = silentSong(8, {});
        const auto all = mgl::songFlags(c);
        check(all.size() == 1 && all[0].code == mgl::kFlagNoNotes, "a song without notes gives only song.no_notes");
    }
    {  // 41 spans of 8 bars, only the first sounds: 40 silent spans, 32 flags, the last says how many in all.
        Composition c = silentSong(41 * 8, {0});
        const auto s = spans(c);
        check(s.size() == static_cast<std::size_t>(mgl::kMaxFlagsPerCode), "40 silent spans give 32 flags, got " + std::to_string(s.size()));
        check(!s.empty() && s.back().message.find("; 40 such places in all") != std::string::npos, "summary text: " + (s.empty() ? "" : s.back().message));
    }
}

// ---------------- US2 ----------------
bool lintHasError(const mgl::LintReport& r, const std::string& rule) {
    for (const auto& f : r.findings)
        if (f.severity == mgl::Severity::Error && f.rule == rule) return true;
    return false;
}

void parityOne(const std::string& name, const std::string& text, bool limit) {
    const auto check1 = mgl::checkPlan(text);
    if (!check1.document) {
        check(!limit, "limit plan loads: " + name);
        return;
    }
    mgl::LintOptions lo;
    lo.engineCells = true;
    const auto lint = mgl::lintPlan(*check1.document, lo);
    if (limit) {
        const bool refused = !check1.ok() || lintHasError(lint, "lint.engine.precondition") || lintHasError(lint, "lint.register.engine_minimum");
        check(refused && (lintHasError(lint, "lint.engine.precondition") || lintHasError(lint, "lint.register.engine_minimum")),
              "limit plan refused before compile: " + name);
        return;
    }
    if (!check1.ok() || !lint.ok()) return;  // refused before compile: nothing to compare
    for (std::uint64_t seed = 1; seed <= 4; ++seed) {
        mgl::CompileOptions o;
        o.seed = seed;
        o.engineFallback = false;
        const auto r = mgl::compile(*check1.document, o);
        for (const auto& d : r.diagnostics)
            if (d.code == "mgl.compile.engine_failed")
                check(false, "parity gap: " + name + " seed " + std::to_string(seed) + ": " + d.message);
    }
}

void casePreconditionParity() {
    const std::string manifest = readText(fx + "/mg1966/parity-manifest.txt");
    std::istringstream in(manifest);
    std::string line;
    std::size_t plans = 0, limits = 0;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const bool limit = line.rfind("mg1966/limit_", 0) == 0;
        parityOne(line, readText(fx + "/" + line), limit);
        ++plans;
        limits += limit ? 1 : 0;
    }
    for (const auto& e : mgl::modelExamplesLintClean()) parityOne("guide example " + e.id, e.text, false);
    check(plans > 100 && limits >= 4, "manifest lists the fixtures and the limit plans: " + std::to_string(plans) + ", " + std::to_string(limits));
}

// ---------------- US3 ----------------
orch::PlanDraft briefDraft(const std::string& key) {
    orch::PlanDraft d = orch::defaultPlanDraft();
    d.name = "Brief";
    d.brief.prompt = "a song";
    d.brief.key = key;
    d.brief.tempoBpm = 90;
    d.brief.meterNumerator = 4;
    d.brief.meterDenominator = 4;
    return d;
}

std::string planText(const std::string& key) {
    return "```mgl\nMGL 1\nKEY " + key + "\nTEMPO 90\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n"
           "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4 }\n```";
}

bool hasCode(const std::vector<mgl::Diagnostic>& ds, const std::string& code, mgl::Severity sv) {
    for (const auto& d : ds)
        if (d.code == code && d.severity == sv) return true;
    return false;
}

void casePlanBriefPrecheck() {
    {  // brief D minor, plan C major: a key divergence; the draft keeps D minor unless the person accepts key.
        const auto r = orch::checkLlmPlanReply(planText("C_MAJOR"), briefDraft("D minor"));
        check(r.ok, "the plan validates");
        bool key = false;
        for (const auto& d : r.divergences) key = key || (d.field == orch::kDivergenceKey && d.brief == "D minor" && d.plan == "C major");
        check(key, "a key divergence D minor / C major");
        check(r.draft.brief.key == "D minor", "the draft keeps the brief's key: " + r.draft.brief.key);
        auto kept = orch::planValueDecisions(r.divergences, {});
        check(kept.ok(), "default decisions");
        if (kept.ok()) {
            auto decisions = kept.value();
            check(orch::applyPlanValueDecisions(r.draft, r.divergences, decisions).brief.key == "D minor", "default decisions keep D minor");
        }
        auto taken = orch::planValueDecisions(r.divergences, {"key"});
        check(taken.ok(), "accept key is a known field");
        if (taken.ok()) {
            auto decisions = taken.value();
            check(orch::applyPlanValueDecisions(r.draft, r.divergences, decisions).brief.key == "C major", "accept key gives C major");
        }
        check(orch::divergenceText(r.divergences.empty() ? orch::PlanDivergence{} : r.divergences.back()).find("key C major") != std::string::npos,
              "the note names the plan's key");
    }
    {  // A aeolian is A minor: no divergence.
        const auto r = orch::checkLlmPlanReply(planText("A_AEOLIAN"), briefDraft("A minor"));
        bool key = false;
        for (const auto& d : r.divergences) key = key || d.field == orch::kDivergenceKey;
        check(r.ok && !key, "A aeolian against A minor: no key divergence");
    }
    {  // No key in the brief: the plan's key is used (nobody chose, MG-1280), no divergence.
        const auto r = orch::checkLlmPlanReply(planText("E_MINOR"), briefDraft(""));
        bool key = false;
        for (const auto& d : r.divergences) key = key || d.field == orch::kDivergenceKey;
        check(r.ok && !key && r.draft.brief.key == "E minor", "no brief key: the plan's key, no divergence: " + r.draft.brief.key);
    }
    // The CLI comparison: each of the six codes on its planted input.
    auto c = parseFile("mg1966/c_major.mgl");
    auto a = parseFile("mg1966/a_aeolian.mgl");
    if (c && a) {
        mgl::BriefValues d;
        d.key = mgl::keySpecFromText("D minor");
        d.tempo = 120;
        d.metre = std::pair<int, int>{4, 4};
        const auto ds = mgl::checkPlanAgainstBrief(*c, d);
        check(hasCode(ds, "mgl.sem.brief_key_mismatch", mgl::Severity::Error), "brief_key_mismatch");
        check(hasCode(ds, "mgl.sem.brief_tempo_mismatch", mgl::Severity::Error), "brief_tempo_mismatch");
        check(hasCode(ds, "mgl.sem.brief_metre_mismatch", mgl::Severity::Error), "brief_metre_mismatch");
        const auto none = mgl::checkPlanAgainstBrief(*c, mgl::BriefValues{});
        check(hasCode(none, "mgl.sem.brief_no_key", mgl::Severity::Note), "brief_no_key");
        check(hasCode(none, "mgl.sem.brief_no_tempo", mgl::Severity::Note), "brief_no_tempo");
        check(hasCode(none, "mgl.sem.brief_no_metre", mgl::Severity::Note), "brief_no_metre");
        check(hasCode(none, "mgl.sem.brief_no_genre", mgl::Severity::Note), "the genre comparison is unchanged");
        mgl::BriefValues same;
        same.key = mgl::keySpecFromText("C major");
        same.tempo = 90.4;
        same.metre = std::pair<int, int>{3, 4};
        for (const auto& x : mgl::checkPlanAgainstBrief(*c, same))
            check(x.severity != mgl::Severity::Error, "agreeing values give no error: " + x.code);
        mgl::BriefValues aMinor;
        aMinor.key = mgl::keySpecFromText("A minor");
        check(!hasCode(mgl::checkPlanAgainstBrief(*a, aMinor), "mgl.sem.brief_key_mismatch", mgl::Severity::Error), "A aeolian = A minor");
        mgl::BriefValues off;
        off.tempo = 90.6;
        check(hasCode(mgl::checkPlanAgainstBrief(*c, off), "mgl.sem.brief_tempo_mismatch", mgl::Severity::Error), "0.6 BPM is a mismatch");
    }
    check(mgl::sameKey(*mgl::keySpecFromText("Bb major"), *mgl::keySpecFromText("A# ionian")), "Bb major = A# ionian");
    check(!mgl::sameKey(*mgl::keySpecFromText("A minor"), *mgl::keySpecFromText("A dorian")), "A minor != A dorian");
}

// ---------------- US4 ----------------
void casePhraseEndReport() {
    auto doc = parseFile("mg1966/two_phrases.mgl");
    auto song = compileFile("mg1966/two_phrases.mgl");
    if (doc && song) {
        const auto ends = mgl::phraseEnds(*doc, *song);
        check(ends.size() == 2, "two_phrases: two phrase ends, got " + std::to_string(ends.size()));
        if (ends.size() == 2) {
            check(ends[0].phrase == "P1" && ends[1].phrase == "P2" && ends[0].track == "LEAD", "the ends of P1 and P2 on LEAD");
            check(ends[0].bar == 3 && ends[0].beat == "1" && ends[1].bar == 5, "boundaries at bar 3 and at the song end");
            check(ends[0].longNote.value && ends[0].arrival.value, "first end: long note and arrival: " + ends[0].longNote.reason + " / " + ends[0].arrival.reason);
            check(!ends[1].longNote.value && !ends[1].arrival.value, "second end: neither: " + ends[1].longNote.reason + " / " + ends[1].arrival.reason);
        }
        const Json j = mgl::phraseEndsJson(ends);
        check(j["schema"].asString() == mgl::kPhraseEndsSchema && j["sources"].isArray() && j["sources"].asArray().size() >= 2, "json schema and sources");
        check(mgl::phraseEndsText(ends).find("A bar ") == 0, "text lines start with the section");
    }
    auto hdoc = parseFile("mg1966/half_notes.mgl");
    auto hsong = compileFile("mg1966/half_notes.mgl");
    if (hdoc && hsong) {
        const auto ends = mgl::phraseEnds(*hdoc, *hsong);
        check(ends.size() == 2, "half_notes: two ends, got " + std::to_string(ends.size()));
        if (ends.size() == 2) {
            check(!ends[0].longNote.value && ends[0].longNote.reason.find("not shorter") != std::string::npos, "an equal next note is no long note: " + ends[0].longNote.reason);
            check(ends[1].longNote.value && ends[1].longNote.reason.find("no next note") != std::string::npos, "the song end has no next note: " + ends[1].longNote.reason);
        }
    }
    {  // A section end on a track silent at the boundary: "no note".
        Composition c;
        c.sections.push_back(Section{"A", "verse", 0, 2});
        Track t;
        t.name = "LEAD";
        c.tracks.push_back(t);
        mgl::Document d;
        mgl::SectionStmt s;
        s.name = "A";
        s.bars = 2;
        d.sections.push_back(s);
        mgl::TrackStmt ts;
        ts.name = "LEAD";
        d.tracks.push_back(ts);
        const auto ends = mgl::phraseEnds(d, c);
        check(ends.size() == 1 && !ends[0].longNote.value && ends[0].longNote.reason == "no note" && ends[0].phrase.empty(),
              "a silent track at a section end: no note");
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(guard_part1_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: guard_part1_check <case> <tests/fixtures/mgl>\n");
        return 2;
    }
    const std::string which = argv[1];
    fx = argv[2];
    if (which == "silent_span") caseSilentSpan();
    else if (which == "precondition_parity") casePreconditionParity();
    else if (which == "plan_brief_precheck") casePlanBriefPrecheck();
    else if (which == "phrase_end_report") casePhraseEndReport();
    else {
        std::printf("unknown case %s\n", which.c_str());
        return 2;
    }
    if (failures) return 1;
    std::printf("guard_part1_check %s: OK\n", which.c_str());
    return 0;
}
