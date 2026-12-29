// MG-203 lead composer: long-form plans, energy shapes, explicit intent constraints and checker, brief errors,
// optional provider (offline and scripted mock only; no network) and delivery through the MG-202 state.
// Durations are checked against an independent oracle (seconds = bars x quarters-per-bar x 60 / tempo) and the
// compiled score of record.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/theory/theory.h"

using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

namespace {
orch::CompositionBrief trance5() {
    orch::CompositionBrief b;
    b.genre = "progressive_trance";
    b.mood = "dark";
    b.tempo = 128;
    b.key = KeySignature{2, "minor"};
    b.meter = std::make_pair(4, 4);
    b.durationSeconds = 300;
    b.title = "Night Drive Study";
    return b;
}
orch::LeadPlan planOk(const orch::CompositionBrief& b, const orch::RoleContext& ctx = {}) {
    auto r = orch::planComposition(b, ctx);
    if (!r.ok()) qFatal("planComposition: %s %s", r.error.code.c_str(), r.error.message.c_str());
    return *r.plan;
}
std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
double secondsOf(const orch::LeadPlan& p) {  // independent oracle
    const double quartersPerBar = p.meterNumerator * 4.0 / p.meterDenominator;
    return p.totalBars * quartersPerBar * 60.0 / p.tempo;
}
bool withinTolerance(const orch::LeadPlan& p, double target) {
    const double group = 4 * (p.meterNumerator * 4.0 / p.meterDenominator) * 60.0 / p.tempo;
    return std::abs(secondsOf(p) - target) <= std::max(0.05 * target, group) + 1e-9;
}
const orch::IntentConstraint* find(const std::vector<orch::IntentConstraint>& cs, const std::string& id) {
    for (const auto& c : cs)
        if (c.id == id) return &c;
    return nullptr;
}
const orch::ConstraintCheck* findCheck(const std::vector<orch::ConstraintCheck>& cs, const std::string& id) {
    for (const auto& c : cs)
        if (c.id == id) return &c;
    return nullptr;
}
std::vector<orch::IntentConstraint> all(const orch::LeadPlan& p) {
    auto v = p.userConstraints;
    v.insert(v.end(), p.leadConstraints.begin(), p.leadConstraints.end());
    return v;
}
ai::StructuredResponse okText(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    r.model = "scripted";
    return r;
}
ai::ProviderCapabilities mockCaps() {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    c.requiresConsent = false;
    c.requiresCredential = false;
    return c;
}
const char* kSuggestion = R"({"form":[{"type":"intro","weight":1},{"type":"verse","weight":2},{"type":"chorus","weight":2},
 {"type":"breakdown","weight":1},{"type":"chorus","weight":2},{"type":"outro","weight":1}],"energy_shape":"wave",
 "narrative":["Opens in shadow.","First idea in the low register.","Full statement of the hook.","Strips back to pads.",
 "Hook returns with the whole band.","Fades on the tonic."]})";
}  // namespace

class TestOrchLeadComposer : public QObject {
    Q_OBJECT
private slots:
    void roleProfiles();
    void durationsCompile();
    void twentyMinutesHasReturns();
    void energyShapes();
    void climaxPlacement();
    void deterministic();
    void explicitFieldsBecomeHardUserConstraints();
    void defaultsBecomeSoftLeadConstraints();
    void checkerSatisfied();
    void checkerDetectsViolation();
    void moodRecorded();
    void conflictNoted();
    void textBriefCompiledLocally();
    void stagedThroughState();
    void briefErrors();
    void offlineNoCalls();
    void mockSuggestionUsed();
    void mockInvalidFallsBack();
    void requestMinimized();
    void minimizationGuard();
    void budgetExhausted();
    void harmonyTemplatesByRole();
    void ensembleProfileMinusExclusions();
};

void TestOrchLeadComposer::roleProfiles() {
    const auto& ps = orch::builtinRoleProfiles();
    QVERIFY(ps.size() >= 3);
    std::set<std::string> ids;
    for (const auto& p : ps) {
        QVERIFY(orch::isValidAuthor(p.id) && p.id != "user");
        QVERIFY(!p.title.empty() && !p.responsibilities.empty() && !p.outputs.empty());
        QVERIFY(ids.insert(p.id).second);
    }
    QVERIFY(orch::findRoleProfile("lead_composer") && orch::findRoleProfile("lead_composer")->proposesChanges);
    QVERIFY(orch::findRoleProfile("music_theorist"));
    QVERIFY(orch::findRoleProfile("melody_specialist"));
    QVERIFY(!orch::findRoleProfile("user"));
}

void TestOrchLeadComposer::durationsCompile() {
    for (double seconds : {30.0, 120.0, 300.0, 600.0, 1200.0}) {
        orch::CompositionBrief b;
        b.genre = "synthwave";
        b.tempo = 100;
        b.durationSeconds = seconds;
        const auto p = planOk(b);
        QVERIFY2(withinTolerance(p, seconds), (std::to_string(seconds) + " s planned " + std::to_string(secondsOf(p))).c_str());
        QCOMPARE(p.targetSeconds, seconds);
        QVERIFY(std::abs(p.plannedSeconds - secondsOf(p)) < 1e-6);
        QVERIFY(p.sections.size() <= orch::kMaxSections);
        int bar = 0;
        for (const auto& s : p.sections) {
            QCOMPARE(s.startBar, bar);
            QVERIFY(s.bars % 4 == 0 && s.bars >= 4 && s.bars <= orch::kMaxSectionBars);
            bar += s.bars;
        }
        QCOMPARE(bar, p.totalBars);
        mgl::CompileOptions o;
        o.seed = 3;
        auto c = mgl::compile(p.plan, o);
        QVERIFY2(c.ok(), describe(c.diagnostics).c_str());
        QCOMPARE(c.composition->totalBars(), p.totalBars);
    }
}

void TestOrchLeadComposer::twentyMinutesHasReturns() {
    orch::CompositionBrief b = trance5();
    b.durationSeconds = 1200;
    const auto p = planOk(b);
    const auto choruses = std::count_if(p.sections.begin(), p.sections.end(), [](const orch::PlannedSection& s) { return s.type == "chorus"; });
    QVERIFY(choruses >= 2);
    QVERIFY(withinTolerance(p, 1200));
    // narrative roles cover the arc
    std::set<std::string> roles;
    for (const auto& s : p.sections) {
        roles.insert(s.narrativeRole);
        QVERIFY(!s.narrative.empty());
    }
    for (const char* r : {"establish", "develop", "statement", "climax", "resolve"}) QVERIFY2(roles.count(r), r);
}

void TestOrchLeadComposer::energyShapes() {
    auto energies = [](const orch::LeadPlan& p) {
        std::vector<double> e;
        for (const auto& s : p.sections) e.push_back(s.energy);
        return e;
    };
    for (auto shape : {orch::EnergyShape::Arch, orch::EnergyShape::Build, orch::EnergyShape::Wave, orch::EnergyShape::Steady, orch::EnergyShape::LateClimax}) {
        orch::CompositionBrief b = trance5();
        b.mood.reset();
        b.energy = shape;
        const auto p = planOk(b);
        const auto e = energies(p);
        QVERIFY(e.size() >= 4);
        for (double x : e) QVERIFY(x >= 0.0 && x <= 1.0);
        const double mx = *std::max_element(e.begin(), e.end());
        QCOMPARE(e[p.climaxSection], mx);
        const std::string name = orch::energyShapeName(shape);
        if (shape == orch::EnergyShape::Arch || shape == orch::EnergyShape::LateClimax) {
            for (std::size_t i = 1; i <= p.climaxSection; ++i) QVERIFY2(e[i] >= e[i - 1], name.c_str());
            for (std::size_t i = p.climaxSection + 1; i < e.size(); ++i) QVERIFY2(e[i] <= e[i - 1], name.c_str());
        } else if (shape == orch::EnergyShape::Build) {
            for (std::size_t i = 1; i < e.size(); ++i) QVERIFY(e[i] >= e[i - 1]);
        } else if (shape == orch::EnergyShape::Steady) {
            QVERIFY(mx - *std::min_element(e.begin(), e.end()) <= 0.15);
        } else {  // wave: direction alternates
            for (std::size_t i = 2; i < e.size(); ++i) QVERIFY((e[i] - e[i - 1]) * (e[i - 1] - e[i - 2]) < 0);
        }
        QCOMPARE(p.energyShape, shape);
        QCOMPARE(orch::energyShapeFromName(name), std::optional<orch::EnergyShape>(shape));
    }
}

void TestOrchLeadComposer::climaxPlacement() {
    for (auto shape : {orch::EnergyShape::Arch, orch::EnergyShape::LateClimax}) {
        orch::CompositionBrief b = trance5();
        b.energy = shape;
        const auto p = planOk(b);
        const auto& c = p.sections[p.climaxSection];
        const double mid = (c.startBar + c.bars / 2.0) / p.totalBars;
        QVERIFY(mid >= (shape == orch::EnergyShape::Arch ? 0.6 : 0.75));
        QCOMPARE(c.narrativeRole, std::string("climax"));
    }
}

void TestOrchLeadComposer::deterministic() {
    orch::RoleContext ctx;
    ctx.seed = 1;
    const auto a = planOk(trance5(), ctx);
    const auto b = planOk(trance5(), ctx);
    QCOMPARE(mgl::dumpCanonical(a.plan), mgl::dumpCanonical(b.plan));
    ctx.seed = 2;
    const auto c = planOk(trance5(), ctx);
    QCOMPARE(c.sections.size(), a.sections.size());
    for (std::size_t i = 0; i < a.sections.size(); ++i) QCOMPARE(c.sections[i].bars, a.sections[i].bars);
    QCOMPARE(c.userConstraints, a.userConstraints);
    QVERIFY(mgl::dumpCanonical(c.plan) != mgl::dumpCanonical(a.plan));  // the seed hook differs
    QCOMPARE(c.plan.themes.size(), std::size_t(1));
}

void TestOrchLeadComposer::explicitFieldsBecomeHardUserConstraints() {
    orch::CompositionBrief b = trance5();
    b.form = {"intro", "verse", "chorus", "verse", "chorus", "outro"};
    b.energy = orch::EnergyShape::Build;
    b.exclude = {TrackRole::Arpeggio};
    const auto p = planOk(b);
    const std::vector<std::string> expected = {"duration", "energy_shape", "exclude_arpeggio", "form", "genre", "key", "meter", "mood", "tempo"};
    std::vector<std::string> ids;
    for (const auto& c : p.userConstraints) {
        ids.push_back(c.id);
        QVERIFY(c.hard);
        QCOMPARE(c.owner, std::string("user"));
    }
    std::sort(ids.begin(), ids.end());
    QCOMPARE(ids, expected);
    QCOMPARE(find(p.userConstraints, "tempo")->value, std::string("128"));
    QCOMPARE(find(p.userConstraints, "key")->value, std::string("D minor"));
    QCOMPARE(find(p.userConstraints, "meter")->value, std::string("4/4"));
    QCOMPARE(find(p.userConstraints, "duration")->value, std::string("300"));
    QCOMPARE(find(p.userConstraints, "form")->value, std::string("intro verse chorus verse chorus outro"));
    QCOMPARE(find(p.userConstraints, "exclude_arpeggio")->kind, orch::ConstraintKind::Exclude);
    // no lead constraint duplicates an explicit field; the requested form is followed exactly
    for (const auto& c : p.leadConstraints) QVERIFY(!find(p.userConstraints, c.id));
    QCOMPARE(p.sections.size(), std::size_t(6));
    for (const auto& t : p.plan.tracks) QVERIFY(!t.role || *t.role != "arpeggio");
}

void TestOrchLeadComposer::defaultsBecomeSoftLeadConstraints() {
    orch::CompositionBrief b;
    b.genre = "ambient";
    const auto p = planOk(b);
    QCOMPARE(p.userConstraints.size(), std::size_t(1));  // genre only
    for (const char* id : {"tempo", "key", "meter", "duration", "form", "energy_shape", "narrative"}) {
        const auto* c = find(p.leadConstraints, id);
        QVERIFY2(c, id);
        QVERIFY(!c->hard);
        QCOMPARE(c->owner, std::string("lead_composer"));
        QVERIFY(!c->rationale.empty());
        QVERIFY(c->value.size() <= orch::kMaxConstraintValueBytes);
    }
    // the ambient profile's default tempo range is honoured (60..80)
    QVERIFY(p.tempo >= 60 && p.tempo <= 80);
}

void TestOrchLeadComposer::checkerSatisfied() {
    orch::CompositionBrief b = trance5();
    b.form = {"intro", "verse", "chorus", "bridge", "chorus", "outro"};
    b.exclude = {TrackRole::Pad};
    const auto p = planOk(b);
    const auto constraints = all(p);
    const auto checks = orch::checkIntent(p.plan, constraints, p.genre);
    QCOMPARE(checks.size(), constraints.size());
    for (const auto& c : checks) {
        const auto* con = find(constraints, c.id);
        QVERIFY(con);
        QVERIFY(!c.explanation.empty());
        if (con->kind == orch::ConstraintKind::Mood || con->kind == orch::ConstraintKind::Narrative)
            QCOMPARE(c.status, orch::CheckStatus::Recorded);
        else
            QVERIFY2(c.status == orch::CheckStatus::Satisfied, (c.id + ": " + c.explanation).c_str());
    }
}

void TestOrchLeadComposer::checkerDetectsViolation() {
    orch::CompositionBrief b = trance5();
    b.form = {"intro", "verse", "chorus", "outro"};
    b.durationSeconds = 120;  // 64 bars: four sections of at most 32 bars
    b.exclude = {TrackRole::Drums};
    b.energy = orch::EnergyShape::Build;
    const auto p = planOk(b);
    auto status = [&](const mgl::Document& d, const std::string& id) { return findCheck(orch::checkIntent(d, p.userConstraints, p.genre), id)->status; };
    {
        auto d = p.plan;
        d.tempos[0].bpm = 100;
        QCOMPARE(status(d, "tempo"), orch::CheckStatus::Violated);
        QCOMPARE(status(d, "duration"), orch::CheckStatus::Violated);  // same bars, slower tempo
    }
    {
        auto d = p.plan;
        d.key->tonic = "E";
        QCOMPARE(status(d, "key"), orch::CheckStatus::Violated);
    }
    {
        auto d = p.plan;
        d.meters[0].numerator = 3;
        QCOMPARE(status(d, "meter"), orch::CheckStatus::Violated);
    }
    {
        auto d = p.plan;
        std::swap(d.sections[1].type, d.sections[2].type);
        QCOMPARE(status(d, "form"), orch::CheckStatus::Violated);
    }
    {
        auto d = p.plan;
        mgl::TrackStmt t;
        t.name = "KIT";
        t.role = "drums";
        t.engine = "drums_rock";
        d.tracks.push_back(t);
        QCOMPARE(status(d, "exclude_drums"), orch::CheckStatus::Violated);
    }
    {
        auto d = p.plan;
        d.sections[1].energy = 0.05;  // breaks the non-decreasing build
        QCOMPARE(status(d, "energy_shape"), orch::CheckStatus::Violated);
    }
    QCOMPARE(status(p.plan, "genre"), orch::CheckStatus::Satisfied);
    QCOMPARE(findCheck(orch::checkIntent(p.plan, p.userConstraints, "ambient"), "genre")->status, orch::CheckStatus::Violated);
}

void TestOrchLeadComposer::moodRecorded() {
    const auto p = planOk(trance5());
    const auto checks = orch::checkIntent(p.plan, p.userConstraints, p.genre);
    const auto* c = findCheck(checks, "mood");
    QVERIFY(c);
    QCOMPARE(c->status, orch::CheckStatus::Recorded);
    QVERIFY(c->explanation.find("dark") != std::string::npos);
    QVERIFY(!p.moodMapping.empty());
}

void TestOrchLeadComposer::conflictNoted() {
    orch::CompositionBrief b = trance5();
    b.mood = "happy";  // maps to a major default, but the explicit key is minor
    const auto p = planOk(b);
    QCOMPARE(p.key.scale, std::string("minor"));  // explicit hard value wins
    QVERIFY(std::any_of(p.notes.begin(), p.notes.end(), [](const std::string& n) { return n.find("conflict") != std::string::npos; }));
}

void TestOrchLeadComposer::textBriefCompiledLocally() {
    orch::CompositionBrief b;
    b.text = "a dark techno piece at 132 bpm in A minor, 3 minutes long";
    const auto p = planOk(b);
    QCOMPARE(p.genre, std::string("techno"));
    QCOMPARE(p.tempo, 132.0);
    QCOMPARE(p.key.tonic, 9);
    QCOMPARE(p.key.scale, std::string("minor"));
    QCOMPARE(p.mood, std::string("dark"));
    QVERIFY(withinTolerance(p, 180));
    for (const char* id : {"genre", "tempo", "key", "duration", "mood"}) QVERIFY2(find(p.userConstraints, id) && find(p.userConstraints, id)->hard, id);
}

void TestOrchLeadComposer::stagedThroughState() {
    auto parsed = mgl::parseText("MGL 1\nCOMPOSITION \"Empty\"\nTEMPO 120\nSECTION A 4 BARS\nTRACK P { ENGINE pad_voice_led; ROLE pad }\n");
    QVERIFY(parsed.ok());
    mgl::Project initial;
    initial.plan = *parsed.document;
    auto c0 = mgl::compile(initial.plan);
    QVERIFY(c0.ok());
    initial.score = *c0.composition;
    auto created = orch::CompositionState::create(initial);
    QVERIFY(created.ok());
    auto& st = *created.state;
    const auto p = planOk(trance5());
    // the user records the explicit brief constraints
    auto u = st.stage(orch::briefConstraintRequest(p, *st.current()));
    QVERIFY2(u.ok(), u.error.message.c_str());
    QVERIFY(st.approve({u.pending->id, u.pending->baseRevision, "user"}).ok());
    // the lead composer proposes its plan; nothing changes before approval
    const auto before = orch::snapshotToJson(*st.current()).dump();
    const auto req = orch::leadProposal(p, *st.current());
    QCOMPARE(req.author, std::string("lead_composer"));
    QCOMPARE(req.kind, orch::ChangeKind::PlanRevision);
    auto s = st.stage(req);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message + "\n" + describe(s.error.diagnostics)).c_str());
    QCOMPARE(orch::snapshotToJson(*st.current()).dump(), before);
    auto c = st.approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    QVERIFY(mgl::sameAst(c.snapshot->project.plan, p.plan));
    QCOMPARE(c.snapshot->constraints.size(), p.userConstraints.size() + p.leadConstraints.size());
    QCOMPARE(c.snapshot->timeline.totalBars, p.totalBars);
    // a role cannot record the user's constraints
    auto forged = orch::briefConstraintRequest(p, *st.current());
    forged.author = "lead_composer";
    QCOMPARE(st.stage(forged).error.code, std::string("orch.state.not_permitted"));
}

void TestOrchLeadComposer::briefErrors() {
    auto code = [](orch::CompositionBrief b) {
        auto r = orch::planComposition(b);
        return r.ok() ? std::string() : r.error.code;
    };
    orch::CompositionBrief b = trance5();
    { auto x = b; x.genre = "polka_metal"; QCOMPARE(code(x), std::string("orch.lead.unknown_genre")); }
    for (const char* t : {"something in the style of a famous band", "make it sound like that hit", "a cover of my favourite tune", "like the song from the radio"}) {
        auto x = b;
        x.text = t;
        QCOMPARE(code(x), std::string("orch.lead.artist_reference"));
    }
    { auto x = b; x.tempo = 10; QCOMPARE(code(x), std::string("orch.lead.bad_tempo")); }
    { auto x = b; x.tempo = 400; QCOMPARE(code(x), std::string("orch.lead.bad_tempo")); }
    { auto x = b; x.durationSeconds = 1; QCOMPARE(code(x), std::string("orch.lead.bad_duration")); }
    { auto x = b; x.durationSeconds = 1300; QCOMPARE(code(x), std::string("orch.lead.bad_duration")); }
    { auto x = b; x.meter = std::make_pair(4, 3); QCOMPARE(code(x), std::string("orch.lead.bad_meter")); }
    { auto x = b; x.key = KeySignature{2, "nonexistent_mode"}; QCOMPARE(code(x), std::string("orch.lead.bad_key")); }
    { auto x = b; x.form = {"intro", "dance"}; QCOMPARE(code(x), std::string("orch.lead.bad_form")); }
    { auto x = b; x.form = {"intro", "verse"}; x.durationSeconds = 1200; QCOMPARE(code(x), std::string("orch.lead.bad_form")); }  // > 32 bars each
    {
        auto x = b;
        x.durationSeconds = 30;
        x.form = {"intro", "verse", "chorus", "verse", "chorus", "bridge", "chorus", "outro", "intro", "verse", "chorus"};
        QCOMPARE(code(x), std::string("orch.lead.bad_form"));  // fewer than 4 bars each
    }
    {
        auto x = b;
        auto preset = gen::findPreset("progressive_trance");
        QVERIFY(preset.ok());
        for (const auto& r : preset.value().roles) x.exclude.push_back(r.role);
        QCOMPARE(code(x), std::string("orch.lead.no_roles"));
    }
}

void TestOrchLeadComposer::offlineNoCalls() {
    const auto p = planOk(trance5());
    QCOMPARE(p.provenance.source, orch::ProvenanceSource::Offline);
    QCOMPARE(p.provenance.calls, 0);
    QCOMPARE(p.provenance.label(), std::string("offline algorithmic (no model)"));
    ai::OfflineProvider off;
    orch::RoleContext ctx;
    ctx.provider = &off;
    const auto q = planOk(trance5(), ctx);
    QCOMPARE(q.provenance.source, orch::ProvenanceSource::Offline);
    QVERIFY(q.provenance.fallbackReason.find("offline") != std::string::npos);
    QCOMPARE(mgl::dumpCanonical(q.plan), mgl::dumpCanonical(p.plan));  // same offline plan
}

void TestOrchLeadComposer::mockSuggestionUsed() {
    ai::ScriptedModelProvider mock("scripted-lead", mockCaps(), {okText(kSuggestion)});
    orch::RoleContext ctx;
    ctx.provider = &mock;
    orch::CompositionBrief b = trance5();
    const auto p = planOk(b, ctx);
    QCOMPARE(mock.calls(), 1);
    QCOMPARE(p.provenance.source, orch::ProvenanceSource::Mock);
    QVERIFY(p.provenance.label().find("not a real model") != std::string::npos);
    QCOMPARE(p.provenance.provider, std::string("scripted-lead"));
    // the suggested form types are followed in order (repeated as cycles when needed) and wave energy applied
    QCOMPARE(p.sections.front().type, std::string("intro"));
    QVERIFY(std::any_of(p.sections.begin(), p.sections.end(), [](const orch::PlannedSection& s) { return s.type == "breakdown"; }));
    QCOMPARE(p.energyShape, orch::EnergyShape::Wave);
    QCOMPARE(p.sections[3].narrative, std::string("Strips back to pads."));
    // hard constraints are those of the brief, unchanged by the suggestion
    QCOMPARE(p.userConstraints, planOk(b).userConstraints);
    for (const auto& c : orch::checkIntent(p.plan, p.userConstraints, p.genre))
        if (c.status != orch::CheckStatus::Recorded) QVERIFY2(c.status == orch::CheckStatus::Satisfied, c.id.c_str());
    const Json pj = orch::provenanceToJson(p.provenance);
    QCOMPARE(pj["source"].asString(), std::string("mock"));
    QVERIFY(pj["label"].asString().find("not a real model") != std::string::npos);
}

void TestOrchLeadComposer::mockInvalidFallsBack() {
    const auto offline = planOk(trance5());
    auto expectFallback = [&](ai::StructuredResponse resp, const char* what) {
        ai::ScriptedModelProvider mock("scripted-bad", mockCaps(), {resp});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto p = planOk(trance5(), ctx);
        QVERIFY2(p.provenance.source == orch::ProvenanceSource::Offline, what);
        QVERIFY2(!p.provenance.fallbackReason.empty(), what);
        QVERIFY2(p.provenance.label().find("fallback") != std::string::npos, what);
        QCOMPARE(mgl::dumpCanonical(p.plan), mgl::dumpCanonical(offline.plan));
        QVERIFY(mock.calls() <= 1);
    };
    expectFallback(okText("not json at all"), "text");
    expectFallback(okText(R"({"form":[{"type":"dance","weight":1}]})"), "unknown type");
    expectFallback(okText(R"({"form":[{"type":"intro","weight":9}]})"), "weight range");
    expectFallback(okText(R"({"form":[{"type":"intro","weight":1}],"narrative":["a","b"]})"), "narrative count");
    expectFallback(okText(R"({"form":[{"type":"intro","weight":1}],"energy_shape":"zigzag"})"), "shape");
    expectFallback(okText(R"([1,2,3])"), "array");
    {
        ai::StructuredResponse f;
        f.failure = ai::makeFailure(ai::FailureKind::RateLimited, "http.429", "slow down", 429);
        expectFallback(f, "failure");
    }
    {  // explicit brief form wins over a valid suggestion
        ai::ScriptedModelProvider mock("scripted-lead", mockCaps(), {okText(kSuggestion)});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        orch::CompositionBrief b = trance5();
        b.form = {"intro", "chorus", "outro"};
        b.durationSeconds = 60;  // 32 bars
        b.energy = orch::EnergyShape::Arch;
        const auto p = planOk(b, ctx);
        QCOMPARE(p.sections.size(), std::size_t(3));
        QCOMPARE(p.energyShape, orch::EnergyShape::Arch);
    }
}

void TestOrchLeadComposer::requestMinimized() {
    ai::ScriptedModelProvider mock("scripted-lead", mockCaps(), {okText(kSuggestion)});
    orch::RoleContext ctx;
    ctx.provider = &mock;
    ctx.budget.maxOutputTokens = 600;
    orch::CompositionBrief b = trance5();
    b.text = std::string("dark trance for my project C:\\") + "Users\\someone\\secret_song.mid with key sk-ant-ABCDEF1234567890";
    b.genre.reset();
    const auto p = planOk(b, ctx);
    QCOMPARE(mock.calls(), 1);
    const auto& req = mock.lastRequest();
    std::string all = req.system;
    for (const auto& t : req.turns) all += "\n" + t.text;
    QVERIFY(all.find("secret_song") == std::string::npos);
    QVERIFY(all.find(std::string("Us") + "ers") == std::string::npos);
    QVERIFY(all.find("sk-ant") == std::string::npos);
    QVERIFY(all.find("my project") == std::string::npos);
    QVERIFY(req.maxTokens <= 600);
    QVERIFY(!orch::promptMinimizationViolation(req, ctx.budget).has_value());
    QVERIFY(Json::parse(req.turns.front().text).ok());  // the user turn is the symbolic brief JSON
}

void TestOrchLeadComposer::minimizationGuard() {
    orch::ProviderBudget budget;
    auto req = [](std::string text) {
        ai::StructuredRequest r;
        r.turns = {{"user", std::move(text)}};
        return r;
    };
    QVERIFY(!orch::promptMinimizationViolation(req(R"({"genre":"techno","meter":"4/4","tempo":130})"), budget));
    // personal-looking paths are assembled at run time so this source holds none (repository hygiene policy)
    const std::vector<std::string> bad = {std::string("C:\\") + "Users\\x\\a.mid", "see D:/music/x.mid", "\\\\server\\share",
                                          std::string("/home") + "/someone/x", std::string("/Us") + "ers/x/y", "file://x",
                                          "token sk-ant-1234567890abcdef", std::string("api") + "_key=123", std::string("x-api") + "-key: 1",
                                          "Authorization: Bearer abc", std::string("pass") + "word: hunter", "-----BEGIN PRIVATE KEY-----"};
    for (const auto& b : bad) QVERIFY2(orch::promptMinimizationViolation(req(b), budget).has_value(), b.c_str());
    budget.maxPromptBytes = 10;
    QVERIFY(orch::promptMinimizationViolation(req("01234567890"), budget).has_value());
}

void TestOrchLeadComposer::budgetExhausted() {
    ai::ScriptedModelProvider mock("scripted-lead", mockCaps(), {okText(kSuggestion)});
    orch::RoleContext ctx;
    ctx.provider = &mock;
    ctx.budget.maxCalls = 0;
    const auto p = planOk(trance5(), ctx);
    QCOMPARE(mock.calls(), 0);
    QCOMPARE(p.provenance.source, orch::ProvenanceSource::Offline);
    QVERIFY(p.provenance.fallbackReason.find("budget") != std::string::npos);
    // MG-832 (RP-178 F5-03): an ok answer later than the time budget is kept and marked late, never discarded
    ai::ScriptedModelProvider mock2("scripted-lead", mockCaps(), {okText(kSuggestion)});
    ctx.provider = &mock2;
    ctx.budget.maxCalls = 1;
    ctx.budget.maxMillis = -1;
    const auto q = planOk(trance5(), ctx);
    QCOMPARE(q.provenance.source, orch::ProvenanceSource::Mock);
    QVERIFY(q.provenance.fallbackReason.empty());
    QVERIFY(q.provenance.lateMillis >= 0);
}

// MG-3074: independent table of the MG-203 harmony templates (chords and cadence goal per narrative role).
namespace {
struct OracleTemplate {
    std::vector<std::string> romans;
    std::string cadence;
};
OracleTemplate oracleTemplate(const std::string& role, bool minor, bool eight) {
    using V = std::vector<std::string>;
    static const std::map<std::string, std::pair<OracleTemplate, OracleTemplate>> major4 = {
        {"establish", {{V{"I", "vi", "IV", "V"}, "half"}, {V{"i", "VI", "iv", "V"}, "half"}}},
        {"develop", {{V{"I", "IV", "vi", "V"}, "half"}, {V{"i", "iv", "VI", "V"}, "half"}}},
        {"statement", {{V{"I", "IV", "V", "I"}, "authentic"}, {V{"i", "iv", "V", "i"}, "authentic"}}},
        {"contrast", {{V{"vi", "IV", "I", "V"}, "half"}, {V{"VI", "III", "VII", "V"}, "half"}}},
        {"rise", {{V{"IV", "V", "vi", "V"}, "half"}, {V{"iv", "VI", "VII", "V"}, "half"}}},
        {"climax", {{V{"vi", "ii", "V", "I"}, "authentic"}, {V{"VI", "iv", "V", "i"}, "authentic"}}},
        {"release", {{V{"I", "vi", "IV", "I"}, "plagal"}, {V{"i", "VI", "iv", "i"}, "plagal"}}},
        {"resolve", {{V{"I", "IV", "V", "I"}, "authentic"}, {V{"i", "iv", "V", "i"}, "authentic"}}}};
    static const std::map<std::string, std::pair<OracleTemplate, OracleTemplate>> long8 = {
        {"statement", {{V{"I", "V", "vi", "IV", "ii", "IV", "V", "I"}, "authentic"}, {V{"i", "VI", "III", "VII", "iv", "VI", "V", "i"}, "authentic"}}},
        {"climax", {{V{"IV", "V", "I", "vi", "ii", "IV", "V", "I"}, "authentic"}, {V{"VI", "VII", "i", "iv", "VI", "iv", "V", "i"}, "authentic"}}}};
    if (eight) {
        auto it = long8.find(role);
        if (it != long8.end()) return minor ? it->second.second : it->second.first;
    }
    auto it = major4.find(role);
    if (it == major4.end()) return {};
    return minor ? it->second.second : it->second.first;
}
std::string upperName(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}
std::string oracleRoleOf(const std::string& type) {
    static const std::map<std::string, std::string> m = {{"intro", "establish"}, {"verse", "develop"},  {"chorus", "statement"},
                                                         {"theme", "statement"}, {"bridge", "contrast"}, {"build", "rise"},
                                                         {"breakdown", "release"}, {"climax", "climax"}, {"outro", "resolve"}};
    auto it = m.find(type);
    return it == m.end() ? std::string() : it->second;
}
const mgl::HarmonyStmt* harmonyNamed(const mgl::Document& d, const std::string& name) {
    for (const auto& h : d.harmonies)
        if (h.name == name) return &h;
    return nullptr;
}
orch::CompositionBrief allTypes(KeySignature key, double seconds) {
    orch::CompositionBrief b;
    b.genre = "progressive_trance";
    b.tempo = 128;
    b.key = key;
    b.meter = std::make_pair(4, 4);
    b.durationSeconds = seconds;
    b.form = {"intro", "verse", "chorus", "bridge", "build", "breakdown", "climax", "outro"};
    return b;
}
}  // namespace

void TestOrchLeadComposer::harmonyTemplatesByRole() {
    std::set<std::string> covered;  // "<role>/<major|minor>/<4|8>"
    for (const bool minor : {false, true}) {
        for (const double seconds : {60.0, 240.0}) {
            const auto p = planOk(allTypes(KeySignature{minor ? 9 : 0, minor ? "minor" : "major"}, seconds));
            QCOMPARE(p.sections.size(), std::size_t(8));
            for (std::size_t i = 0; i < p.sections.size(); ++i) {
                const auto& s = p.sections[i];
                const std::string want = i == p.climaxSection ? std::string("climax") : oracleRoleOf(s.type);
                QVERIFY2(s.narrativeRole == want, (s.name + ": " + s.narrativeRole + " != " + want).c_str());
                const bool eight = s.bars >= 8;
                const OracleTemplate t = oracleTemplate(s.narrativeRole, minor, eight);
                QVERIFY2(!t.romans.empty(), s.narrativeRole.c_str());
                QCOMPARE(s.cadence, t.cadence);
                const auto* h = harmonyNamed(p.plan, s.harmony);
                QVERIFY2(h, s.harmony.c_str());
                QCOMPARE(h->bars.size(), t.romans.size());
                for (std::size_t k = 0; k < t.romans.size(); ++k) {
                    QCOMPARE(h->bars[k].chords.size(), std::size_t(1));
                    QCOMPARE(h->bars[k].chords[0], t.romans[k]);
                }
                QCOMPARE(h->cadences.size(), std::size_t(1));
                QCOMPARE(h->cadences[0].type, t.cadence);
                QVERIFY(!h->cadences[0].bar.has_value());  // at the last bar of the harmony
                QVERIFY2(s.narrative.find("ending in a " + t.cadence + " cadence") != std::string::npos, s.narrative.c_str());
                covered.insert(s.narrativeRole + (minor ? "/minor/" : "/major/") + (eight ? "8" : "4"));
            }
        }
    }
    std::string seen;
    for (const auto& c : covered) seen += c + " ";
    for (const char* role : {"establish", "develop", "statement", "contrast", "rise", "climax", "release", "resolve"})
        for (const char* q : {"major", "minor"})
            QVERIFY2(covered.count(std::string(role) + "/" + q + "/4") || covered.count(std::string(role) + "/" + q + "/8"), seen.c_str());
    for (const char* q : {"major", "minor"}) {
        QVERIFY2(covered.count(std::string("statement/") + q + "/4"), seen.c_str());
        QVERIFY2(covered.count(std::string("statement/") + q + "/8"), seen.c_str());
    }

    // modal key: no cadence goal anywhere, absolute chord names instead of roman numerals
    std::set<std::string> romans;
    for (const char* role : {"establish", "develop", "statement", "contrast", "rise", "climax", "release", "resolve"})
        for (const bool m : {false, true})
            for (const bool e : {false, true})
                for (const auto& r : oracleTemplate(role, m, e).romans) romans.insert(r);
    const auto modal = planOk(allTypes(KeySignature{2, "dorian"}, 60.0));
    for (const auto& s : modal.sections) QVERIFY2(s.cadence.empty(), s.name.c_str());
    QVERIFY(!modal.plan.harmonies.empty());
    for (const auto& h : modal.plan.harmonies) {
        QVERIFY2(h.cadences.empty(), h.name.c_str());
        for (const auto& bar : h.bars)
            for (const auto& c : bar.chords) QVERIFY2(!romans.count(c), c.c_str());
    }
    // FR-002: each bar holds the name of the chord that the section's numeral means in D minor (dorian has the minor third).
    for (const auto& s : modal.sections) {
        const auto numerals = oracleTemplate(s.narrativeRole, true, s.bars >= 8).romans;
        const auto h = std::find_if(modal.plan.harmonies.begin(), modal.plan.harmonies.end(), [&](const auto& x) { return x.name == s.harmony; });
        QVERIFY2(h != modal.plan.harmonies.end() && h->bars.size() == numerals.size(), s.harmony.c_str());
        for (std::size_t b = 0; b < numerals.size(); ++b) {
            QCOMPARE(h->bars[b].chords.size(), std::size_t{1});
            const std::string& name = h->bars[b].chords.front();
            const auto named = theory::parseChordSymbol(name);
            const auto meant = theory::romanToChord(numerals[b], KeySignature{2, "minor"});
            QVERIFY2(named.ok() && meant.ok(), name.c_str());
            QCOMPARE(named.value().root, meant.value().root);
            QVERIFY2(named.value().pitchClasses() == meant.value().pitchClasses(), name.c_str());
        }
    }
}

void TestOrchLeadComposer::ensembleProfileMinusExclusions() {
    const gen::GenrePreset* preset = nullptr;
    for (const auto& g : gen::genreProfiles())
        if (g.preset.id == "progressive_trance") preset = &g.preset;
    QVERIFY(preset);
    QVERIFY(preset->roles.size() >= 3);
    auto trackRoles = [](const orch::LeadPlan& p) {
        std::vector<std::string> v;
        for (const auto& t : p.plan.tracks) v.push_back(t.role ? *t.role : std::string());
        return v;
    };
    auto omitted = [](const orch::LeadPlan& p, const std::string& role) {
        for (const auto& n : p.notes)
            if (n.rfind("track " + upperName(role), 0) == 0 && n.find(" omitted:") != std::string::npos) return true;
        return false;
    };
    auto expectedRoles = [&](const orch::LeadPlan& p, const std::vector<TrackRole>& ex) {
        std::vector<std::string> v;
        for (const auto& r : preset->roles) {
            if (std::find(ex.begin(), ex.end(), r.role) != ex.end()) continue;
            if (omitted(p, roleName(r.role))) continue;
            v.push_back(roleName(r.role));
        }
        return v;
    };
    const auto base = planOk(trance5());
    QCOMPARE(trackRoles(base), expectedRoles(base, {}));
    QCOMPARE(base.ensemble.size(), base.plan.tracks.size());
    for (std::size_t i = 0; i < base.plan.tracks.size(); ++i) QCOMPARE(base.ensemble[i], base.plan.tracks[i].name);

    // exclude two distinct roles of the profile, one listed twice
    const TrackRole first = preset->roles[0].role;
    TrackRole second = first;
    for (const auto& r : preset->roles)
        if (r.role != first) { second = r.role; break; }
    QVERIFY(second != first);
    auto b = trance5();
    b.exclude = {first, second, first};
    const auto ex = planOk(b);
    QCOMPARE(trackRoles(ex), expectedRoles(ex, {first, second}));
    for (const auto& role : trackRoles(ex)) {
        QVERIFY(role != roleName(first));
        QVERIFY(role != roleName(second));
    }
    for (const TrackRole r : {first, second}) {
        int n = 0;
        for (const auto& c : ex.userConstraints)
            if (c.id == "exclude_" + roleName(r)) {
                ++n;
                QVERIFY(c.hard);
                QCOMPARE(c.owner, std::string("user"));
                QCOMPARE(c.kind, orch::ConstraintKind::Exclude);
            }
        QCOMPARE(n, 1);
    }

    // every role excluded: refused
    auto all3 = trance5();
    for (const auto& r : preset->roles) all3.exclude.push_back(r.role);
    const auto refused = orch::planComposition(all3);
    QVERIFY(!refused.ok());
    QCOMPARE(refused.error.code, std::string("orch.lead.no_roles"));
}

MG_QTEST_GUILESS_MAIN(test_orch_lead_composer, TestOrchLeadComposer)
#include "test_orch_lead_composer.moc"
