// MG-2128 Qt-free check: the engine rule report (CTest backlog.cap_0509b.ac01_rule_labels_and_violation_rates).
// Contract: specs/2128-mg-2128-generation-engines-system-present-part-3/contracts/engine-rules.md.
// Steps: every built-in engine lists labelled rules and is rendered on its catalogue fixture input (guaranteed rules
// measured, 0 violations, checked on every non-empty render); register guarantee and drum rules; a planted note list
// with exact counts; empty and chordless renders; the three planted bad reports (unlabelled, unmeasured guaranteed rule,
// total only) are refused; fingerprints are unchanged by reporting.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/engine_rules.h"
#include "midigenesis/generators/math.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const mg::gen::RuleMeasure* find(const mg::gen::RuleReport& r, const std::string& id) {
    for (const auto& m : r.measures)
        if (m.rule.id == id) return &m;
    return nullptr;
}

void stepCatalogue() {
    const auto& reg = mg::gen::GeneratorRegistry::builtin();
    int engines = 0, rendered = 0, refused = 0;
    std::map<std::string, std::pair<std::size_t, std::size_t>> soft;  // rule -> (violations, checked) summed
    for (const auto& s : reg.list()) {
        ++engines;
        const auto in = mg::gen::catalogFixtureInput(s);
        const auto rules = mg::gen::engineRules(s, in);
        bool labelled = !rules.empty();
        for (const auto& r : rules) labelled = labelled && !r.id.empty() && r.levelSet && !r.description.empty();
        check(labelled, s.id + ": every rule has an id, a description and a level");
        check(rules.size() >= 3 && rules[0].guaranteed && rules[1].guaranteed && rules[2].guaranteed, s.id + ": span, duration, velocity guaranteed");
        auto rep = mg::gen::renderRuleReport(reg, s.id, in, mg::RandomStream(mg::gen::kCatalogFixtureSeed));
        if (!rep.ok()) {
            ++refused;
            continue;
        }
        ++rendered;
        const auto& r = rep.value();
        check(mg::gen::validateRuleReport(r).ok(), s.id + ": report validates");
        check(r.measures.size() == rules.size(), s.id + ": one measurement per listed rule");
        for (const auto& m : r.measures) {
            if (m.rule.guaranteed) {
                check(m.violations == 0, s.id + ": guaranteed rule " + m.rule.id + " has 0 violations");
                check(r.notes == 0 || m.checked == r.notes, s.id + ": guaranteed rule " + m.rule.id + " checked on every note");
            } else {
                soft[m.rule.id].first += m.violations;
                soft[m.rule.id].second += m.checked;
            }
        }
    }
    check(engines > 100 && rendered > 100, "the whole built-in catalogue is reported");
    std::printf("catalogue: %d engines, %d rendered, %d refused the fixture\n", engines, rendered, refused);
    for (const auto& [id, vc] : soft)
        std::printf("  soft %s: %zu violations of %zu checked (%.3f)\n", id.c_str(), vc.first, vc.second, vc.second ? double(vc.first) / double(vc.second) : 0.0);
}

void stepRuleList() {
    const auto& reg = mg::gen::GeneratorRegistry::builtin();
    const mg::gen::StrategyInfo* lead = nullptr;
    const mg::gen::StrategyInfo* drums = nullptr;
    const auto all = reg.list();
    for (const auto& s : all) {
        if (!lead && !s.roles.empty() && s.roles[0] == mg::TrackRole::Lead) lead = &s;
        if (!drums && !s.roles.empty() && s.roles[0] == mg::TrackRole::Drums) drums = &s;
    }
    check(lead && drums, "a lead and a drum engine exist");
    if (!lead || !drums) return;
    auto in = mg::gen::catalogFixtureInput(*lead);
    in.low = 60;
    in.high = 84;
    auto wide = mg::gen::engineRules(*lead, in);
    in.high = 66;
    auto narrow = mg::gen::engineRules(*lead, in);
    auto reg1 = [](const std::vector<mg::gen::EngineRule>& v) {
        for (const auto& r : v)
            if (r.id == "register") return &r;
        return static_cast<const mg::gen::EngineRule*>(nullptr);
    };
    check(reg1(wide) && reg1(wide)->guaranteed && reg1(wide)->level == mg::gen::RuleLevel::Hard, "wide register: hard and guaranteed");
    check(reg1(narrow) && !reg1(narrow)->guaranteed && reg1(narrow)->level == mg::gen::RuleLevel::Hard, "narrow register: hard, not guaranteed");
    const auto din = mg::gen::catalogFixtureInput(*drums);
    std::vector<std::string> ids;
    for (const auto& r : mg::gen::engineRules(*drums, din)) ids.push_back(r.id);
    check(ids == std::vector<std::string>{"span", "positive_duration", "velocity_range", "no_unison_overlap"}, "drum engine: no pitch rules");
    const auto lin = mg::gen::catalogFixtureInput(*lead);
    std::vector<std::string> lids;
    for (const auto& r : mg::gen::engineRules(*lead, lin)) lids.push_back(r.id + ":" + mg::gen::ruleLevelName(r.level));
    check(lids == std::vector<std::string>{"span:hard", "positive_duration:hard", "velocity_range:hard", "register:hard", "scale:soft",
                                           "strong_beat_chord_tone:soft", "no_unison_overlap:soft"},
          "lead engine: the seven rules in order with their levels");
}

void stepPlanted() {
    mg::gen::StrategyInfo info;
    info.id = "planted";
    info.roles = {mg::TrackRole::Lead};
    mg::gen::StrategyInput in;
    in.ctx = mg::gen::catalogFixtureContext();  // D minor
    in.role = mg::TrackRole::Lead;
    in.startBar = 0;
    in.bars = 8;
    in.low = 55;
    in.high = 84;
    // 8 notes off the strong beats (an eighth after each beat): 2 off the D minor scale (C#5 61, Eb5 63), 1 below the
    // register (D3 50, in scale)
    const std::vector<int> pitches = {62, 64, 61, 65, 63, 67, 50, 69};
    std::vector<mg::Note> notes;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        mg::Note n;
        n.start = 240 + static_cast<mg::Tick>(i) * 480;
        n.duration = 200;
        n.pitch = pitches[i];
        n.velocity = 90;
        notes.push_back(n);
    }
    const auto rep = mg::gen::measureRules(info, in, notes);
    const auto* sc = find(rep, "scale");
    const auto* rg = find(rep, "register");
    check(sc && sc->checked == 8 && sc->violations == 2 && sc->rate == 0.25, "planted: scale 2 of 8 (0.25)");
    check(rg && rg->checked == 8 && rg->violations == 1 && rg->rate == 0.125, "planted: register 1 of 8");
    for (const char* id : {"span", "positive_duration", "velocity_range", "no_unison_overlap"}) {
        const auto* m = find(rep, id);
        check(m && m->checked == 8 && m->violations == 0, std::string("planted: ") + id + " 0 of 8");
    }
    const auto* sb = find(rep, "strong_beat_chord_tone");
    check(sb && sb->checked == 0 && sb->rate == 0.0, "planted: no strong-beat notes, nothing checked");
    // an overlapping unison and a strong-beat non-chord tone (E on beat 1 under D minor)
    auto more = notes;
    mg::Note a;
    a.start = 0;
    a.duration = 480;
    a.pitch = 64;
    a.velocity = 90;
    more.push_back(a);
    mg::Note b = more[1];  // 64 at 720
    b.start = 700;
    more.push_back(b);
    const auto rep2 = mg::gen::measureRules(info, in, more);
    check(find(rep2, "no_unison_overlap")->violations == 1, "planted: one same-pitch overlap");
    check(find(rep2, "strong_beat_chord_tone")->checked == 1 && find(rep2, "strong_beat_chord_tone")->violations == 1, "planted: strong-beat E under Dm is a violation");
    std::printf("planted:\n%s", mg::gen::formatRuleReport(rep2).c_str());
    // empty render and chordless context
    const auto empty = mg::gen::measureRules(info, in, {});
    bool zeros = !empty.measures.empty();
    for (const auto& m : empty.measures) zeros = zeros && m.checked == 0 && m.violations == 0 && m.rate == 0.0;
    check(zeros && mg::gen::validateRuleReport(empty).ok(), "empty render: every rule 0 of 0");
    auto bare = in;
    bare.ctx.chords.clear();
    check(find(mg::gen::measureRules(info, bare, more), "strong_beat_chord_tone")->checked == 0, "no chords: strong-beat rule checks nothing");
    // planted bad reports
    auto unlabelled = rep;
    unlabelled.measures[4].rule.levelSet = false;
    check(mg::gen::validateRuleReport(unlabelled).error().code == "rules.unlabelled", "planted: a rule without a level is refused");
    auto unmeasured = rep;
    unmeasured.measures[0].measured = false;  // span, a guaranteed rule
    check(mg::gen::validateRuleReport(unmeasured).error().code == "rules.unmeasured", "planted: an unmeasured guaranteed rule is refused");
    mg::gen::RuleReport total;  // only a total: one pseudo-rule with the summed count and no per-rule measurement
    total.engine = "planted";
    mg::gen::RuleMeasure t;
    t.rule = {"total", "all rules", mg::gen::RuleLevel::Hard, false, false};
    t.checked = 56;
    t.violations = 3;
    t.rate = 3.0 / 56.0;
    t.measured = true;
    total.measures.push_back(t);
    check(!mg::gen::validateRuleReport(total).ok(), "planted: a total-only report is refused");
    auto badRate = rep;
    badRate.measures[4].rate = 0.5;
    check(mg::gen::validateRuleReport(badRate).error().code == "rules.bad_rate", "planted: a wrong rate is refused");
    check(mg::gen::validateRuleReport(mg::gen::RuleReport{}).error().code == "rules.no_rules", "planted: an empty report is refused");
}

void stepFingerprint() {
    const auto& reg = mg::gen::GeneratorRegistry::builtin();
    const auto s = reg.list().front();
    const auto in = mg::gen::catalogFixtureInput(s);
    const mg::RandomStream st(mg::gen::kCatalogFixtureSeed);
    auto before = reg.run(s.id, in, st);
    (void)mg::gen::renderRuleReport(reg, s.id, in, st);
    auto after = reg.run(s.id, in, st);
    check(before.ok() && after.ok() && mg::gen::catalogFingerprint(before.value()) == mg::gen::catalogFingerprint(after.value()),
          "reporting leaves the engine output unchanged");
}

}  // namespace

MG_TEST_MAIN(engine_rules_check) {
    stepRuleList();
    stepPlanted();
    stepFingerprint();
    stepCatalogue();
    if (failures) {
        std::printf("engine_rules_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("engine_rules_check: OK\n");
    return 0;
}
