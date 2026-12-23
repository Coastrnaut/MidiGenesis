// MG-4190 on the person's way: `midigenesis_ws studio theory check` of a song file reports no parallel fifths for two
// parts that cross (C4 to A4 against G4 to D4) and no unresolved leading tone for B4 B4 C5; both are listed as counted
// places; true parallel fifths are still reported (specs/4190-mg-4190-voice-findings-crossed-and-repeated). Synthetic
// songs saved as .mgproj in a temporary folder; the command line's own entry in process; offline. Planted
// (spec-handover planted-4190-cross.patch or planted-4190-repeat.patch, metric_voice_findings.cpp): the matching slot fails.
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
};

MG_QTEST_MAIN(test_mg4190_theory_check_cli, TestMg4190TheoryCheck)
#include "test_mg4190_theory_check_cli.moc"
