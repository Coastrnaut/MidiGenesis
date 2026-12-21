// MG-2708: the preview of an offered fix. For every fixable code a seeded plan is previewed; the notes before come from the
// song, from the plan or are not available; a passage limits the notes; planted unsafe fixes (a changed metre, a changed
// locked phrase, a fix that does not help, a fix that breaks something else) are refused with their codes.
#include <algorithm>
#include <cstdio>
#include <set>
#include <string>

#include "../r6/mgl/fixits/fixit_seeds.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/orchestration/fix_preview.h"
#include "mg_test_main.h"

using namespace mg;

namespace {
int failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("  FAIL %s\n", what.c_str());
    ++failures;
}

// Eight bars in two sections. The bass plays the theme HOOK, which is written out, so its notes are known.
const std::string kPlan =
    "MGL 1\n"
    "TEMPO 120\n"
    "KEY C_MAJOR\n"
    "METER 4/4\n"
    "SECTION A 4 BARS\n"
    "SECTION B 4 BARS\n"
    "HARMONY main { C | F | G | C }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n";

std::string with(std::string text, const std::string& from, const std::string& to) {
    const auto at = text.find(from);
    expect(at != std::string::npos, "the test plan holds '" + from + "'");
    return at == std::string::npos ? text : text.replace(at, from.size(), to);
}

mgl::FixEdit edit(const std::string& text, const std::string& from, const std::string& to) {
    mgl::FixEdit e;
    e.start = text.find(from);
    e.end = e.start + from.size();
    e.replacement = to;
    return e;
}

bool refusedWith(const orch::FixPreview& p, const std::string& code) {
    return !p.safe() && std::any_of(p.reasons.begin(), p.reasons.end(), [&](const auto& r) { return r.code == code; }) &&
           orch::fixPreviewText(p).find("not safe:") != std::string::npos;
}

Composition songOf(const std::string& plan) {
    const auto loaded = mgl::loadPlanSource(plan);
    expect(loaded.document.has_value(), "the test plan loads");
    auto made = mgl::compile(*loaded.document, {});
    for (const auto& d : made.diagnostics)
        if (d.severity == mgl::Severity::Error) std::printf("  %s\n", mgl::formatDiagnostic(d).c_str());
    expect(made.ok(), "the test plan compiles");
    return made.composition.value_or(Composition{});
}

void everyFixableCode() {
    std::set<std::string> seen;
    for (const auto& seed : fixtest::seededPlans()) {
        if (seen.count(seed.code)) continue;
        const std::string plan = seed.text;
        auto problems = mgl::checkPlan(plan).diagnostics;
        mgl::attachFixes(problems, plan);
        std::size_t number = 0;
        for (std::size_t i = 0; i < problems.size() && number == 0; ++i)
            if (problems[i].code == seed.code && !problems[i].fixes.empty()) number = i + 1;
        if (number == 0) continue;
        const auto p = orch::previewFix(plan, number);
        expect(p.ok(), seed.code + ": previewed");
        if (!p.ok()) continue;
        seen.insert(seed.code);
        expect(p.value().problem.code == seed.code && p.value().number == number, seed.code + ": the asked problem");
        expect(!p.value().changes.empty() && p.value().changes[0].before != p.value().changes[0].after, seed.code + ": the change is shown");
        expect(p.value().safe(), seed.code + ": safe\n" + orch::fixPreviewText(p.value()));
        expect(plan == seed.text, seed.code + ": the plan keeps its bytes");
    }
    for (const auto& code : mgl::fixedCodes()) expect(seen.count(code) == 1, code + ": has a previewed plan");
    std::printf("  %zu fixable codes previewed\n", seen.size());
}

void notesBeforeAndAfter() {
    const std::string broken = with(kPlan, "bass_octave", "bass_octav");
    const Composition song = songOf(kPlan);
    const std::string stored = toJson(song).dump();

    const auto alone = orch::previewFix(broken, 0);
    expect(alone.ok() && alone.value().safe(), "a misspelled engine has a safe fix");
    if (!alone.ok()) return;
    const auto& a = alone.value();
    expect(a.changes.size() == 1 && a.changes[0].line == 8 && a.changes[0].before == std::vector<std::string>{"TRACK BASS { ENGINE bass_octav; ROLE BASS }"} &&
               a.changes[0].after == std::vector<std::string>{"TRACK BASS { ENGINE bass_octave; ROLE BASS }"},
           "the changed line, before and after");
    expect(!a.before.available && a.before.source.find("cannot be played") != std::string::npos, "nothing to compare with, and it says so");
    expect(a.after.available && a.after.total > 0 && !a.compared, "the notes after are listed");
    expect(a.metreState == "equal" && a.lockState == "none", "metre equal, nothing locked");

    orch::FixPreviewOptions over;
    over.base = &song;
    const auto same = orch::previewFix(broken, 0, over);
    expect(same.ok() && same.value().before.available && same.value().before.source == "song", "the song gives the notes before");
    expect(same.ok() && same.value().compared && same.value().added + same.value().removed == 0, "the corrected plan makes the song again");

    // The pad gets another engine too: all differences are the pad's, inside the passage or outside it.
    const std::string other = with(broken, "pad_voice_led", "comp_ostinato");
    const auto whole = orch::previewFix(other, 0, over);
    over.firstBar = 3;
    over.lastBar = 4;
    const auto part = orch::previewFix(other, 0, over);
    expect(whole.ok() && part.ok(), "a song and a passage");
    if (whole.ok() && part.ok()) {
        const auto& w = whole.value();
        const auto& s = part.value();
        expect(w.added + w.removed > 0 && w.addedOutside + w.removedOutside == 0, "the whole song has no outside");
        expect(s.added + s.addedOutside == w.added && s.removed + s.removedOutside == w.removed, "inside and outside add up");
        expect(s.addedOutside + s.removedOutside > 0, "changes outside the passage are counted");
        expect(!s.after.notes.empty() && std::all_of(s.after.notes.begin(), s.after.notes.end(), [](const auto& n) { return n.bar == 3 || n.bar == 4; }),
               "only notes of the passage are listed");
        expect(s.after.total < w.after.total, "the passage has fewer notes than the song");
    }
    expect(toJson(song).dump() == stored, "the song keeps its bytes");

    // A warning: the plan can be played before its fix, so the notes before come from the plan.
    mgl::Diagnostic advice;
    advice.severity = mgl::Severity::Warning;
    advice.code = "test.advice";
    mgl::Fix faster;
    faster.rationale = "planted";
    faster.edits = {edit(kPlan, "bass_octave", "bass_root_fifth")};
    const auto playable = orch::previewFixOf(kPlan, advice, faster);
    expect(playable.ok() && playable.value().before.available && playable.value().before.source == "plan", "the plan gives the notes before");
}

void unsafeFixes() {
    const std::string broken = with(kPlan, "bass_octave", "bass_octav");
    auto problems = mgl::checkPlan(broken).diagnostics;
    mgl::attachFixes(problems, broken);
    const auto bad = std::find_if(problems.begin(), problems.end(), [](const auto& d) { return !d.fixes.empty(); });
    if (bad == problems.end()) return expect(false, "the broken plan offers a fix");

    mgl::Fix metre = bad->fixes.front();
    metre.edits.push_back(edit(broken, "METER 4/4", "METER 3/4"));
    const auto m = orch::previewFixOf(broken, *bad, metre);
    expect(m.ok() && refusedWith(m.value(), "mgl.fix.metre_changed"), "a planted metre change is refused");
    expect(m.ok() && m.value().metreBefore == "bar 1: 4/4" && m.value().metreAfter == "bar 1: 3/4", "both metres are named");
    expect(m.ok() && m.value().changes.size() == 2, "two changes on two lines");

    // Section A of the song is locked. The offered fix keeps it; the planted one changes the tempo in its bars.
    Composition song = songOf(kPlan);
    expect(!song.sections.empty(), "the song has sections");
    if (!song.sections.empty()) song.sections[0].locked = true;
    orch::FixPreviewOptions over;
    over.base = &song;
    const auto kept = orch::previewFixOf(broken, *bad, bad->fixes.front(), over);
    expect(kept.ok() && kept.value().safe() && kept.value().lockState == "kept", "the offered fix keeps the locked phrase");
    mgl::Fix tempo = bad->fixes.front();
    tempo.edits.push_back(edit(broken, "TEMPO 120", "TEMPO 90"));
    const auto lost = orch::previewFixOf(broken, *bad, tempo, over);
    expect(lost.ok() && refusedWith(lost.value(), "mgl.fix.locked_changed") && lost.value().lockState == "changed", "a planted change of the locked phrase is refused");
    if (lost.ok() && !refusedWith(lost.value(), "mgl.fix.locked_changed")) std::printf("%s", orch::fixPreviewText(lost.value()).c_str());

    mgl::Fix useless;
    useless.rationale = "planted";
    useless.edits = {edit(broken, "bass_octav;", "bass_octvv;")};
    const auto u = orch::previewFixOf(broken, *bad, useless);
    expect(u.ok() && refusedWith(u.value(), "mgl.fix.problem_remains"), "a fix that does not help is refused");
    mgl::Fix harmful = bad->fixes.front();
    harmful.edits.push_back(edit(broken, "TEMPO 120", "TEMPO 9000"));
    const auto h = orch::previewFixOf(broken, *bad, harmful);
    expect(h.ok() && refusedWith(h.value(), "mgl.fix.new_error"), "a fix that breaks something else is refused");
    expect(h.ok() && !h.value().after.available && !h.value().left.empty(), "no notes after, and the problems left are listed");
}

void failureStates() {
    const auto none = orch::previewFix(kPlan, 0);
    expect(!none.ok() && none.error().code == "mgl.fix.none", "a plan without a problem");
    const std::string broken = with(kPlan, "bass_octave", "bass_octav");
    const auto number = orch::previewFix(broken, 99);
    expect(!number.ok() && number.error().code == "mgl.fix.no_such_problem" && number.error().message.find("1 to") != std::string::npos,
           "a wrong number, with the numbers that exist");
    for (const auto& [first, last] : {std::pair<int, int>{4, 2}, std::pair<int, int>{0, 2}, std::pair<int, int>{7, 9}}) {
        orch::FixPreviewOptions o;
        o.firstBar = first;
        o.lastBar = last;
        const auto p = orch::previewFix(broken, 0, o);
        expect(!p.ok() && p.error().code == "mgl.fix.bad_passage", "bars " + std::to_string(first) + ".." + std::to_string(last) + " are refused");
    }
    // A second error of another kind stays and is no reason against the fix.
    const std::string two = with(broken, "ROLE PAD", "ROLE PADD");
    const auto p = orch::previewFix(two, 0);
    expect(p.ok() && !p.value().left.empty() && !p.value().after.available, "the other problem is left");
    expect(p.ok() && p.value().safe(), "a problem that was there before is no reason against the fix");
}

void jsonPlanAndLimit() {
    const auto loaded = mgl::loadPlanSource(kPlan);
    if (!loaded.document) return expect(false, "the test plan loads");
    std::string json = with(mgl::toJson(*loaded.document).dump(2), "\"bass_octave\"", "\"bass_octav\"");
    const auto p = orch::previewFix(json, 0);
    expect(p.ok() && p.value().safe(), "a fix of a plan in JSON form");
    if (p.ok()) {
        const auto& c = p.value().changes.at(0);
        expect(!c.pointer.empty() && c.before == std::vector<std::string>{"bass_octav"} && c.after == std::vector<std::string>{"bass_octave"},
               "the pointer with the old and the new value");
        const Json j = orch::fixPreviewJson(p.value());
        expect(j["schema"].asString() == "mg.mgl.fix_preview/1" && j["changes"].asArray().at(0).contains("pointer"), "the record names its schema");
    }
    const std::string longer = with(with(with(kPlan, "bass_octave", "bass_octav"), "A 4 BARS", "A 60 BARS"), "B 4 BARS", "B 60 BARS");
    const auto many = orch::previewFix(longer, 0);
    expect(many.ok() && many.value().after.total > orch::kMaxPreviewNotes && many.value().after.notes.size() == orch::kMaxPreviewNotes &&
               orch::fixPreviewText(many.value()).find(" more\n") != std::string::npos,
           "at most 200 notes are listed, and the rest is counted");
}
}  // namespace

MG_TEST_MAIN(fix_preview_check) {
    everyFixableCode();
    notesBeforeAndAfter();
    unsafeFixes();
    failureStates();
    jsonPlanAndLimit();
    std::printf("fix_preview_check: %s (%d failure(s))\n", failures ? "FAILED" : "OK", failures);
    return failures ? 1 : 0;
}
