// MG-4191 on the person's way: `midigenesis_ws studio theory check --rules cad.type` on a C major song whose phrase ends
// G7 to Am7 (Am7 written as a chord symbol only) reports the phrase end as not applicable, unknown_chord, with the
// detail "vi7"; the same song ending on C has no detail (specs/4191-mg-4191-chord-names-minor-sevenths). Synthetic songs
// saved as .mgproj in a temporary folder; the command line's own entry in process; offline. Planted
// (spec-handover planted-4191-table.patch, checkers_harmony.cpp): the detail is missing.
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

struct Chord {
    int root;
    std::vector<int> pcs;     // pitch classes
    std::vector<int> pitches; // four voices, highest first
    const char* symbol;
};

// One chord a bar (480 ticks a beat, 4/4), four tracks, a chord map written with symbols only, one section.
std::string saved(QTemporaryDir& d, const char* name, const std::vector<Chord>& chords) {
    Composition c;
    c.title = name;
    c.key = {0, "major"};
    c.keyDeclared = true;
    const char* names[] = {"S", "A", "T", "B"};
    for (const char* n : names) {
        Track t;
        t.id = c.allocateId();
        t.name = n;
        c.tracks.push_back(t);
    }
    Tick at = 0;
    for (const auto& ch : chords) {
        for (std::size_t v = 0; v < 4; ++v) c.tracks[v].notes.push_back({c.allocateId(), at, 1920, ch.pitches[v], 90});
        ChordEvent e;
        e.start = at;
        e.duration = 1920;
        e.symbol = ch.symbol;
        e.root = ch.root;
        e.pitchClasses = ch.pcs;
        c.chords.push_back(e);
        at += 1920;
    }
    Section s;
    s.label = "verse";
    s.type = "verse";
    s.startBar = 0;
    s.bars = static_cast<int>(chords.size());
    c.sections.push_back(s);
    const std::string path = d.filePath(QString::fromLatin1(name) + ".mgproj").toStdString();
    return saveProject(path, c).ok() ? path : std::string();
}

const Chord kG7{7, {2, 5, 7, 11}, {65, 62, 59, 43}, "G7"};
const Chord kAm7{9, {0, 4, 7, 9}, {72, 67, 64, 45}, "Am7"};
const Chord kC{0, {0, 4, 7}, {72, 67, 64, 48}, "C"};

// The chord-map reading's not-applicable entry at the phrase end (tick 1920), or null.
Json entryAt1920(const Out& o) {
    const Json all = o.json();  // named: a part of an unnamed value would not outlive this line
    const Json& na = all["result"]["families"]["cadence"]["chord_map"]["not_applicable"];
    if (na.isArray())
        for (const auto& e : na.asArray())
            if (e["tick"].isInt() && e["tick"].asInt() == 1920) return e;
    return Json();
}

}  // namespace

class TestMg4191CadenceNames : public QObject {
    Q_OBJECT
private slots:
    void phraseEndNamesVi7() {
        QTemporaryDir d;
        const std::string song = saved(d, "deceptive", {kG7, kAm7});
        QVERIFY(!song.empty());
        const Out o = runWs({"studio", "theory", "check", "--input", song, "--rules", "cad.type", "--json"});
        QVERIFY2(o.code == 0, (o.out + o.err).c_str());
        const Json e = entryAt1920(o);
        QVERIFY2(e.isObject(), o.out.c_str());
        QCOMPARE(e["reason"].asString(), std::string("unknown_chord"));
        QCOMPARE(e["detail"].asString(), std::string("vi7"));

        // the same song ending on C is judged, so it has no not-applicable entry with a detail there
        const std::string judged = saved(d, "authentic", {kG7, kC});
        const Out j = runWs({"studio", "theory", "check", "--input", judged, "--rules", "cad.type", "--json"});
        QCOMPARE(j.code, 0);
        QVERIFY2(entryAt1920(j).isNull(), j.out.c_str());
    }
};

MG_QTEST_MAIN(mg4191_cadence_names_cli, TestMg4191CadenceNames)
#include "test_mg4191_cadence_names_cli.moc"
