// MG-3589: the studio AI verbs' Qt-free layer (core.ai_verbs). Request bytes (deterministic, equal to the stored expected
// texts), context overflow, no chart source, chart_stale after a manual note edit (edit verbs refused, Ask sends the
// current notes as MGL text), one question at a time, and one case per contract row of contracts/verbs.md on stored
// replies (tests/fixtures/ai_verbs/replies; {{CONTEXT}}, {{PLACEMENT}} and {{REMOVED}} are what the AI echoes from the
// request). Section edits: siblings byte-identical in chart text and score, 0 events changed outside the scope (whole-score
// event diff), the crossing note kept, Undo through the MG-3590 flow restores the base hash. Synthetic fixtures only; no
// provider, no network. Arguments: the fixture folder (tests/fixtures/ai_verbs) [--write-expected].
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::printf("ai_verbs_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::printf("unexpected success\n"); else if (res_.error().code != (c)) std::printf("code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
namespace v = mg::ai::verbs;
namespace cp = mg::ws::chartproj;

std::string dir;
bool writeExpected = false;

std::string slurp(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t i = 0; (i = s.find(from, i)) != std::string::npos; i += to.size()) s.replace(i, from.size(), to);
    return s;
}

std::string contextBlock(const v::VerbRequest& r) {
    std::string t = "BEGIN CONTEXT BEFORE\n";
    for (const auto& l : r.contextBefore) t += l + "\n";
    t += "END CONTEXT\nBEGIN CONTEXT AFTER\n";
    for (const auto& l : r.contextAfter) t += l + "\n";
    return t + "END CONTEXT";
}

std::string reply(const std::string& name, const v::VerbRequest& r, const std::string& removed = "none") {
    std::string t = slurp(dir + "/replies/" + name);
    t = replaceAll(t, "{{CONTEXT}}", contextBlock(r));
    t = replaceAll(t, "{{PLACEMENT}}", r.placements.empty() ? std::string("none") : r.placements.front().substr(0, r.placements.front().find(' ')));
    return replaceAll(t, "{{REMOVED}}", removed);
}

std::string join(const std::vector<std::string>& xs) {
    std::string s;
    for (std::size_t i = 0; i < xs.size(); ++i) s += (i ? " " : "") + xs[i];
    return s.empty() ? "none" : s;
}

bool expectedText(const std::string& name, const std::string& text) {
    const std::string path = dir + "/expected/" + name;
    if (writeExpected) {
        std::ofstream(path, std::ios::binary) << text;
        return true;
    }
    const std::string want = slurp(path);
    if (want != text) std::printf("request %s differs from %s (%zu vs %zu bytes)\n", name.c_str(), path.c_str(), text.size(), want.size());
    return want == text;
}

// MG-4260: the song's notes as start, pitch, velocity and length, in one order for every track layout.
std::vector<std::tuple<Tick, int, int, Tick>> soundingNotes(const Composition& c) {
    std::vector<std::tuple<Tick, int, int, Tick>> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out.emplace_back(n.start, n.pitch, n.velocity, n.duration);
    std::sort(out.begin(), out.end());
    return out;
}

bool holds(const std::vector<std::string>& lines, const std::string& part) {
    return std::any_of(lines.begin(), lines.end(), [&](const std::string& l) { return l.find(part) != std::string::npos; });
}

Tick barTick(const Composition& c, int bar1) { return c.timeMap.barToTick(bar1 - 1); }

v::VerbInput editInput(const Composition& song, const std::string& token) {
    v::VerbInput in;
    in.privateMarks = [] { return mg::PrivateMarks{}; };
    in.verb = v::Verb::SectionEdit;
    in.sentence = "make the drums half-time here";
    in.baseRevision = "rev_test";
    in.baseToken = token;
    in.song = &song;
    in.scope.occurrenceId = "s2";
    in.scope.lanes = {"KICK", "SNARE", "HATS"};
    in.scope.begin = barTick(song, 5);
    in.scope.end = barTick(song, 9);
    return in;
}

v::VerbRequest requestOf(const v::VerbInput& in) {
    auto p = v::buildVerbRequest(in);
    if (!p.ok()) std::printf("request refused: %s %s\n", p.error().code.c_str(), p.error().message.c_str());
    return *p.value().request;
}

// MG-4260 AC-1: a new song with a drum row that stops inside a bar and no error can be applied, with the row and the added
// rests named, and has the notes that midi-export writes. An error or a missing end line still refuses.
// Planted fault: every finding goes into `diagnostics`.
int newSongWithRemarks() {
    v::VerbInput c;
    c.verb = v::Verb::Create;
    c.sentence = "an industrial metal song at 140 BPM with a half-time bridge";
    const auto req = requestOf(c);
    const std::string row = "snare .... X... .... X...\n";
    std::string whole = slurp(dir + "/replies/create_valid.txt");
    whole = replaceAll(replaceAll(whole, "bars=2", "bars=3"), "1-2 ", "1-3 ");
    CHECK(whole.find(row) != std::string::npos);
    const auto plain = v::checkVerbReply(req, nullptr, whole);
    CHECK(plain.ok() && plain.value().canApply() && !holds(plain.value().warnings, "stops inside a bar"));
    struct Case { std::string row, says; };
    for (const Case& k : {Case{"snare .... X... .... X... ....\n", "line 9: the drum row stops inside a bar: 20 steps, bars here have 16; filled with 12 rests to 2 bars"},
                          Case{"snare .... X... .... X... .... X... .... X... ....\n",
                               "line 9: the drum row stops inside a bar: 36 steps, bars here have 16; filled with 12 rests to 3 bars"}}) {
        const std::string text = replaceAll(whole, row, k.row);
        const auto got = v::checkVerbReply(req, nullptr, text);
        CHECK(got.ok() && got.value().kind == v::ReplyKind::ChartSong);
        for (const auto& d : got.value().diagnostics) std::printf("refused: %s\n", d.c_str());
        CHECK(got.value().canApply() && got.value().diagnostics.empty());
        CHECK(holds(got.value().warnings, k.says));
        const auto compiled = chart::compileChart(got.value().resultChart, chart::Dialect::Industrial);
        CHECK(compiled.ok());
        const auto file = midi::readSmf(compiled.value().smf);
        CHECK(file.ok());
        midi::ImportReport report;
        const auto exported = midi::smfToComposition(file.value(), report);
        CHECK(exported.ok() && !soundingNotes(exported.value()).empty());
        CHECK(soundingNotes(exported.value()) == soundingNotes(*got.value().result));
    }
    const std::string shortRow = replaceAll(whole, row, "snare .... X... .... X... ....\n");
    {  // an error refuses; the short row is still named
        const auto bad = v::checkVerbReply(req, nullptr, replaceAll(shortRow, "SECTION \"Bridge\"", "WOBBLE\nSECTION \"Bridge\""));
        CHECK(bad.ok() && !bad.value().canApply() && !bad.value().result);
        CHECK(holds(bad.value().diagnostics, "WOBBLE") && !holds(bad.value().diagnostics, "stops inside a bar"));
        CHECK(holds(bad.value().warnings, "stops inside a bar"));
    }
    {  // cut off at the end: with the markers, and without them (before: reported as a decline)
        const std::string marked = whole.substr(0, whole.find("SECTION \"Bridge\""));
        const std::string bare = marked.substr(marked.find("SONG "));
        for (const auto& text : {marked, bare}) {
            const auto cut = v::checkVerbReply(req, nullptr, text);
            CHECK(cut.ok() && cut.value().kind == v::ReplyKind::ChartSong && !cut.value().canApply() && !cut.value().result);
            CHECK(cut.value().diagnostics.size() == 1 && holds(cut.value().diagnostics, "cut off"));
        }
        CHECK(v::holdsChartText(bare) && !v::holdsChartText("I can't write this SONG today.\nPlease ask for a PATtern."));
        const auto pattern = v::checkVerbReply(req, nullptr, "PAT hook LEAD\nM A4 4 r 12\n");  // no first line of a song: as before, a decline
        CHECK(pattern.ok() && pattern.value().kind == v::ReplyKind::Decline);
    }
    return 0;
}

// MG-4260 AC-4: an edit whose only new findings are remarks can be applied, with the new remarks named; errors, scope and
// locks refuse as before. Planted fault: the number of findings is compared.
int editsWithRemarks(const std::string& chartText) {
    const std::string says = "the drum row stops inside a bar: 20 steps, bars here have 16; filled with 12 rests to 2 bars";
    const std::string shortBeat = "PAT beatShort KIT\nkick  X... .... .... ....\nsnare .... .... X... .... ....\nhat   (x.x.)x8\n";
    auto baseOf = [](const std::string& text) { return cp::chartEnvelope(text, chart::Dialect::Industrial, "claude-test"); };
    auto edit = [](const v::VerbRequest& r, const std::string& pattern) {
        return "BEGIN EDIT " + r.placements.front().substr(0, r.placements.front().find(' ')) + "\n" + pattern + "END EDIT\n" + contextBlock(r) + "\nREMOVED none\n";
    };
    const auto env = baseOf(chartText);
    CHECK(env.ok());
    const Composition base = env.value().score;
    const auto req = requestOf(editInput(base, "w1-2-test"));
    {
        const auto got = v::checkVerbReply(req, &base, edit(req, shortBeat));
        if (!got.ok()) std::printf("refused: %s: %s\n", got.error().code.c_str(), got.error().message.c_str());
        CHECK(got.ok() && got.value().kind == v::ReplyKind::Fragment);
        for (const auto& d : got.value().diagnostics) std::printf("refused: %s\n", d.c_str());
        CHECK(got.value().canApply() && holds(got.value().warnings, says));
        CHECK(v::wholeScoreEventDiff(base, *got.value().result, got.value().scope) == 0);
    }
    {  // with an error as well
        const auto bad = v::checkVerbReply(req, &base, edit(req, shortBeat + "WOBBLE this is not a chart line\n"));
        CHECK(bad.ok() && !bad.value().canApply() && holds(bad.value().diagnostics, "WOBBLE") && !holds(bad.value().diagnostics, says));
    }
    {  // outside the selection (bars 5-6 only, the pattern also plays in bars 7-8), and on a locked lane
        v::VerbInput narrow = editInput(base, "w1-2-test");
        narrow.scope.end = barTick(base, 7);
        const auto nreq = requestOf(narrow);
        CHECK(CODE(v::checkVerbReply(nreq, &base, edit(nreq, shortBeat)), "regen.outside_scope"));
        Composition locked = base;
        for (auto& t : locked.tracks)
            if (t.name == "02 Snare") t.locked = true;
        const auto lreq = requestOf(editInput(locked, "w1-2-test"));
        CHECK(CODE(v::checkVerbReply(lreq, &locked, edit(lreq, shortBeat)), "regen.lock_violation"));
    }
    {  // the song already has the short row: kept in the edit it is not a new remark
        const std::string oldRow = "snare .... X... .... X... ....\n";
        const auto had = baseOf(replaceAll(chartText, "snare .... X... .... X...\n", oldRow));
        CHECK(had.ok());
        const Composition old = had.value().score;
        const auto oreq = requestOf(editInput(old, "w1-2-test"));
        const auto got = v::checkVerbReply(oreq, &old, edit(oreq, "PAT beatX KIT\nkick  X... X... X... X...\n" + oldRow + "hat   (x.x.)x4\n"));
        CHECK(got.ok() && got.value().canApply() && !holds(got.value().warnings, "stops inside a bar"));
    }
    {  // the whole song a step up, with a new pattern that nothing plays and that has a short row: no note is added
        v::VerbInput in = editInput(base, "w1-2-test");
        in.verb = v::Verb::GlobalChange;
        in.sentence = "raise the whole song by a whole step";
        in.scope = {};
        in.scope.permittedFields = {v::Field::Pitch};
        const auto greq = requestOf(in);
        const std::string raised = slurp(dir + "/replies/global_pitch.txt");
        const std::string spare = "PAT spare KIT\nsnare .... X... .... X... ....\nPAT padL PAD\n";
        const auto got = v::checkVerbReply(greq, &base, replaceAll(raised, "PAT padL PAD\n", spare));
        CHECK(got.ok() && got.value().kind == v::ReplyKind::ChartFull);
        for (const auto& d : got.value().diagnostics) std::printf("refused: %s\n", d.c_str());
        CHECK(got.value().canApply() && holds(got.value().warnings, says));
        const auto bad = v::checkVerbReply(greq, &base, replaceAll(raised, "PAT padL PAD\n", "WOBBLE\nPAT padL PAD\n"));
        CHECK(bad.ok() && !bad.value().canApply() && holds(bad.value().diagnostics, "WOBBLE"));
    }
    return 0;
}

int requests(const Composition& song, const std::string& chartText) {
    const std::string token = "w1-2-test";
    // determinism and the stored bytes
    {
        v::VerbInput ask;
        ask.privateMarks = [] { return mg::PrivateMarks{}; };
        ask.verb = v::Verb::Ask;
        ask.sentence = "why does the second chorus feel weaker than the verse?";
        ask.baseRevision = "rev_test";
        ask.baseToken = token;
        ask.song = &song;
        ask.scope.occurrenceId = "s4";
        ask.critique = "the choruses repeat the verse riff";
        auto a = v::buildVerbRequest(ask), b = v::buildVerbRequest(ask);
        CHECK(a.ok() && b.ok() && a.value().request && b.value().request);
        CHECK(a.value().request->text == b.value().request->text);
        const auto& t = a.value().request->text;
        CHECK(t.find("SENTENCE\n" + ask.sentence + "\nEND SENTENCE\n") != std::string::npos);
        CHECK(t.find("BASE revision=rev_test score=" + edit::canonicalEventHash(song)) != std::string::npos);
        CHECK(t.find("the choruses repeat the verse riff") != std::string::npos);
        CHECK(t.find("SONG chart dialect=industrial\n" + chartText) != std::string::npos);
        CHECK(a.value().request->textSha256 == sha256Hex(t));
        CHECK(expectedText("ask.txt", t));
        auto e = requestOf(editInput(song, token));
        CHECK(e.placements.size() == 1 && e.placements.front().rfind("s2.", 0) == 0);
        CHECK(!e.contextBefore.empty() && !e.contextAfter.empty());
        CHECK(expectedText("section_edit.txt", e.text));
        v::VerbInput g = editInput(song, token);
        g.verb = v::Verb::GlobalChange;
        g.sentence = "raise the whole song by a whole step";
        g.scope = {};
        g.scope.permittedFields = v::fieldsNamedIn(g.sentence);
        CHECK(g.scope.permittedFields == std::vector<v::Field>{v::Field::Pitch});
        CHECK(expectedText("global_change.txt", requestOf(g).text));
        v::VerbInput c;
        c.privateMarks = [] { return mg::PrivateMarks{}; };
        c.verb = v::Verb::Create;
        c.sentence = "an industrial metal song at 140 BPM with a half-time bridge";
        const auto cr = requestOf(c);
        CHECK(cr.text.find("VERB create\nSENTENCE\n" + c.sentence) == 0 && cr.text.find("\nSONG chart") == std::string::npos && cr.text.find("\nSONG mgl") == std::string::npos);
        CHECK(expectedText("create.txt", cr.text));
        // MG-3602: an empty brief keeps the request bytes; a brief adds one BRIEF section before FORMAT
        v::VerbInput cb = c;
        cb.brief = "Band: KICK drums\nJSON {}";
        const auto crb = requestOf(cb);
        CHECK(crb.text == cr.text.substr(0, cr.text.find("FORMAT\n")) + "BRIEF\n" + cb.brief + "\nEND BRIEF\n" +
                              cr.text.substr(cr.text.find("FORMAT\n")));
        // overflow: never cut
        ask.limitBytes = 200;
        CHECK(CODE(v::buildVerbRequest(ask), "ai.verb.context_overflow"));
        v::VerbInput longer = ask;
        longer.limitBytes = v::kRouteLimitBytes;
        longer.sentence = std::string(4001, 'a');
        CHECK(CODE(v::buildVerbRequest(longer), "ai.verb.sentence"));
    }
    // no chart source: edit verbs refused, Ask sends MGL text
    {
        Composition plain = song;
        plain.metadata.clear();
        CHECK(CODE(v::buildVerbRequest(editInput(plain, token)), "ai.verb.no_chart_source"));
        v::VerbInput ask;
        ask.privateMarks = [] { return mg::PrivateMarks{}; };
        ask.verb = v::Verb::Ask;
        ask.sentence = "what key is this in?";
        ask.song = &plain;
        auto r = requestOf(ask);
        CHECK(r.songForm == "mgl" && !r.chartStale && r.text.find("SONG mgl\n") != std::string::npos);
    }
    // FR-018: a manual note edit makes the chart stale
    {
        Composition edited = song;
        Track* snare = nullptr;
        for (auto& t : edited.tracks)
            if (t.name == "02 Snare") snare = &t;
        CHECK(snare && !snare->notes.empty());
        snare->notes.front().velocity = snare->notes.front().velocity > 64 ? 30 : 120;
        const auto st = v::chartStaleness(edited);
        CHECK(st.hasChart && st.stale && st.lanes == std::vector<std::string>{"02 Snare"} && st.bars == std::vector<int>{1});
        auto refused = v::buildVerbRequest(editInput(edited, token));
        CHECK(CODE(refused, "ai.verb.chart_stale"));
        CHECK(refused.error().message.find("02 Snare") != std::string::npos);
        v::VerbInput g = editInput(edited, token);
        g.verb = v::Verb::GlobalChange;
        g.scope = {};
        g.scope.permittedFields = {v::Field::Pitch};
        CHECK(CODE(v::buildVerbRequest(g), "ai.verb.chart_stale"));
        v::VerbInput ask;
        ask.privateMarks = [] { return mg::PrivateMarks{}; };
        ask.verb = v::Verb::Ask;
        ask.sentence = "what changed?";
        ask.song = &edited;
        auto r = requestOf(ask);
        CHECK(r.songForm == "mgl" && r.chartStale && r.text.find("out of date") != std::string::npos);
        CHECK(!v::chartStaleness(song).stale);
    }
    // one question at a time, never sent
    {
        v::VerbInput in = editInput(song, token);
        in.sentence = "make the chorus louder at 90 bpm";
        in.scope.occurrenceId.clear();
        in.verb = v::Verb::Ask;
        in.controls.tempo = 120;
        auto q = v::buildVerbRequest(in);
        CHECK(q.ok() && q.value().question && !q.value().request);
        CHECK(q.value().question->topic == "target" && q.value().question->choices.size() == 2);
        CHECK(q.value().question->choices[0] == "s2 Chorus" && q.value().question->choices[1] == "s4 Chorus");
        in.resolved.insert("target");
        auto q2 = v::buildVerbRequest(in);
        CHECK(q2.ok() && q2.value().question && q2.value().question->topic == "tempo");
        in.resolved.insert("tempo");
        auto r = v::buildVerbRequest(in);
        CHECK(r.ok() && r.value().request && !r.value().question);
        CHECK(r.value().request->text.find("Which") == std::string::npos);
    }
    // scope refusals, incl. tightening (a): part of one pass of a (...)xN repeat
    {
        v::VerbInput in = editInput(song, token);
        in.scope.occurrenceId = "s9";
        CHECK(CODE(v::buildVerbRequest(in), "ai.verb.unknown_target"));
        in = editInput(song, token);
        in.scope.lanes = {"NOPE"};
        CHECK(CODE(v::buildVerbRequest(in), "ai.verb.unknown_target"));
        in = editInput(song, token);
        in.scope.end = in.scope.begin + 960;  // half of bar 5: the hat repeat of that pass is cut
        CHECK(CODE(v::buildVerbRequest(in), "ai.verb.unknown_target"));
        in = editInput(song, token);
        in.scope.end = barTick(song, 7);  // bars 5-6: whole passes
        CHECK(v::buildVerbRequest(in).ok());
        in = editInput(song, token);
        in.scope.end = barTick(song, 12);
        CHECK(CODE(v::buildVerbRequest(in), "ai.verb.scope"));
    }
    return 0;
}

int sectionEdits(const std::string& chartText) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "verbs").value();
    ws::Actor person = ws::Actor::user();
    person.fileImport = true;
    CHECK(cp::importChart(svc, "main", chartText, chart::Dialect::Industrial, "claude-test", person).ok());
    auto head = svc.snapshot("main").value();
    const Composition base = head.envelope.score;
    const std::string token = head.token.str();
    const auto req = requestOf(editInput(base, token));

    // decline, unknown target, wrong part, context mismatch, unreadable, outside scope, no-op
    {
        auto d = v::checkVerbReply(req, &base, reply("decline.txt", req));
        CHECK(d.ok() && d.value().kind == v::ReplyKind::Decline && !d.value().result && d.value().text.find("DECLINE") == 0);
        CHECK(CODE(v::checkVerbReply(req, &base, reply("section_unknown_target.txt", req)), "ai.verb.unknown_target"));
        CHECK(CODE(v::checkVerbReply(req, &base, reply("section_wrong_part.txt", req)), "ai.verb.unknown_target"));
        CHECK(CODE(v::checkVerbReply(req, &base, reply("section_context_mismatch.txt", req)), "ai.verb.context_mismatch"));
        auto u = v::checkVerbReply(req, &base, reply("section_unreadable.txt", req));
        CHECK(u.ok() && u.value().kind == v::ReplyKind::Fragment && !u.value().diagnostics.empty() && !u.value().canApply());
        CHECK(u.value().diagnostics.front().find("line ") == 0);
        CHECK(CODE(v::checkVerbReply(req, &base, reply("section_noop.txt", req)), "ai.verb.no_op"));
        v::VerbInput narrow = editInput(base, token);
        narrow.scope.end = barTick(base, 7);  // bars 5-6 only: the looped pattern also changes bars 7-8
        const auto nreq = requestOf(narrow);
        CHECK(CODE(v::checkVerbReply(nreq, &base, reply("section_outside.txt", nreq)), "regen.outside_scope"));
    }
    // lock violation: the snare lane is locked
    {
        Composition locked = base;
        for (auto& t : locked.tracks)
            if (t.name == "02 Snare") t.locked = true;
        const auto lreq = requestOf(editInput(locked, token));
        CHECK(CODE(v::checkVerbReply(lreq, &locked, reply("section_valid.txt", lreq)), "regen.lock_violation"));
    }
    // valid: the REMOVED list must name the removed events, else a conflict the person must accept
    auto first = v::checkVerbReply(req, &base, reply("section_valid.txt", req));
    CHECK(first.ok() && first.value().result);
    const std::string removed = join(first.value().removedEvents);
    CHECK(!first.value().removedEvents.empty());
    CHECK(!first.value().conflicts.empty());  // "REMOVED {{REMOVED}}" filled with "none"
    auto ok = v::checkVerbReply(req, &base, reply("section_valid.txt", req, removed));
    CHECK(ok.ok() && ok.value().canApply() && ok.value().kind == v::ReplyKind::Fragment);
    const auto& chk = ok.value();
    CHECK(chk.conflicts.empty());
    CHECK(v::wholeScoreEventDiff(base, *chk.result, chk.scope) == 0);  // SC-004
    CHECK(edit::canonicalEventHash(*chk.result) != edit::canonicalEventHash(base));
    {
        int removedNotes = 0;
        for (const auto& lc : chk.changes) removedNotes += lc.removed;
        CHECK(removedNotes > 0);
    }
    // siblings: the second chorus (s4) is byte-identical in the score, and the original pattern text is unchanged
    {
        const Tick b4 = barTick(base, 13), e4 = barTick(base, 17);
        for (std::size_t i = 0; i < base.tracks.size(); ++i) {
            std::vector<Note> x, y;
            for (const auto& n : base.tracks[i].notes)
                if (n.start >= b4 && n.start < e4) x.push_back(n);
            for (const auto& n : chk.result->tracks[i].notes)
                if (n.start >= b4 && n.start < e4) y.push_back(n);
            CHECK(x == y);
        }
        CHECK(chk.resultChart.find("PAT beat KIT\nkick  X... ..X. X... ..X.\nsnare .... X... .... X...\nhat   (x.x.)x4\n") != std::string::npos);
        CHECK(chk.resultChart.find("PAT beat_2 KIT") != std::string::npos);
        const std::string& src = chk.result->metadata.at(cp::kSourceKey);
        CHECK(src == chk.resultChart);
        CHECK(chk.result->metadata.at(v::kEventsShaKey) == sha256Hex(v::chartEventsText(*chk.result)));
        CHECK(!v::chartStaleness(*chk.result).stale);  // FR-018 stays quiet after the applied edit
    }
    // apply through the MG-3590 flow, then undo restores the base hash (SC-003)
    {
        auto flow = orch::CandidateFlow::open(svc, "main").value();
        edit::CandidateDetails det;
        det.tool = "ai.verb.section_edit";
        det.parameters = {{"provider", "claude-code"}, {"request_sha256", req.textSha256}};
        auto id = flow.keep(chk.proposal(req, base), det, orch::CandidateSource::AiVerb);
        CHECK(id.ok());
        CHECK(flow.apply(id.value(), ws::Actor::user(), "half-time drums").ok());
        const auto applied = svc.snapshot("main").value().envelope.score;
        CHECK(edit::canonicalEventHash(applied) == edit::canonicalEventHash(*chk.result));
        CHECK(applied.metadata.at(cp::kSourceKey) == chk.resultChart);
        CHECK(flow.undo(id.value(), ws::Actor::user()).ok());
        CHECK(edit::canonicalEventHash(svc.snapshot("main").value().envelope.score) == edit::canonicalEventHash(base));
    }
    // the crossing pad note (bar 16 into bar 17) is kept while the outro's pad is edited
    {
        v::VerbInput in;
        in.privateMarks = [] { return mg::PrivateMarks{}; };
        in.verb = v::Verb::SectionEdit;
        in.sentence = "make the outro pad softer and higher";
        in.baseToken = token;
        in.song = &base;
        in.scope.occurrenceId = "s5";
        in.scope.lanes = {"PAD"};
        in.scope.begin = barTick(base, 17);
        in.scope.end = barTick(base, 19);
        const auto preq = requestOf(in);
        auto probe = v::checkVerbReply(preq, &base, reply("section_pad_outro.txt", preq));
        CHECK(probe.ok() && probe.value().result);
        auto pad = v::checkVerbReply(preq, &base, reply("section_pad_outro.txt", preq, join(probe.value().removedEvents)));
        CHECK(pad.ok() && pad.value().canApply());
        const Track* bt = nullptr;
        const Track* rt = nullptr;
        for (std::size_t i = 0; i < base.tracks.size(); ++i)
            if (base.tracks[i].name == "21 Dark pad") {
                bt = &base.tracks[i];
                rt = &pad.value().result->tracks[i];
            }
        CHECK(bt && rt);
        bool crossing = false;
        for (const auto& n : bt->notes)
            if (n.start < in.scope.begin && n.end() > in.scope.begin) {
                crossing = true;
                CHECK(std::find(rt->notes.begin(), rt->notes.end(), n) != rt->notes.end());
            }
        CHECK(crossing);
        CHECK(!pad.value().atBegin.sounding.empty());  // the boundary state names the crossing note
        CHECK(v::wholeScoreEventDiff(base, *pad.value().result, pad.value().scope) == 0);
    }
    // MG-5404: the bass of the second chorus (bars 13-16) is written again; the first bass note of bar 17 starts 1 tick early and stays
    {
        v::VerbInput in = editInput(base, token);
        in.sentence = "make the bass half as busy here";
        in.scope.occurrenceId = "s4";
        in.scope.lanes = {"BASS"};
        in.scope.begin = barTick(base, 13);
        in.scope.end = barTick(base, 17);
        const auto breq = requestOf(in);
        const std::string half = "BEGIN EDIT " + breq.placements.front().substr(0, breq.placements.front().find(' ')) +
                                 "\nPAT bassHalf BASS\nG X... .... X... .... : E1\nEND EDIT\n" + contextBlock(breq) + "\nREMOVED none\n";
        const auto lane = std::find_if(base.tracks.begin(), base.tracks.end(), [](const Track& t) { return t.name == "09 Picked bass"; });
        CHECK(lane != base.tracks.end());
        const auto isEarly = [&](const Note& n) { return n.start < in.scope.end && n.start + 20 >= in.scope.end && n.end() > in.scope.end; };
        const auto early = std::find_if(lane->notes.begin(), lane->notes.end(), isEarly);
        CHECK(early != lane->notes.end());
        const auto got = v::checkVerbReply(breq, &base, half);
        if (!got.ok()) std::printf("refused: %s: %s\n", got.error().code.c_str(), got.error().message.c_str());
        CHECK(got.ok() && got.value().result);
        Composition after = *got.value().result;
        auto& notes = after.tracks[static_cast<std::size_t>(lane - base.tracks.begin())].notes;
        CHECK(notes.size() < lane->notes.size());
        const auto kept = std::find(notes.begin(), notes.end(), *early);
        CHECK(kept != notes.end() && v::wholeScoreEventDiff(base, after, got.value().scope) == 0);
        notes.erase(kept);
        CHECK(v::wholeScoreEventDiff(base, after, got.value().scope) == 1);
        // An answer whose chart does not play that note changes bar 17: refused.
        Composition other = base;
        for (Note& n : other.tracks[static_cast<std::size_t>(lane - base.tracks.begin())].notes)
            if (isEarly(n)) n.pitch += 5;
        CHECK(CODE(v::checkVerbReply(breq, &other, half), "regen.outside_scope"));
    }
    return 0;
}

int globalCreateAsk(const std::string& chartText) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "verbs").value();
    ws::Actor person = ws::Actor::user();
    person.fileImport = true;
    CHECK(cp::importChart(svc, "main", chartText, chart::Dialect::Industrial, "claude-test", person).ok());
    auto head = svc.snapshot("main").value();
    const Composition base = head.envelope.score;
    v::VerbInput in = editInput(base, head.token.str());
    in.verb = v::Verb::GlobalChange;
    in.sentence = "raise the whole song by a whole step";
    in.scope = {};
    in.scope.permittedFields = {v::Field::Pitch};
    const auto req = requestOf(in);
    auto g = v::checkVerbReply(req, &base, slurp(dir + "/replies/global_pitch.txt"));
    CHECK(g.ok() && g.value().canApply() && g.value().kind == v::ReplyKind::ChartFull);
    CHECK(!g.value().affectedRanges.empty() && !g.value().changes.empty());
    for (const auto& lc : g.value().changes) CHECK(lc.lane == "09 Picked bass" || lc.lane == "12 Guitar left chug");
    CHECK(g.value().requestedPart.empty() && g.value().outsidePart.empty());  // MG-3795: the whole song was asked for
    {  // MG-3795: what lies outside the part a sentence names. The oracle reads the range texts ("s2 \"Chorus\" 09 Picked bass ...").
        auto outside = [&](const std::string& sentence, const std::string& part, const std::string& section, const std::string& lane) {
            v::VerbInput named = in;
            named.sentence = sentence;
            const auto c = v::checkVerbReply(requestOf(named), &base, slurp(dir + "/replies/global_pitch.txt"));
            if (!c.ok() || c.value().requestedPart != part || c.value().affectedRanges != g.value().affectedRanges) return false;
            std::vector<std::string> want;
            for (const auto& r : c.value().affectedRanges)
                if (r.find(section) == std::string::npos || r.find(lane) == std::string::npos) want.push_back(r);
            return c.value().outsidePart == want;
        };
        CHECK(outside("raise the chorus bass by a whole step", "chorus; bass", "Chorus", "Picked bass"));
        CHECK(outside("Raise the choruses by a whole step", "chorus", "Chorus", ""));
        CHECK(outside("raise the guitars by a whole step", "guitar", "", "Guitar"));
        CHECK(outside("raise the bass and the guitar", "bass, guitar", "", ""));
        CHECK(outside("lead into the drop a whole step up", "", "", ""));  // no section, no instrument: the whole song
        CHECK(outside("raise the trombone a whole step", "", "", ""));     // the song has none
        CHECK(outside("raise the bass drum in the verse", "verse; kick", "Verse", "Kick"));
    }
    CHECK(CODE(v::checkVerbReply(req, &base, slurp(dir + "/replies/global_velocity.txt")), "ai.verb.field_not_permitted"));
    CHECK(CODE(v::checkVerbReply(req, &base, slurp(dir + "/replies/global_added.txt")), "ai.verb.field_not_permitted"));
    CHECK(CODE(v::checkVerbReply(req, &base, slurp(dir + "/replies/global_tempo.txt")), "ai.verb.field_not_permitted"));
    CHECK(CODE(v::checkVerbReply(req, &base, slurp(dir + "/replies/global_noop.txt")), "ai.verb.no_op"));
    auto d = v::checkVerbReply(req, &base, slurp(dir + "/replies/decline.txt"));
    CHECK(d.ok() && d.value().kind == v::ReplyKind::Decline);
    {  // a locked lane cannot be transposed
        Composition locked = base;
        for (auto& t : locked.tracks)
            if (t.name == "09 Picked bass") t.locked = true;
        CHECK(CODE(v::checkVerbReply(req, &locked, slurp(dir + "/replies/global_pitch.txt")), "regen.lock_violation"));
    }
    {  // apply and undo through the flow
        auto flow = orch::CandidateFlow::open(svc, "main").value();
        edit::CandidateDetails det;
        det.tool = "ai.verb.global_change";
        auto id = flow.keep(g.value().proposal(req, base), det, orch::CandidateSource::AiVerb);
        CHECK(id.ok());
        CHECK(flow.apply(id.value(), ws::Actor::user(), "up a whole step").ok());
        CHECK(flow.undo(id.value(), ws::Actor::user()).ok());
        CHECK(edit::canonicalEventHash(svc.snapshot("main").value().envelope.score) == edit::canonicalEventHash(base));
    }
    // create
    {
        v::VerbInput c;
        c.privateMarks = [] { return mg::PrivateMarks{}; };
        c.verb = v::Verb::Create;
        c.sentence = "an industrial metal song at 140 BPM with a half-time bridge";
        const auto creq = requestOf(c);
        auto ok = v::checkVerbReply(creq, nullptr, slurp(dir + "/replies/create_valid.txt"));
        CHECK(ok.ok() && ok.value().kind == v::ReplyKind::ChartSong && ok.value().canApply());
        CHECK(ok.value().dialect == chart::Dialect::Industrial && ok.value().result->sections.size() == 2);
        CHECK(ok.value().resultChart.find("SONG \"Iron Sentence\"") == 0);
        auto bad = v::checkVerbReply(creq, nullptr, slurp(dir + "/replies/create_unreadable.txt"));
        CHECK(bad.ok() && !bad.value().canApply() && !bad.value().diagnostics.empty());
        auto dec = v::checkVerbReply(creq, nullptr, slurp(dir + "/replies/decline.txt"));
        CHECK(dec.ok() && dec.value().kind == v::ReplyKind::Decline && !dec.value().result);
        c.sentence = "a funk song for a slow dance";
        CHECK(v::dialectNamedIn(c.sentence) == chart::Dialect::Funk);
        CHECK(v::dialectNamedIn("a song") == std::nullopt);
    }
    // ask: read only, bar references
    {
        v::VerbInput a;
        a.privateMarks = [] { return mg::PrivateMarks{}; };
        a.verb = v::Verb::Ask;
        a.sentence = "why is the chorus weak?";
        a.song = &base;
        a.scope.occurrenceId = "s2";
        const auto areq = requestOf(a);
        const std::string before = edit::canonicalEventHash(base);
        auto ans = v::checkVerbReply(areq, &base, slurp(dir + "/replies/ask_answer.txt"));
        CHECK(ans.ok() && ans.value().kind == v::ReplyKind::Text && !ans.value().result && !ans.value().canApply());
        std::vector<int> bars;
        for (const auto& r : ans.value().barRefs) bars.push_back(r.bar * (r.exists ? 1 : -1));
        CHECK((bars == std::vector<int>{5, 5, 6, 7, 8, -99}));
        CHECK(edit::canonicalEventHash(base) == before);
    }
    // the outcome line (FR-014)
    CHECK((v::VerbOutcome{"refused", "ai.verb.no_op", "", "call-7"}.text() == "ai.verb.outcome refused ai.verb.no_op call=call-7"));
    return 0;
}

}  // namespace

namespace {
// MG-4740: no request is built when the locks refuse every answer; a lock beside the request's part of the song changes nothing.
int locksBeforeSending(const Composition& song) {
    const auto refusedFor = [](const v::VerbInput& in, const char* lock) {
        const auto r = v::buildVerbRequest(in);
        if (!r.ok()) std::printf("%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
        return !r.ok() && r.error().code == "ai.verb.locked" && r.error().message.find(lock) != std::string::npos &&
               r.error().message.find("Unlock it and ask again") != std::string::npos;
    };
    const auto trackNamed = [](Composition& c, const char* name) -> Track& {
        return *std::find_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.name == name; });
    };
    Composition section = song;
    section.sections[1].locked = true;
    v::VerbInput in = editInput(section, "w1-2-test");
    CHECK(refusedFor(in, section.sections[1].label.c_str()));
    Composition lane = song;
    trackNamed(lane, "02 Snare").locked = true;
    in = editInput(lane, "w1-2-test");
    CHECK(v::buildVerbRequest(in).ok());  // the kick and the hats may change
    in.scope.lanes = {"SNARE"};
    CHECK(refusedFor(in, "track '02 Snare'"));
    Composition elsewhere = song;
    elsewhere.sections[0].locked = true;
    trackNamed(elsewhere, "09 Picked bass").locked = true;
    CHECK(v::buildVerbRequest(editInput(elsewhere, "w1-2-test")).ok());

    v::VerbInput global = editInput(song, "w1-2-test");
    global.verb = v::Verb::GlobalChange;
    global.scope = {};
    global.scope.permittedFields = {v::Field::Velocity};
    global.sentence = "make everything louder";
    CHECK(v::buildVerbRequest(global).ok());
    global.song = &lane;
    CHECK(v::buildVerbRequest(global).ok());
    Composition all = song;
    for (Track& t : all.tracks) t.locked = true;
    global.song = &all;
    CHECK(refusedFor(global, "track '02 Snare'"));

    v::VerbInput create;
    create.verb = v::Verb::Create;
    create.sentence = "an industrial metal song at 140 BPM with a half-time bridge";
    const std::string plain = requestOf(create).text;
    create.replaces = &song;
    CHECK(requestOf(create).text == plain);  // the open song is not in the request
    create.replaces = &lane;
    CHECK(refusedFor(create, "track '02 Snare'"));
    CHECK(v::lockInTheWay(v::Verb::Ask, {}, all).empty());

    // MG-5098: region locks that cannot be read. Planted faults: 5098-new-song-says-unlock, 5098-part-says-unlock.
    Composition broken = song;
    broken.metadata[kRegionLocksKey] = "{";
    create.replaces = &broken;
    global.song = &broken;
    for (const v::VerbInput& each : {create, global, editInput(broken, "w1-2-test")}) {
        const auto r = v::buildVerbRequest(each);
        CHECK(!r.ok() && r.error().code == "ai.verb.locked");
        CHECK(r.error().message.find("Remove them in the Region locks panel, or go back to a version") != std::string::npos);
        CHECK(r.error().message.find("nlock") == std::string::npos);
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(ai_verbs_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("ai_verbs_check: FAIL no fixture folder\n");
        return 1;
    }
    dir = argv[1];
    writeExpected = argc > 2 && std::strcmp(argv[2], "--write-expected") == 0;
    const std::string chartText = slurp(dir + "/industrial-small.mgchart");
    auto compiled = chart::compileChart(chartText, chart::Dialect::Industrial);
    if (!compiled.ok()) {
        std::printf("ai_verbs_check: FAIL fixture does not build: %s\n", compiled.error().message.c_str());
        return 1;
    }
    for (const auto& p : compiled.value().doc.problems) std::printf("fixture remark: %s\n", p.text().c_str());
    auto env = cp::chartEnvelope(chartText, chart::Dialect::Industrial, "claude-test");
    if (!env.ok()) return 1;
    const Composition song = env.value().score;
    if (int r = requests(song, chartText)) return r;
    if (int r = sectionEdits(chartText)) return r;
    if (int r = globalCreateAsk(chartText)) return r;
    if (int r = newSongWithRemarks()) return r;
    if (int r = locksBeforeSending(song)) return r;
    if (int r = editsWithRemarks(chartText)) return r;
    {  // the funk fixture builds and gives a chart request
        const std::string funk = slurp(dir + "/funk-small.mgchart");
        auto fenv = cp::chartEnvelope(funk, chart::Dialect::Funk, "claude-test");
        CHECK(fenv.ok());
        v::VerbInput a;
        a.privateMarks = [] { return mg::PrivateMarks{}; };
        a.verb = v::Verb::Ask;
        a.sentence = "is the clav too busy?";
        a.song = &fenv.value().score;
        CHECK(requestOf(a).text.find("SONG chart dialect=funk\n") != std::string::npos);
    }
    std::printf("ai_verbs_check: OK\n");
    return 0;
}
