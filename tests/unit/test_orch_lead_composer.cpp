// MG-203 lead composer: long-form plans, energy shapes, explicit intent constraints and checker, brief errors,
// optional provider (offline and scripted mock only; no network) and delivery through the MG-202 state.
// Durations are checked against an independent oracle (seconds = bars x quarters-per-bar x 60 / tempo) and the
// compiled score of record.
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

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
    // Moods set no musical parameters: the same brief with and without a mood yields the same tempo, key and energy.
    orch::CompositionBrief b = trance5();
    b.tempo.reset();
    b.key.reset();
    b.mood = "happy";
    const auto withMood = planOk(b);
    b.mood = "calm";
    const auto otherMood = planOk(b);
    b.mood.reset();
    const auto noMood = planOk(b);
    for (const auto* p : {&withMood, &otherMood}) {
        QCOMPARE(p->tempo, noMood.tempo);
        QCOMPARE(p->key.scale, noMood.key.scale);
        QVERIFY(std::none_of(p->notes.begin(), p->notes.end(), [](const std::string& n) { return n.find("conflict: mood") != std::string::npos; }));
    }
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
    // a time budget of zero discards even a valid answer
    ai::ScriptedModelProvider mock2("scripted-lead", mockCaps(), {okText(kSuggestion)});
    ctx.provider = &mock2;
    ctx.budget.maxCalls = 1;
    ctx.budget.maxMillis = -1;
    const auto q = planOk(trance5(), ctx);
    QCOMPARE(q.provenance.source, orch::ProvenanceSource::Offline);
    QVERIFY(q.provenance.fallbackReason.find("time") != std::string::npos);
}

QTEST_GUILESS_MAIN(TestOrchLeadComposer)
#include "test_orch_lead_composer.moc"
