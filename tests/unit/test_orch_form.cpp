// MG-214 form specialist: section similarity, form roles (theme, return, development, contrast, empty), letter scheme,
// climax, form-aware checks (no return, no contrast, no climax, early climax), recurrence constraints from a `form`
// intent constraint scheme and from the request; return (plan theme), contrast, development (algorithmic form) and
// climax candidates; locks, proposals through the MG-202 state and provider commentary. Fixtures are original inline
// MGL plans and hand-built notes (PPQ 96, 4/4 = 384 ticks per bar). The oracle in this file recomputes the similarity
// and the unchanged notes from note lists.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/form_specialist.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

namespace {
std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
mgl::Project projectFrom(const std::string& text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) qFatal("parse: %s", describe(r.diagnostics).c_str());
    mgl::Project p;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) qFatal("compile: %s", describe(c.diagnostics).c_str());
    p.score = *c.composition;
    return p;
}
const char* kFixture =
    "MGL 1\nCOMPOSITION \"Form fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 6 BARS { ENERGY 0.4 }\n"
    "SECTION B 6 BARS { ENERGY 0.6 }\nSECTION A2 6 BARS { ENERGY 0.5 }\nSECTION C 6 BARS { ENERGY 0.7 }\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
std::string hand(double e1, double e2, double e3) {
    return "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS { ENERGY " + std::to_string(e1) + " }\nSECTION B 2 BARS { ENERGY " +
           std::to_string(e2) + " }\nSECTION A2 2 BARS { ENERGY " + std::to_string(e3) + " }\nTRACK LD { ROLE lead }\nTRACK DR { ROLE drums; CHANNEL 10 }\n";
}
constexpr Tick kBar = 384;
std::unique_ptr<orch::CompositionState> makeState(mgl::Project p, std::vector<orch::IntentConstraint> cs = {}) {
    auto r = orch::CompositionState::create(std::move(p), std::move(cs));
    if (!r.ok()) qFatal("create: %s", r.error.message.c_str());
    return std::move(r.state);
}
void approveLock(orch::CompositionState& st, const orch::LockEdit& e) {
    auto req = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    req.lockEdits = {e};
    auto s = st.stage(req);
    if (!s.ok()) qFatal("lock: %s", s.error.message.c_str());
    if (!st.approve({s.pending->id, s.pending->baseRevision, "user"}).ok()) qFatal("lock approve");
}
Track* trackOf(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
void put(mgl::Project& p, const std::string& name, Tick start, int pitch, Tick dur = 96) {
    Track* t = trackOf(p.score, name);
    if (!t) qFatal("no track %s", name.c_str());
    Note n;
    n.id = p.score.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    t->notes.push_back(n);
    t->sortEvents();
}
// pattern of (offset from section start, pitch, duration)
using Pat = std::vector<std::tuple<Tick, int, Tick>>;
const Pat kTheme = {{0, 60, 96}, {96, 62, 96}, {192, 64, 96}, {288, 65, 96}, {384, 67, 96}, {480, 65, 96}, {576, 64, 96}, {672, 62, 96}};
const Pat kOther = {{0, 72, 192}, {192, 71, 192}, {384, 69, 192}, {576, 67, 192}};
void place(mgl::Project& p, const std::string& trk, int bar0, const Pat& pat, int shift = 0) {
    for (const auto& [o, pitch, d] : pat) put(p, trk, bar0 * kBar + o, pitch + shift, d);
}
Pat offsetPat(Tick off, std::vector<int> pitches) {
    Pat out;
    for (std::size_t i = 0; i < pitches.size(); ++i) out.push_back({off + static_cast<Tick>(i) * 192, pitches[i], 96});
    return out;
}
orch::Snapshot snap(const mgl::Project& p, std::vector<orch::IntentConstraint> cs = {}) { return orch::buildSnapshot(p, std::move(cs), 1, 0); }
const orch::FormFinding* find(const orch::FormReview& r, const std::string& code) {
    for (const auto& f : r.findings)
        if (f.code == code) return &f;
    return nullptr;
}
const orch::FormSection* sec(const orch::FormReview& r, const std::string& label) {
    for (const auto& s : r.sections)
        if (s.label == label) return &s;
    return nullptr;
}
bool sameContent(const Note& a, const Note& b) {
    return a.start == b.start && a.duration == b.duration && a.pitch == b.pitch && a.velocity == b.velocity && a.articulation == b.articulation;
}
std::vector<Note> sortedNotes(std::vector<Note> v) {
    std::sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}
const mgl::TrackStmt* planTrack(const mgl::Document& d, const std::string& name) {
    for (const auto& t : d.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
ai::ProviderCapabilities mockCaps() {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    return c;
}
ai::StructuredResponse okText(std::string t) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(t);
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}
std::string why(const orch::FormResult& r) {
    std::string s = r.error.code + " " + r.error.message;
    for (const auto& d : r.dropped) s += "\n  " + d;
    return s;
}
const Section* scoreSection(const Composition& c, const std::string& label) {
    for (const auto& s : c.sections)
        if (s.label == label) return &s;
    return nullptr;
}
// Independent oracle: transposition-invariant Jaccard of one track between two sections over the shared bars.
double oracleSimilarity(const Composition& c, const std::string& trk, const std::string& a, const std::string& b) {
    const Section* sa = scoreSection(c, a);
    const Section* sb = scoreSection(c, b);
    const int n = std::min(sa->bars, sb->bars);
    auto events = [&](const Section& s) {
        std::vector<const Note*> v;
        for (const auto& x : track(c, trk)->notes)
            if (x.start >= s.startBar * kBar && x.start < (s.startBar + n) * kBar) v.push_back(&x);
        int lo = 128;
        for (const auto* x : v) lo = std::min(lo, x->pitch);
        std::set<std::tuple<long long, long long, int>> e;
        for (const auto* x : v) {
            const Tick rel = x->start - s.startBar * kBar;
            e.insert({rel / kBar, rel % kBar, x->pitch - lo});
        }
        return e;
    };
    const auto ea = events(*sa), eb = events(*sb);
    std::size_t inter = 0;
    for (const auto& x : ea) inter += eb.count(x);
    const std::size_t uni = ea.size() + eb.size() - inter;
    return uni == 0 ? 0.0 : static_cast<double>(inter) / static_cast<double>(uni);
}
// Independent oracle: every note outside the allowed (track, tick range) regions is unchanged.
struct Region {
    std::string track;
    Tick a, b;
};
std::string outsideProblem(const Composition& before, const Composition& after, const std::vector<Region>& allowed) {
    auto inside = [&](const std::string& t, const Note& n) {
        return std::any_of(allowed.begin(), allowed.end(), [&](const Region& r) { return r.track == t && n.start >= r.a && n.start < r.b; });
    };
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        std::vector<Note> x, y;
        for (const auto& n : before.tracks[i].notes)
            if (!inside(before.tracks[i].name, n)) x.push_back(n);
        for (const auto& n : after.tracks[i].notes)
            if (!inside(after.tracks[i].name, n)) y.push_back(n);
        x = sortedNotes(x);
        y = sortedNotes(y);
        if (x.size() != y.size() || !std::equal(x.begin(), x.end(), y.begin(), sameContent)) return "notes outside the allowed region changed in " + before.tracks[i].name;
    }
    return {};
}
Region sectionRegion(const Composition& c, const std::string& trk, const std::string& label) {
    const Section* s = scoreSection(c, label);
    return {trk, s->startBar * kBar, (s->startBar + s->bars) * kBar};
}
orch::IntentConstraint formConstraint(const std::string& scheme) {
    orch::IntentConstraint ic;
    ic.id = "form_scheme";
    ic.kind = orch::ConstraintKind::Form;
    ic.value = scheme;
    return ic;
}
}  // namespace

class TestOrchForm : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void deviceNames();
    void rolesAndScheme();
    void developmentRole();
    void emptyAndUnknown();
    void formChecks();
    void noSections();
    void schemeParsing();
    void schemeConstraints();
    void requestConstraints();
    void returnExact();
    void contrastCandidates();
    void developmentCandidates();
    void climaxCandidate();
    void deterministicDistinct();
    void badRequests();
    void lockedNotesSurvive();
    void lockedRefused();
    void proposalThroughState();
    void providerCommentary();
};

void TestOrchForm::roleProfile() {
    const auto* p = orch::findRoleProfile("form_specialist");
    QVERIFY(p && p->proposesChanges);
}

void TestOrchForm::deviceNames() {
    for (auto d : {orch::FormDevice::Return, orch::FormDevice::Contrast, orch::FormDevice::Development, orch::FormDevice::Climax})
        QCOMPARE(*orch::formDeviceFromName(orch::formDeviceName(d)), d);
    QCOMPARE(orch::formDeviceName(orch::FormDevice::Development), std::string("development"));
    QVERIFY(!orch::formDeviceFromName("coda").has_value());
}

void TestOrchForm::rolesAndScheme() {
    auto p = projectFrom(hand(0.3, 0.6, 0.5));
    place(p, "LD", 0, kTheme);
    place(p, "LD", 2, kOther);
    place(p, "LD", 4, kTheme);
    for (int b = 0; b < 6; ++b) put(p, "DR", b * kBar, 36);  // identical drums everywhere: ignored
    const auto r = orch::analyseForm(snap(p));
    QVERIFY2(r.error.empty(), r.error.c_str());
    QCOMPARE(r.sections.size(), std::size_t(3));
    QCOMPARE(sec(r, "A")->role, std::string("theme"));
    QCOMPARE(sec(r, "B")->role, std::string("contrast"));
    QCOMPARE(sec(r, "A2")->role, std::string("return"));
    QCOMPARE(sec(r, "A2")->reference, std::string("A"));
    QVERIFY(sec(r, "A2")->exactReturn);
    QCOMPARE(r.scheme, std::string("A B A"));
    QCOMPARE(sec(r, "B")->bar, 3);
    QCOMPARE(r.climax, std::string("B"));
    const double oracle = oracleSimilarity(p.score, "LD", "A", "B");
    QVERIFY(std::abs(sec(r, "B")->similarities.at("A") - oracle) < 1e-4);  // reported to 4 decimals
    QVERIFY(oracle <= orch::kContrastMax);
    QVERIFY(std::abs(*orch::formSectionSimilarity(p.score, "A", "A2") - 1.0) < 1e-9);
    QVERIFY(!find(r, "form.no_return") && !find(r, "form.no_contrast"));
}

void TestOrchForm::developmentRole() {
    auto p = projectFrom(hand(0.3, 0.6, 0.5));
    place(p, "LD", 0, kTheme);
    Pat dev = kTheme;
    std::get<1>(dev[3]) = 69;  // two changed notes
    std::get<1>(dev[6]) = 60;
    place(p, "LD", 2, dev, 2);  // transposed up a tone
    place(p, "LD", 4, kTheme, 5);  // transposed exact copy
    const auto r = orch::analyseForm(snap(p));
    const auto* b = sec(r, "B");
    QCOMPARE(b->role, std::string("development"));
    QCOMPARE(b->reference, std::string("A"));
    const double oracle = oracleSimilarity(p.score, "LD", "A", "B");
    QVERIFY(std::abs(b->similarities.at("A") - oracle) < 1e-4);
    QVERIFY(oracle > orch::kContrastMax && oracle < orch::kReturnMin);
    QCOMPARE(sec(r, "A2")->role, std::string("return"));
    QVERIFY(!sec(r, "A2")->exactReturn);  // transposed
    QCOMPARE(r.scheme, std::string("A A' A"));
}

void TestOrchForm::emptyAndUnknown() {
    auto p = projectFrom(hand(0.3, 0.6, 0.5));
    place(p, "LD", 0, kTheme);
    for (int b = 2; b < 4; ++b) put(p, "DR", b * kBar, 36);  // drums only in B
    place(p, "LD", 4, kTheme);
    const auto r = orch::analyseForm(snap(p));
    QCOMPARE(sec(r, "B")->role, std::string("empty"));
    QCOMPARE(sec(r, "B")->letter, std::string("-"));
    QCOMPARE(sec(r, "A2")->role, std::string("return"));
    QVERIFY(!orch::formSectionSimilarity(p.score, "A", "B").has_value());
    QVERIFY(!orch::formSectionSimilarity(p.score, "A", "Z").has_value());
}

void TestOrchForm::formChecks() {
    {  // three unrelated sections: no return
        auto p = projectFrom(hand(0.3, 0.5, 0.7));
        place(p, "LD", 0, offsetPat(0, {60, 64, 67, 72}));
        place(p, "LD", 2, offsetPat(48, {62, 65, 69, 74}));
        place(p, "LD", 4, offsetPat(24, {64, 67, 71, 76}));
        const auto r = orch::analyseForm(snap(p));
        const auto* f = find(r, "form.no_return");
        QVERIFY2(f, r.summary.c_str());
        QCOMPARE(f->severity, orch::FindingSeverity::Warning);
        QVERIFY(!find(r, "form.no_contrast"));
        QVERIFY(!find(r, "form.early_climax"));
    }
    {  // all returns: no contrast; equal energies: no climax
        auto p = projectFrom(hand(0.5, 0.5, 0.5));
        for (int s = 0; s < 3; ++s) place(p, "LD", 2 * s, kTheme);
        const auto r = orch::analyseForm(snap(p));
        QVERIFY(find(r, "form.no_contrast"));
        const auto* f = find(r, "form.no_climax");
        QVERIFY(f && f->severity == orch::FindingSeverity::Info);
        QVERIFY(r.climax.empty());
    }
    {  // the first section is the highest: early climax
        auto p = projectFrom(hand(0.9, 0.3, 0.5));
        place(p, "LD", 0, kTheme);
        place(p, "LD", 2, kOther);
        place(p, "LD", 4, kTheme);
        const auto r = orch::analyseForm(snap(p));
        const auto* f = find(r, "form.early_climax");
        QVERIFY(f && f->bar == 1 && f->section == "A");
    }
}

void TestOrchForm::noSections() {
    mgl::Project p;
    const auto r = orch::analyseForm(snap(p));
    QCOMPARE(r.error, std::string("orch.form.no_sections"));
}

void TestOrchForm::schemeParsing() {
    const std::vector<std::string> secs = {"S1", "S2", "S3", "S4", "S5"};
    std::string err;
    const auto a = orch::formConstraintsFromScheme("A B A' C A", secs, &err);
    QVERIFY2(err.empty(), err.c_str());
    const auto b = orch::formConstraintsFromScheme("ABA'CA", secs, &err);
    QVERIFY(err.empty());
    QCOMPARE(a.size(), b.size());
    // S2 contrast S1; S3 development S1; S4 contrast S1, S2; S5 return S1
    QCOMPARE(a.size(), std::size_t(5));
    for (std::size_t i = 0; i < a.size(); ++i) {
        QCOMPARE(a[i].kind, b[i].kind);
        QCOMPARE(a[i].section, b[i].section);
        QCOMPARE(a[i].reference, b[i].reference);
        QCOMPARE(a[i].origin, std::string("scheme"));
    }
    QCOMPARE(a[1].kind, orch::FormConstraintKind::Development);
    QCOMPARE(a[1].section, std::string("S3"));
    QCOMPARE(a[4].kind, orch::FormConstraintKind::Return);
    QCOMPARE(a[4].section, std::string("S5"));
    QCOMPARE(a[4].reference, std::string("S1"));
    QVERIFY(orch::formConstraintsFromScheme("A B", secs, &err).empty());
    QVERIFY(!err.empty());
    err.clear();
    QVERIFY(orch::formConstraintsFromScheme("A 1 B C D", secs, &err).empty());
    QVERIFY(!err.empty());
    err.clear();
    QVERIFY(orch::formConstraintsFromScheme("A' B A C D", secs, &err).empty());  // a primed first occurrence
    QVERIFY(!err.empty());
}

void TestOrchForm::schemeConstraints() {
    auto p = projectFrom(hand(0.3, 0.6, 0.5));
    place(p, "LD", 0, kTheme);
    place(p, "LD", 2, kOther);
    place(p, "LD", 4, offsetPat(48, {62, 65, 69, 74}));  // new material where the scheme wants a return
    const auto r = orch::analyseForm(snap(p, {formConstraint("A B A")}));
    QCOMPARE(r.constraints.size(), std::size_t(2));
    const auto* ret = &r.constraints[1];
    QCOMPARE(ret->kind, orch::FormConstraintKind::Return);
    QCOMPARE(ret->status, std::string("violated"));
    const auto* f = find(r, "form.constraint");
    QVERIFY(f && f->bar == 5 && f->section == "A2");
    QCOMPARE(r.constraints[0].status, std::string("met"));  // B contrasts A
    auto q = projectFrom(hand(0.3, 0.6, 0.5));
    place(q, "LD", 0, kTheme);
    place(q, "LD", 2, kOther);
    place(q, "LD", 4, kTheme);
    const auto r2 = orch::analyseForm(snap(q, {formConstraint("A B A")}));
    QCOMPARE(r2.constraints[1].status, std::string("met"));
    QVERIFY(!find(r2, "form.constraint"));
    const auto r3 = orch::analyseForm(snap(q, {formConstraint("A B")}));
    QVERIFY(r3.constraints.empty());
    QVERIFY(find(r3, "form.constraint_unknown"));
}

void TestOrchForm::requestConstraints() {
    auto p = projectFrom(hand(0.3, 0.6, 0.5));
    place(p, "LD", 0, kTheme);
    place(p, "LD", 2, kOther);
    place(p, "LD", 4, kTheme);
    orch::FormOptions o;
    orch::FormConstraint c1;
    c1.kind = orch::FormConstraintKind::Contrast;
    c1.section = "A2";
    c1.reference = "A";
    orch::FormConstraint c2;
    c2.kind = orch::FormConstraintKind::Climax;
    c2.section = "B";
    orch::FormConstraint c3;
    c3.kind = orch::FormConstraintKind::Return;
    c3.section = "Z";
    c3.reference = "A";
    o.constraints = {c1, c2, c3};
    const auto r = orch::analyseForm(snap(p), o);
    QCOMPARE(r.constraints.size(), std::size_t(3));
    QCOMPARE(r.constraints[0].status, std::string("violated"));
    QCOMPARE(r.constraints[1].status, std::string("met"));
    QCOMPARE(r.constraints[2].status, std::string("unknown"));
    QCOMPARE(r.constraints[2].origin, std::string("request"));
    QVERIFY(find(r, "form.constraint_unknown"));
}

void TestOrchForm::returnExact() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    orch::FormRequest req;
    req.device = "return";
    req.section = "A2";
    req.reference = "A";
    req.track = "LEAD";
    const auto res = orch::proposeForm(*s, req);
    QVERIFY2(res.ok() && res.candidates.size() == 1, why(res).c_str());
    const auto& cand = res.candidates.front();
    QCOMPARE(cand.kind, orch::ChangeKind::PlanRevision);
    QVERIFY(cand.plan.has_value());
    QVERIFY(cand.confirmed);
    QVERIFY(std::abs(cand.similarity - 1.0) < 1e-9);
    auto staged = st->stage(orch::formProposal(*s, cand));
    QVERIFY2(staged.ok(), (staged.error.code + " " + staged.error.message).c_str());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& after = c.snapshot->project.score;
    QVERIFY(std::abs(oracleSimilarity(after, "LEAD", "A", "A2") - 1.0) < 1e-9);
    // exact pitches, onsets and durations
    std::vector<std::tuple<Tick, int, Tick>> ea, eb;
    for (const auto& n : track(after, "LEAD")->notes) {
        if (n.start < 6 * kBar) ea.push_back({n.start, n.pitch, n.duration});
        else if (n.start >= 12 * kBar && n.start < 18 * kBar) eb.push_back({n.start - 12 * kBar, n.pitch, n.duration});
    }
    std::sort(ea.begin(), ea.end());
    std::sort(eb.begin(), eb.end());
    QVERIFY(!ea.empty() && ea == eb);
    // the reference pitches and rhythm are the planned material (only velocities may change)
    std::vector<std::tuple<Tick, int, Tick>> orig;
    for (const auto& n : track(s->project.score, "LEAD")->notes)
        if (n.start < 6 * kBar) orig.push_back({n.start, n.pitch, n.duration});
    std::sort(orig.begin(), orig.end());
    QVERIFY(orig == ea);
    const auto problem = outsideProblem(s->project.score, after, {sectionRegion(after, "LEAD", "A"), sectionRegion(after, "LEAD", "A2")});
    QVERIFY2(problem.empty(), problem.c_str());
}

void TestOrchForm::contrastCandidates() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    orch::FormRequest req;
    req.device = "contrast";
    req.section = "B";
    req.reference = "A";
    req.track = "LEAD";
    req.candidates = 3;
    const auto res = orch::proposeForm(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    for (const auto& cand : res.candidates) {
        QVERIFY(cand.confirmed);
        QVERIFY(cand.strategy != "contour_arch");
        mgl::Project copy = s->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        const double sim = oracleSimilarity(copy.score, "LEAD", "A", "B");
        QVERIFY(sim <= orch::kContrastMax + 1e-9);
        QVERIFY(std::abs(sim - cand.similarity) < 1e-4);
        const auto problem = outsideProblem(s->project.score, copy.score, {sectionRegion(copy.score, "LEAD", "B")});
        QVERIFY2(problem.empty(), (cand.strategy + ": " + problem).c_str());
        QCOMPARE(*planTrack(copy.plan, "LEAD")->engine, std::string("contour_arch"));
    }
}

void TestOrchForm::developmentCandidates() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    orch::FormRequest req;
    req.device = "development";
    req.section = "C";
    req.reference = "A";
    req.track = "LEAD";
    req.candidates = 2;
    const auto res = orch::proposeForm(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    for (const auto& cand : res.candidates) {
        QVERIFY(cand.strategy.rfind("af_", 0) == 0);
        QVERIFY(cand.internalReturn);
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        // oracle: some bar of C recurs exactly later in C
        std::map<int, std::set<std::pair<Tick, int>>> bars;
        for (const auto& n : track(copy.score, "LEAD")->notes)
            if (n.start >= 18 * kBar && n.start < 24 * kBar) bars[static_cast<int>(n.start / kBar)].insert({n.start % kBar, n.pitch});
        bool recur = false;
        for (auto i = bars.begin(); i != bars.end(); ++i)
            for (auto j = std::next(i); j != bars.end(); ++j) recur = recur || (!i->second.empty() && i->second == j->second);
        QVERIFY(recur);
        QVERIFY(oracleSimilarity(copy.score, "LEAD", "A", "C") < orch::kReturnMin);
        QVERIFY(outsideProblem(s->project.score, copy.score, {sectionRegion(copy.score, "LEAD", "C")}).empty());
    }
}

void TestOrchForm::climaxCandidate() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    orch::FormRequest req;
    req.device = "climax";
    req.section = "B";
    const auto res = orch::proposeForm(*s, req);
    QVERIFY2(res.ok() && res.candidates.size() == 1, why(res).c_str());
    const auto& cand = res.candidates.front();
    QCOMPARE(cand.kind, orch::ChangeKind::PlanRevision);
    double maxOther = 0, target = 0;
    for (const auto& sec : cand.plan->sections) {
        if (sec.name == "B") target = *sec.energy;
        else maxOther = std::max(maxOther, *sec.energy);
    }
    QVERIFY(target > maxOther);
    QVERIFY(std::abs(target - 0.8) < 1e-9);  // max(others) 0.7 + 0.1
    auto staged = st->stage(orch::formProposal(*s, cand));
    QVERIFY(staged.ok());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    QCOMPARE(orch::analyseForm(*c.snapshot).climax, std::string("B"));
    // unchanged sections keep every note
    std::vector<Region> allowed;
    for (const auto* t : {"LEAD", "BASS", "DRUMS"}) allowed.push_back(sectionRegion(c.snapshot->project.score, t, "B"));
    QVERIFY(outsideProblem(s->project.score, c.snapshot->project.score, allowed).empty());
}

void TestOrchForm::deterministicDistinct() {
    auto st = makeState(projectFrom(kFixture));
    orch::FormRequest req;
    req.device = "contrast";
    req.section = "B";
    req.reference = "A";
    req.track = "LEAD";
    req.candidates = 3;
    const auto a = orch::proposeForm(*st->current(), req);
    const auto b = orch::proposeForm(*st->current(), req);
    QVERIFY2(a.ok() && a.candidates.size() >= 2, why(a).c_str());
    QCOMPARE(a.candidates.size(), b.candidates.size());
    for (std::size_t i = 0; i < a.candidates.size(); ++i) {
        QCOMPARE(a.candidates[i].id, b.candidates[i].id);
        QCOMPARE(mgl::transactionToJson(a.candidates[i].transaction).dump(), mgl::transactionToJson(b.candidates[i].transaction).dump());
    }
    std::set<std::string> ids;
    for (const auto& c : a.candidates) ids.insert(c.strategy + std::to_string(c.seed));
    QCOMPARE(ids.size(), a.candidates.size());
}

void TestOrchForm::badRequests() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    auto code = [&](orch::FormRequest r) { return orch::proposeForm(*s, r).error.code; };
    orch::FormRequest ok;
    ok.device = "contrast";
    ok.section = "B";
    ok.reference = "A";
    ok.track = "LEAD";
    auto r = ok;
    r.device = "coda";
    QCOMPARE(code(r), std::string("orch.form.bad_request"));
    r = ok;
    r.section = "Z";
    QCOMPARE(code(r), std::string("orch.form.bad_request"));
    r = ok;
    r.reference = "Z";
    QCOMPARE(code(r), std::string("orch.form.bad_request"));
    r = ok;
    r.reference = "B";
    QCOMPARE(code(r), std::string("orch.form.bad_request"));
    r = ok;
    r.track = "NOPE";
    QCOMPARE(code(r), std::string("orch.form.bad_request"));
    r = ok;
    r.candidates = 0;
    QCOMPARE(code(r), std::string("orch.form.bad_request"));
    r.candidates = 9;
    QCOMPARE(code(r), std::string("orch.form.bad_request"));
    r = ok;
    r.device = "development";
    r.strategies = {"contour_wave"};  // not an algorithmic-form strategy
    QCOMPARE(code(r), std::string("orch.form.bad_request"));
    r = ok;
    r.device = "return";
    r.track = "DRUMS";  // drums: no pitched return
    QCOMPARE(code(r), std::string("orch.form.bad_request"));
    r = ok;
    r.device = "climax";
    r.section = "Z";
    QCOMPARE(code(r), std::string("orch.form.bad_request"));
    auto over = makeState(projectFrom(
        "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS\nSECTION B 2 BARS\nHARMONY { C | G }\n"
        "TRACK LEAD { ENGINE contour_arch; ROLE lead; IN B { ENGINE contour_wave } }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad; SECTIONS A }\n"));
    QCOMPARE(orch::proposeForm(*over->current(), ok).error.code, std::string("orch.form.bad_request"));  // override engine
    auto pad = ok;
    pad.track = "PAD";  // does not play in B
    QCOMPARE(orch::proposeForm(*over->current(), pad).error.code, std::string("orch.form.bad_request"));
    // a polyphonic reference cannot become a theme
    auto poly = projectFrom(
        "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS\nSECTION B 2 BARS\nHARMONY { C | G }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad }\n");
    auto ps = makeState(poly);
    orch::FormRequest pr;
    pr.device = "return";
    pr.section = "B";
    pr.reference = "A";
    pr.track = "PAD";
    QCOMPARE(orch::proposeForm(*ps->current(), pr).error.code, std::string("orch.form.bad_request"));
}

void TestOrchForm::lockedNotesSurvive() {
    for (const char* device : {"contrast", "return"}) {
        auto st = makeState(projectFrom(kFixture));
        const auto& c0 = st->current()->project.score;
        StableId id = 0;
        for (const auto& n : track(c0, "LEAD")->notes)
            if (n.start >= 18 * kBar && id == 0) id = n.id;  // a note in C
        QVERIFY(id != 0);
        orch::LockEdit e;
        e.target = orch::LockTarget::Note;
        e.noteId = id;
        approveLock(*st, e);
        const auto s = st->current();
        std::vector<Note> locked;
        for (const auto& n : track(s->project.score, "LEAD")->notes)
            if (n.locked) locked.push_back(n);
        QCOMPARE(locked.size(), std::size_t(1));
        orch::FormRequest req;
        req.device = device;
        req.section = std::string(device) == "return" ? "A2" : "B";
        req.reference = "A";
        req.track = "LEAD";
        req.candidates = std::string(device) == "return" ? 1 : 2;
        const auto res = orch::proposeForm(*s, req);
        QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
        auto staged = st->stage(orch::formProposal(*s, res.candidates.front()));
        QVERIFY2(staged.ok(), staged.error.message.c_str());
        auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
        QVERIFY(c.ok());
        const auto& after = track(c.snapshot->project.score, "LEAD")->notes;
        for (const auto& n : locked) QVERIFY(std::find(after.begin(), after.end(), n) != after.end());
        QVERIFY(orch::lockViolations(s->project.score, c.snapshot->project.score).empty());
    }
}

void TestOrchForm::lockedRefused() {
    for (const auto target : {orch::LockTarget::Track, orch::LockTarget::Section}) {
        auto st = makeState(projectFrom(kFixture));
        orch::LockEdit e;
        e.target = target;
        e.name = target == orch::LockTarget::Track ? "LEAD" : "B";
        approveLock(*st, e);
        orch::FormRequest req;
        req.device = "contrast";
        req.section = "B";
        req.reference = "A";
        req.track = "LEAD";
        const auto r = orch::proposeForm(*st->current(), req);
        QCOMPARE(r.error.code, std::string("orch.form.locked"));
        QVERIFY(r.candidates.empty());
        if (target == orch::LockTarget::Section) {
            orch::FormRequest cl;
            cl.device = "climax";
            cl.section = "B";
            QCOMPARE(orch::proposeForm(*st->current(), cl).error.code, std::string("orch.form.locked"));
        }
    }
}

void TestOrchForm::proposalThroughState() {
    auto st = makeState(projectFrom(kFixture));
    const auto before = st->current();
    orch::FormRequest req;
    req.device = "contrast";
    req.section = "B";
    req.reference = "A";
    req.track = "LEAD";
    req.candidates = 1;
    const auto res = orch::proposeForm(*before, req);
    QVERIFY2(res.ok(), why(res).c_str());
    const auto prop = orch::formProposal(*before, res.candidates.front());
    QCOMPARE(prop.author, std::string("form_specialist"));
    QCOMPARE(prop.kind, orch::ChangeKind::Transaction);
    QVERIFY(!prop.rationale.empty());
    auto s = st->stage(prop);
    QVERIFY(s.ok());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    mgl::Project copy = before->project;
    QVERIFY(mgl::applyTransaction(copy, res.candidates.front().transaction).ok);
    const auto a = sortedNotes(track(copy.score, "LEAD")->notes), b = sortedNotes(track(c.snapshot->project.score, "LEAD")->notes);
    QCOMPARE(a.size(), b.size());
    QVERIFY(std::equal(a.begin(), a.end(), b.begin(), sameContent));
}

void TestOrchForm::providerCommentary() {
    auto st = makeState(projectFrom(kFixture));
    const auto offline = orch::analyseForm(*st->current());
    QVERIFY(offline.error.empty());
    {
        ai::ScriptedModelProvider mock("scripted-form", mockCaps(), {okText(R"({"commentary":"Section A2 could restate A to close the arc."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseForm(*st->current(), {}, ctx);
        QCOMPARE(r.commentary, std::string("Section A2 could restate A to close the arc."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.findings.size(), offline.findings.size());
    }
    {
        ai::ScriptedModelProvider mock("scripted-form", mockCaps(), {okText("not json")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseForm(*st->current(), {}, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
    }
    QCOMPARE(orch::formReviewToJson(offline).dump(), orch::formReviewToJson(orch::analyseForm(*st->current())).dump());
}

MG_QTEST_GUILESS_MAIN(test_orch_form, TestOrchForm)
#include "test_orch_form.moc"
