// MG-4190 on the person's way: `midigenesis_ws studio theory check` of a song file reports no parallel fifths for two
// parts that cross (C4 to A4 against G4 to D4) and no unresolved leading tone for B4 B4 C5; both are listed as counted
// places; true parallel fifths are still reported (specs/4190-mg-4190-voice-findings-crossed-and-repeated). Synthetic
// songs saved as .mgproj in a temporary folder; the command line's own entry in process; offline. Planted
// (spec-handover planted-4190-cross.patch, planted-4190-held.patch or planted-4190-repeat.patch, metric_voice_findings.cpp): the
// matching slot fails.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "ws_cli.h"

using namespace mg;

namespace {

struct Out {
    int code = -1;
    std::string out, err;
    Json json() const {
        auto j = Json::parse(out);
        return j.ok() ? j.value() : Json();
    }
};

Out runWs(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

Track part(const std::string& name, Composition& c, const std::vector<int>& pitches) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    Tick at = 0;
    for (int p : pitches) {
        t.notes.push_back({c.allocateId(), at, 960, p, 90});
        at += 960;
    }
    return t;
}

std::string saved(QTemporaryDir& d, const char* name, const std::vector<std::pair<std::string, std::vector<int>>>& parts) {
    Composition c;
    c.title = name;
    c.key = {0, "major"};
    c.keyDeclared = true;
    for (const auto& [n, pitches] : parts) c.tracks.push_back(part(n, c, pitches));
    const std::string path = d.filePath(QString::fromLatin1(name) + ".mgproj").toStdString();
    return saveProject(path, c).ok() ? path : std::string();
}

Json metricOf(const Out& o) { return o.json()["result"]["families"]["metric"]; }

// The theory check of `song` with one rule, --json; checks the exit code, the rule's outcome and the number of findings
// and returns the marks of the counted places in order.
std::vector<std::string> marksOf(const std::string& song, const std::string& rule, std::size_t findings, Json* metric = nullptr) {
    std::vector<std::string> marks;
    const Out o = runWs({"studio", "theory", "check", "--input", song, "--rules", rule, "--json"});
    [&] {
        QVERIFY2(!song.empty() && o.code == 0, (o.out + o.err).c_str());
        QCOMPARE(o.json()["result"]["rule_outcomes"][rule].asString(), std::string(findings ? "findings" : "clean"));
        const Json m = metricOf(o);
        QCOMPARE(m["findings"].asArray().size(), findings);
        if (m["counted"].isArray())
            for (const auto& c : m["counted"].asArray()) marks.push_back(c["mark"].asString());
        if (metric) *metric = m;
    }();
    return marks;
}
using Marks = std::vector<std::string>;

}  // namespace

class TestMg4190TheoryCheck : public QObject {
    Q_OBJECT
private slots:
    // AC-1 and AC-3: crossed parts are counted, not reported; true parallels are reported.
    void crossedParts() {
        QTemporaryDir d;
        const std::string crossed = saved(d, "crossed", {{"Rising", {60, 69}}, {"Falling", {67, 62}}});
        QVERIFY(!crossed.empty());
        const Out o = runWs({"studio", "theory", "check", "--input", crossed, "--rules", "metric.voice.parallel_fifths", "--json"});
        QVERIFY2(o.code == 0, (o.out + o.err).c_str());
        QCOMPARE(o.json()["result"]["rule_outcomes"]["metric.voice.parallel_fifths"].asString(), std::string("clean"));
        const Json m = metricOf(o);
        QCOMPARE(m["findings"].asArray().size(), std::size_t(0));
        QVERIFY2(m["counted"].isArray() && m["counted"].asArray().size() == 1, o.out.c_str());
        QCOMPARE(m["counted"].asArray()[0]["mark"].asString(), std::string("crossed_parts"));
        // the text output prints the result document, counted places included (FR-010)
        const Out text = runWs({"studio", "theory", "check", "--input", crossed, "--rules", "metric.voice.parallel_fifths"});
        QCOMPARE(text.code, 0);
        QVERIFY2(text.out.find("\"counted\"") != std::string::npos && text.out.find("crossed_parts") != std::string::npos, text.out.c_str());

        const std::string fifths = saved(d, "fifths", {{"Low", {60, 62}}, {"High", {67, 69}}});
        const Out f = runWs({"studio", "theory", "check", "--input", fifths, "--rules", "metric.voice.parallel_fifths", "--json"});
        QCOMPARE(f.code, 0);
        QCOMPARE(f.json()["result"]["rule_outcomes"]["metric.voice.parallel_fifths"].asString(), std::string("findings"));
        QCOMPARE(metricOf(f)["findings"].asArray().size(), std::size_t(1));
        QVERIFY(metricOf(f)["counted"].isNull());  // no counted key when there are none
    }

    // US1 scenario 3: an octave kept through a crossing (C4 up to C#6 against C5 up to C#5) is still a finding.
    void octaveThroughCrossing() {
        QTemporaryDir d;
        const std::string song = saved(d, "octave", {{"Leaping", {60, 85}}, {"Stepping", {72, 73}}});
        QCOMPARE(marksOf(song, "metric.voice.parallel_octaves_unisons", 1), Marks{});
    }

    // US1 scenario 5: a held note against a part that jumps over it is no parallel, whichever part lies lower first.
    void heldNote() {
        QTemporaryDir d;
        const std::string fifths = saved(d, "held_fifths", {{"Held", {67, 67}}, {"Jumping", {74, 60}}});
        QCOMPARE(marksOf(fifths, "metric.voice.parallel_fifths", 0), Marks{"crossed_parts"});
        const std::string octaves = saved(d, "held_octaves", {{"Held", {72, 72}}, {"Jumping", {60, 84}}});
        QCOMPARE(marksOf(octaves, "metric.voice.parallel_octaves_unisons", 0), Marks{"crossed_parts"});
    }

    // AC-2: a repeated leading tone that resolves is counted, not reported.
    void repeatedLeadingTone() {
        QTemporaryDir d;
        const std::string song = saved(d, "repeated", {{"Line", {71, 71, 72}}});
        QVERIFY(!song.empty());
        const Out o = runWs({"studio", "theory", "check", "--input", song, "--rules", "metric.voice.unresolved_leading_tone", "--json"});
        QVERIFY2(o.code == 0, (o.out + o.err).c_str());
        QCOMPARE(o.json()["result"]["rule_outcomes"]["metric.voice.unresolved_leading_tone"].asString(), std::string("clean"));
        const Json m = metricOf(o);
        QCOMPARE(m["findings"].asArray().size(), std::size_t(0));
        QVERIFY2(m["counted"].isArray() && m["counted"].asArray().size() == 1, o.out.c_str());
        QCOMPARE(m["counted"].asArray()[0]["mark"].asString(), std::string("repeated_then_resolved"));
    }

    // US2 scenarios 2 and 3: B4 B4 A4 is one finding at the second B4, B4 A4 is one finding, B4 C5 is none.
    void unresolvedLeadingTone() {
        QTemporaryDir d;
        const std::string rule = "metric.voice.unresolved_leading_tone";
        Json metric;
        QCOMPARE(marksOf(saved(d, "repeated_down", {{"Line", {71, 71, 69}}}), rule, 1, &metric), Marks{"repeated"});
        QCOMPARE(metric["findings"].asArray()[0]["tick"].asInt(), std::int64_t(960));
        QCOMPARE(marksOf(saved(d, "down", {{"Line", {71, 69}}}), rule, 1), Marks{});
        QCOMPARE(marksOf(saved(d, "up", {{"Line", {71, 72}}}), rule, 0), Marks{});
    }
};

MG_QTEST_MAIN(test_mg4190_theory_check_cli, TestMg4190TheoryCheck)
#include "test_mg4190_theory_check_cli.moc"
