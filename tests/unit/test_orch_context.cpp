// MG-220 context compression: bounded deterministic symbolic summaries (bars, runs, sections) of long compositions,
// exact preservation of every lock and reference id (or refusal), role-needed classes kept at the coarsest level,
// exact-note retrieval, minimization. Fixtures: a ~1200 s lead-composer plan compiled to a long score and an original
// inline MGL plan. Oracles in this file recount ids, chords and note counts directly from the score.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/context_compression.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

namespace {
mgl::Project compileDoc(const mgl::Document& d) {
    mgl::Project p;
    p.plan = d;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) qFatal("compile failed");
    p.score = *c.composition;
    return p;
}
mgl::Project projectFrom(const std::string& text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) qFatal("parse failed");
    return compileDoc(*r.document);
}
const char* kShort =
    "MGL 1\nCOMPOSITION \"Private working title\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK MEL { ROLE lead; THEME T }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
mgl::Project longProject() {
    static const mgl::Project p = [] {
        orch::CompositionBrief b;
        b.genre = "synthwave";
        b.durationSeconds = 1200;
        auto lead = orch::planComposition(b);
        if (!lead.ok()) qFatal("plan failed");
        return compileDoc(lead.plan->plan);
    }();
    return p;
}
std::unique_ptr<orch::CompositionState> stateOf(mgl::Project p, std::vector<orch::IntentConstraint> cs = {}) {
    auto r = orch::CompositionState::create(std::move(p), std::move(cs));
    if (!r.ok()) qFatal("create: %s", r.error.message.c_str());
    return std::move(r.state);
}
void lockMany(orch::CompositionState& st) {
    const auto s = st.current();
    auto req = orch::requestOn(*s, "user", orch::ChangeKind::LockUpdate);
    const auto& c = s->project.score;
    int n = 0;
    for (const auto& t : c.tracks)
        for (const auto& note : t.notes)
            if (n < 40 && t.name != c.tracks.back().name) {
                orch::LockEdit e;
                e.target = orch::LockTarget::Note;
                e.noteId = note.id;
                req.lockEdits.push_back(e);
                ++n;
            }
    orch::LockEdit tr;
    tr.target = orch::LockTarget::Track;
    tr.name = c.tracks.back().name;
    req.lockEdits.push_back(tr);
    if (c.chords.size() > 3) {
        orch::LockEdit ch;
        ch.target = orch::LockTarget::Chord;
        ch.chordIndex = 3;
        req.lockEdits.push_back(ch);
    }
    orch::LockEdit sec;
    sec.target = orch::LockTarget::Section;
    sec.name = c.sections.front().label;
    req.lockEdits.push_back(sec);
    auto staged = st.stage(req);
    if (!staged.ok()) qFatal("lock: %s", staged.error.message.c_str());
    if (!st.approve({staged.pending->id, staged.pending->baseRevision, "user"}).ok()) qFatal("lock approve");
}
std::set<std::string> strings(const Json& a) {
    std::set<std::string> s;
    for (const auto& x : a.asArray()) s.insert(x.isString() ? x.asString() : std::to_string(x.asInt()));
    return s;
}
// Every lock and reference id of the snapshot is in the summary (independent recount from the snapshot / score).
void expectIds(const orch::Snapshot& s, const orch::ContextSummary& c) {
    const Json& j = c.context;
    QCOMPARE(j["revision"].asString(), s.contentRevision);
    std::set<std::string> lt(s.locks.tracks.begin(), s.locks.tracks.end()), ls(s.locks.sections.begin(), s.locks.sections.end()), ln, lc;
    for (auto id : s.locks.notes) ln.insert(std::to_string(id));
    for (auto i : s.locks.chords) lc.insert(std::to_string(i));
    QCOMPARE(strings(j["locks"]["tracks"]), lt);
    QCOMPARE(strings(j["locks"]["notes"]), ln);
    QCOMPARE(strings(j["locks"]["chords"]), lc);
    QCOMPARE(strings(j["locks"]["sections"]), ls);
    std::set<std::string> secs, tracks, motifs, idents, cons;
    for (const auto& x : j["sections"].asArray()) secs.insert(x["label"].asString());
    for (const auto& x : j["tracks"].asArray()) tracks.insert(x["name"].asString());
    for (const auto& x : j["motifs"].asArray()) {
        motifs.insert(x["name"].asString());
        idents.insert(x["identity"].asString());
    }
    for (const auto& x : j["constraints"].asArray()) cons.insert(x["id"].asString());
    for (const auto& sec : s.project.score.sections) QVERIFY2(secs.count(sec.label), sec.label.c_str());
    for (const auto& t : s.project.score.tracks) QVERIFY2(tracks.count(t.name), t.name.c_str());
    for (const auto& m : s.motifs) {
        QVERIFY(motifs.count(m.name));
        QVERIFY(idents.count(m.identity));
    }
    for (const auto& k : s.constraints) QVERIFY(cons.count(k.id));
}
int detailRank(orch::ContextDetail d) { return static_cast<int>(d); }
}  // namespace

class TestOrchContext : public QObject {
    Q_OBJECT
private slots:
    void boundedLong();
    void deterministic();
    void levels();
    void locksAndReferences();
    void budgetTooSmall();
    void roleNeedsAtSections();
    void retrieval();
    void minimization();
    void shortenedConstraintSaysSo();
    void focusAndEmpty();
    void badOptions();
    void defaultsFitLongComposition();
};

void TestOrchContext::defaultsFitLongComposition() {
    auto st = stateOf(longProject());
    for (const auto& p : orch::builtinRoleProfiles()) {
        orch::ContextOptions o;
        o.role = p.id;
        const auto c = orch::compressContext(*st->current(), o);
        // Chore C24: every role, mix_texture_reviewer included (MG-894's louder sections put it 15 bytes over), fits the
        // default budget with every needed class kept; no role is exempt.
        QVERIFY2(c.ok(), (p.id + ": " + c.error).c_str());
        QVERIFY2(c.bytes <= 8192, (p.id + ": " + std::to_string(c.bytes) + " bytes").c_str());
        QVERIFY(c.estimatedTokens <= 8192 / orch::kBytesPerTokenEstimate);
        for (const auto& n : c.needs) QVERIFY2(std::find(c.omitted.begin(), c.omitted.end(), n) == c.omitted.end(), (p.id + ": " + n).c_str());
        // A per-section summary keeps one feature per section in order, starting at the section's start bar, so a
        // compact one (no label in the features) still maps every feature to its section.
        if (c.detail == orch::ContextDetail::Sections) {
            const auto& secs = c.context["sections"].asArray();
            const auto& feats = c.context["features"].asArray();
            QCOMPARE(feats.size(), secs.size());
            for (std::size_t i = 0; i < secs.size(); ++i) {
                const auto& f = feats[i];
                QCOMPARE(f.contains("from") ? f["from"].asInt() : f["bar"].asInt(), secs[i]["start_bar"].asInt());
                if (f.contains("section")) QCOMPARE(f["section"].asString(), secs[i]["label"].asString());
            }
        }
    }
}

void TestOrchContext::boundedLong() {
    auto st = stateOf(longProject());
    const auto s = st->current();
    QVERIFY(s->timeline.totalBars >= 300);
    int lastRank = -1;
    for (std::size_t budget : {65536u, 32768u, 16384u, 8192u, 4096u, 2048u, 1024u}) {
        orch::ContextOptions o;
        o.maxBytes = budget;
        const auto c = orch::compressContext(*s, o);
        if (!c.ok()) {
            QVERIFY2(c.error.rfind("orch.ctx.budget_too_small", 0) == 0, c.error.c_str());
            QVERIFY(c.text.empty());
            continue;
        }
        QVERIFY(c.bytes <= budget);
        QCOMPARE(c.bytes, c.text.size());
        QCOMPARE(c.estimatedTokens, (c.bytes + 3) / 4);
        QVERIFY(detailRank(c.detail) >= lastRank);  // never finer at a smaller budget
        lastRank = detailRank(c.detail);
        expectIds(*s, c);
    }
    orch::ContextOptions t;
    t.maxBytes = 65536;
    t.maxTokens = 3000;
    const auto c = orch::compressContext(*s, t);
    QVERIFY2(c.ok(), c.error.c_str());
    QVERIFY(c.bytes <= 12000);
    QCOMPARE(c.budget, std::size_t(12000));
}

void TestOrchContext::deterministic() {
    auto a = stateOf(longProject());
    auto b = stateOf(longProject());
    orch::ContextOptions o;
    o.role = "harmonic_analyst";
    QCOMPARE(orch::compressContext(*a->current(), o).text, orch::compressContext(*b->current(), o).text);
}

void TestOrchContext::levels() {
    auto st = stateOf(projectFrom(kShort));
    const auto s = st->current();
    orch::ContextOptions big;
    big.maxBytes = 65536;
    const auto c = orch::compressContext(*s, big);
    QVERIFY(c.ok());
    QCOMPARE(c.detail, orch::ContextDetail::Bars);
    QCOMPARE(static_cast<int>(c.context["features"].asArray().size()), s->timeline.totalBars);
    QVERIFY(c.omitted.empty());
    auto lst = stateOf(longProject());
    orch::ContextOptions small;
    small.maxBytes = 8192;
    const auto l = orch::compressContext(*lst->current(), small);
    QVERIFY2(l.ok(), l.error.c_str());
    QVERIFY(l.detail != orch::ContextDetail::Bars);
    QCOMPARE(l.context["detail"].asString(), orch::contextDetailName(l.detail));
}

void TestOrchContext::locksAndReferences() {
    std::vector<orch::IntentConstraint> cs = {{"mood_c", orch::ConstraintKind::Mood, "calm and spacious", false, "user", ""},
                                              {"tempo_c", orch::ConstraintKind::Tempo, "100", true, "user", ""}};
    auto st = stateOf(longProject(), cs);
    lockMany(*st);
    const auto s = st->current();
    QVERIFY(s->locks.notes.size() >= 40 && !s->locks.tracks.empty() && !s->locks.sections.empty());
    int succeeded = 0;
    std::vector<std::string> roles = {""};
    for (const auto& p : orch::builtinRoleProfiles()) roles.push_back(p.id);
    for (const auto& role : roles)
        for (std::size_t budget : {2048u, 4096u, 8192u, 16384u, 32768u, 65536u}) {
            orch::ContextOptions o;
            o.role = role;
            o.maxBytes = budget;
            const auto c = orch::compressContext(*s, o);
            if (!c.ok()) {
                QVERIFY(c.error.rfind("orch.ctx.budget_too_small", 0) == 0);
                continue;
            }
            ++succeeded;
            QVERIFY(c.bytes <= budget);
            expectIds(*s, c);
        }
    QVERIFY(succeeded >= static_cast<int>(roles.size()) * 2);
}

void TestOrchContext::budgetTooSmall() {
    auto st = stateOf(longProject());
    lockMany(*st);
    // lock every note of the first track: the identifiers alone exceed the smallest budget
    const auto s0 = st->current();
    auto req = orch::requestOn(*s0, "user", orch::ChangeKind::LockUpdate);
    for (const auto& n : s0->project.score.tracks.front().notes) {
        orch::LockEdit e;
        e.target = orch::LockTarget::Note;
        e.noteId = n.id;
        req.lockEdits.push_back(e);
    }
    auto staged = st->stage(req);
    QVERIFY(staged.ok());
    QVERIFY(st->approve({staged.pending->id, staged.pending->baseRevision, "user"}).ok());
    orch::ContextOptions o;
    o.maxBytes = 1024;
    const auto c = orch::compressContext(*st->current(), o);
    QVERIFY(!c.ok());
    QVERIFY2(c.error.rfind("orch.ctx.budget_too_small", 0) == 0, c.error.c_str());
    QVERIFY(c.text.empty() && c.bytes == 0);
}

void TestOrchContext::roleNeedsAtSections() {
    auto st = stateOf(longProject());
    const auto s = st->current();
    const auto& score = s->project.score;
    auto barOf = [&](Tick t) { return score.timeMap.tickToBar(t).bar + 1; };
    // the coarsest level that still fits for each role
    auto coarse = [&](const std::string& role) {
        for (std::size_t budget = 2048; budget <= 65536; budget += 1024) {
            orch::ContextOptions o;
            o.role = role;
            o.maxBytes = budget;
            auto c = orch::compressContext(*s, o);
            if (c.ok() && c.detail == orch::ContextDetail::Sections) return c;
        }
        return orch::ContextSummary{};
    };
    const auto h = coarse("harmonic_analyst");
    QVERIFY(h.ok() && !h.context.isNull());
    QVERIFY(std::find(h.omitted.begin(), h.omitted.end(), "chords") == h.omitted.end());
    const auto& feats = h.context["features"].asArray();
    QCOMPARE(feats.size(), score.sections.size());
    for (std::size_t i = 0; i < score.sections.size(); ++i) {
        const auto& sec = score.sections[i];
        std::vector<std::string> oracle;
        for (const auto& ch : score.chords) {
            const int b = barOf(ch.start) - 1;
            if (b >= sec.startBar && b < sec.startBar + sec.bars && std::find(oracle.begin(), oracle.end(), ch.symbol) == oracle.end()) oracle.push_back(ch.symbol);
        }
        std::vector<std::string> got;
        for (const auto& x : feats[i]["chords"].asArray()) got.push_back(x.asString());
        QCOMPARE(got, oracle);
        QCOMPARE(feats[i]["section"].asString(), sec.label);
    }
    const auto r = coarse("rhythmic_analyst");
    QVERIFY(r.ok());
    const auto& rf = r.context["features"].asArray();
    for (std::size_t i = 0; i < score.sections.size(); ++i) {
        const auto& sec = score.sections[i];
        for (const auto& t : score.tracks) {
            std::int64_t n = 0;
            for (const auto& note : t.notes) {
                const int b = barOf(note.start) - 1;
                n += (b >= sec.startBar && b < sec.startBar + sec.bars) ? 1 : 0;
            }
            const Json& got = rf[i]["tracks"][t.name];
            QCOMPARE(got.isNull() ? 0 : got["n"].asInt(), n);
            if (n > 0) QVERIFY(got.contains("v"));  // velocities are a rhythm need
        }
    }
    auto mst = stateOf(projectFrom(kShort));
    orch::ContextOptions mo;
    mo.role = "melody_specialist";
    mo.maxBytes = 2048;
    const auto m = orch::compressContext(*mst->current(), mo);
    QVERIFY2(m.ok(), m.error.c_str());
    QVERIFY(std::find(m.omitted.begin(), m.omitted.end(), "motif_notes") == m.omitted.end());
    QVERIFY(m.context["motifs"].asArray().front().contains("notes"));
    for (const auto& d : m.omitted) QVERIFY(std::find(m.needs.begin(), m.needs.end(), d) == m.needs.end());
}

void TestOrchContext::retrieval() {
    auto st = stateOf(projectFrom(kShort));
    const auto s = st->current();
    const auto& c = s->project.score;
    orch::NoteQuery q;
    q.track = "LEAD";
    q.fromBar = 2;
    q.toBar = 3;
    const auto r = orch::retrieveNotes(*s, q);
    QVERIFY(r.error.empty());
    QCOMPARE(r.revision, s->contentRevision);
    std::vector<std::tuple<Tick, int, StableId>> oracle, got;
    for (const auto& t : c.tracks)
        if (t.name == "LEAD")
            for (const auto& n : t.notes) {
                const int b = c.timeMap.tickToBar(n.start).bar + 1;
                if (b >= 2 && b <= 3) oracle.push_back({n.start, n.pitch, n.id});
            }
    std::sort(oracle.begin(), oracle.end());
    for (const auto& n : r.notes) {
        QCOMPARE(n.track, std::string("LEAD"));
        got.push_back({n.start, n.pitch, n.id});
    }
    QVERIFY(!oracle.empty());
    QCOMPARE(got, oracle);
    // by ids, with a missing one
    orch::NoteQuery ids;
    ids.ids = {r.notes.front().id, 999999};
    const auto byIds = orch::retrieveNotes(*s, ids);
    QCOMPARE(byIds.notes.size(), std::size_t(1));
    QCOMPARE(byIds.notes.front(), r.notes.front());
    QCOMPARE(byIds.missing, std::vector<StableId>{999999});
    // truncation
    orch::NoteQuery small = q;
    small.maxNotes = 1;
    const auto t = orch::retrieveNotes(*s, small);
    QVERIFY(t.truncated && t.notes.size() == 1);
    // errors
    orch::NoteQuery bad;
    bad.track = "NOPE";
    QVERIFY(orch::retrieveNotes(*s, bad).error.rfind("orch.ctx.bad_query", 0) == 0);
    orch::NoteQuery range = q;
    range.fromBar = 3;
    range.toBar = 2;
    QVERIFY(orch::retrieveNotes(*s, range).error.rfind("orch.ctx.bad_query", 0) == 0);
    orch::NoteQuery lim = q;
    lim.maxNotes = 0;
    QVERIFY(!orch::retrieveNotes(*s, lim).error.empty());
    QCOMPARE(orch::retrievalToJson(r)["notes"].asArray().size(), r.notes.size());
}

void TestOrchContext::minimization() {
    std::vector<orch::IntentConstraint> cs = {{"leak", orch::ConstraintKind::Other, "use key sk-abcdefghijklmnopqrst here", false, "user", ""},
                                              {"path", orch::ConstraintKind::Other, "see C:\\Users\\someone\\notes.txt", false, "user", ""},
                                              {"long", orch::ConstraintKind::Mood, std::string(400, 'a'), false, "user", ""}};
    auto st = stateOf(projectFrom(kShort), cs);
    orch::ContextOptions o;
    o.role = "lead_composer";  // needs constraint values
    o.maxBytes = 65536;
    const auto c = orch::compressContext(*st->current(), o);
    QVERIFY2(c.ok(), c.error.c_str());
    ai::StructuredRequest probe;
    probe.system = c.text;
    orch::ProviderBudget b;
    b.maxPromptBytes = 1 << 20;
    QVERIFY(!orch::promptMinimizationViolation(probe, b));
    QVERIFY(c.text.find("Private working title") == std::string::npos);  // no title
    std::map<std::string, std::string> values;
    for (const auto& x : c.context["constraints"].asArray()) values[x["id"].asString()] = x["value"].asString();
    QCOMPARE(values["leak"], std::string("[redacted]"));
    QCOMPARE(values["path"], std::string("[redacted]"));
    QVERIFY(values["long"].size() <= orch::kMaxConstraintValueInContext);
}

// MG-4314: a constraint value over 120 bytes is cut, and the summary says so beside it with the full size. A value of exactly
// 120 bytes and a replaced one carry no such mark.
void TestOrchContext::shortenedConstraintSaysSo() {
    const std::string sharp = "\xE2\x99\xAF";  // three bytes
    std::vector<orch::IntentConstraint> cs = {{"exact", orch::ConstraintKind::Mood, std::string(120, 'a'), false, "user", ""},
                                              {"over", orch::ConstraintKind::Mood, std::string(121, 'a'), false, "user", ""},
                                              {"letter", orch::ConstraintKind::Mood, std::string(118, 'a') + sharp, false, "user", ""},
                                              {"leak", orch::ConstraintKind::Other, "use key sk-abcdefghijklmnopqrst here " + std::string(200, 'a'), false, "user", ""}};
    auto st = stateOf(projectFrom(kShort), cs);
    orch::ContextOptions o;
    o.role = "lead_composer";  // needs constraint values
    o.maxBytes = 65536;
    const auto c = orch::compressContext(*st->current(), o);
    QVERIFY2(c.ok(), c.error.c_str());
    std::map<std::string, Json> by;
    for (const auto& x : c.context["constraints"].asArray()) by[x["id"].asString()] = x;
    QCOMPARE(by["exact"]["value"].asString(), std::string(120, 'a'));
    QVERIFY(!by["exact"].contains("shortened_from_bytes"));
    QCOMPARE(by["over"]["value"].asString(), std::string(120, 'a'));
    QCOMPARE(by["over"]["shortened_from_bytes"].asInt(), std::int64_t(121));
    QCOMPARE(by["letter"]["value"].asString(), std::string(118, 'a'));  // no half letter
    QCOMPARE(by["letter"]["shortened_from_bytes"].asInt(), std::int64_t(121));
    QCOMPARE(by["leak"]["value"].asString(), std::string("[redacted]"));
    QVERIFY(!by["leak"].contains("shortened_from_bytes"));
}

void TestOrchContext::focusAndEmpty() {
    auto st = stateOf(longProject());
    orch::ContextOptions o;
    o.maxBytes = 16384;
    o.focusFromBar = 10;
    o.focusToBar = 13;
    const auto c = orch::compressContext(*st->current(), o);
    QVERIFY2(c.ok(), c.error.c_str());
    const auto& f = c.context["focus"].asArray();
    QCOMPARE(f.size(), std::size_t(4));
    QCOMPARE(f.front()["bar"].asInt(), std::int64_t(10));
    auto empty = stateOf(projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nSECTION A 2 BARS\nTRACK LD { ROLE lead }\n"));
    const auto e = orch::compressContext(*empty->current(), {});
    QVERIFY2(e.ok(), e.error.c_str());
    QCOMPARE(e.context["sections"].asArray().size(), std::size_t(1));
    QCOMPARE(e.context["tracks"].asArray().size(), std::size_t(1));
    for (const auto& x : e.context["features"].asArray()) QVERIFY(x["tracks"].asObject().empty());
}

void TestOrchContext::badOptions() {
    auto st = stateOf(projectFrom(kShort));
    const auto s = st->current();
    auto bad = [&](orch::ContextOptions o) { return orch::compressContext(*s, o).error.rfind("orch.ctx.bad_options", 0) == 0; };
    orch::ContextOptions o;
    o.maxBytes = 1023;
    QVERIFY(bad(o));
    o.maxBytes = 65537;
    QVERIFY(bad(o));
    o = {};
    o.maxTokens = 100;
    QVERIFY(bad(o));
    o = {};
    o.role = "no_such_role";
    QVERIFY(bad(o));
    o = {};
    o.focusFromBar = 1;
    o.focusToBar = 65;
    QVERIFY(bad(o));
    o = {};
    o.focusFromBar = 5;
    o.focusToBar = 2;
    QVERIFY(bad(o));
    QVERIFY(orch::compressContext(*s, {}).ok());
}

MG_QTEST_GUILESS_MAIN(test_orch_context, TestOrchContext)
#include "test_orch_context.moc"
