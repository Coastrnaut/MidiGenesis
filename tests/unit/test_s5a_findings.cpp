// MG-3283: the host's check of an S5a critic reply (orchestration/s5a_findings.h). Planted findings only; no model, no network.
#include "mg_test_main.h"
#include <QtTest>

#include <string>

#include "midigenesis/orchestration/s5a_findings.h"

using namespace mg;
using namespace mg::orch;

namespace {

const std::vector<CriticFact> kSent = {{"F1", "length 180 s, band 150-240", false}, {"F2", "bars 1-8 repeat", true}};

S5aFindingsCheck check(const char* text) {
    auto j = Json::parse(text);
    if (!j.ok()) qFatal("planted reply does not parse: %s", text);
    return checkS5aFindings(j.value(), kSent);
}

// One finding citing F1 whose problem text is `problem` (moc reads this file: plain string literals here).
std::string withProblem(const char* problem) {
    return std::string("{\"findings\":[{\"facts\":[\"F1\"],\"problem\":\"") + problem + "\",\"change\":\"x\",\"uncertainty\":\"low\"}]}";
}

std::vector<std::string> reasons(const S5aFindingsCheck& c, int i) { return c.checks.at(static_cast<std::size_t>(i)).reasons; }

}  // namespace

class TestS5aFindings : public QObject {
    Q_OBJECT
private slots:
    // US2 and SC-001: one finding of each kind; exactly one accepted, four rejected with exactly their reasons.
    void plantedFindings() {
        const auto c = check(
            R"({"findings":[)"
            R"({"facts":["F1"],"bar":3,"problem":"the chorus arrives late","change":"move it forward","uncertainty":"medium"},)"
            R"({"facts":["F1"],"problem":"too long","change":"cut a verse","uncertainty":"high"},)"
            R"({"facts":["F99"],"bar":2,"problem":"x","change":"y","confidence":0.4},)"
            R"({"facts":[],"note":"C5","problem":"x","change":"y","uncertainty":"low"},)"
            R"({"facts":["F2"],"problem":"bars 1-8 repeat","change":"vary bar 5"}]})");
        QVERIFY(c.present);
        QCOMPARE(c.accepted, 1);
        QCOMPARE(int(c.checks.size()), 5);
        QVERIFY(c.checks[0].accepted);
        QCOMPARE(reasons(c, 1), std::vector<std::string>{"no bar or note"});
        QCOMPARE(reasons(c, 2), std::vector<std::string>{"unknown fact F99"});
        QCOMPARE(reasons(c, 3), std::vector<std::string>{"no fact"});
        QCOMPARE(reasons(c, 4), std::vector<std::string>{"no uncertainty"});
        const Json r = c.rejectedJson();
        QCOMPARE(r.asArray().size(), std::size_t(4));
        QCOMPARE(r.asArray()[0]["index"].asInt(), std::int64_t(1));
        QCOMPARE(r.asArray()[0]["reasons"].asArray()[0].asString(), std::string("no bar or note"));
    }

    // A reply exactly in the frozen S5a form (facts, problem, change) names no place and no uncertainty: rejected.
    void frozenFormIsNotAdvice() {
        const auto c = check(R"({"findings":[{"facts":["F2"],"problem":"too short","change":"add a bridge"}]})");
        QCOMPARE(c.accepted, 0);
        QCOMPARE(reasons(c, 0), (std::vector<std::string>{"no bar or note", "no uncertainty"}));
    }

    // Several rules fail at once: every reason, in the fixed order; one known and one unknown id still fails.
    void severalReasonsInOrder() {
        const auto c = check(R"({"findings":[{"facts":["F1","F7",3],"problem":"crowbar 4 is loud","change":"x","confidence":1.5},"just text"]})");
        QCOMPARE(reasons(c, 0), (std::vector<std::string>{"no bar or note", "unknown fact F7", "unknown fact 3", "no uncertainty"}));
        QCOMPARE(reasons(c, 1), std::vector<std::string>{"not an object"});
        QCOMPARE(c.accepted, 0);
    }

    // The bar may be in the text ("bar 12", "Bars 3", "bar12"), but bar 0 or a bare word is no place.
    void barInText() {
        for (const char* t : {"bar 12 is empty", "Bars 3-4 clash", "at bar12"}) {
            QVERIFY2(checkS5aFindings(Json::parse(withProblem(t)).value(), kSent).accepted == 1, t);
        }
        for (const char* t : {"bar 0 is empty", "the bar is empty", "a crowbar 5"}) {
            QVERIFY2(checkS5aFindings(Json::parse(withProblem(t)).value(), kSent).accepted == 0, t);
        }
    }

    // Edge cases: no findings array, an empty one, a reply that is not an object.
    void noFindings() {
        QVERIFY(!check(R"({"other":1})").present);
        const auto empty = check(R"({"findings":[]})");
        QVERIFY(empty.present);
        QCOMPARE(empty.accepted, 0);
        QVERIFY(empty.checks.empty());
        QVERIFY(!checkS5aFindings(Json::array(), kSent).present);
    }
};

MG_QTEST_GUILESS_MAIN(test_s5a_findings, TestS5aFindings)
#include "test_s5a_findings.moc"
