// MG-2279 (extends MG-021) backlog.r8_006.ac01: a report of a transposing move names the notes that left the key.
//   1. motif answer: +5 semitones on C, F, B in C major names B flat only; on C, E, B it names nothing and the report text
//      has no warning line; the same F repeated after a change to G major is named there;
//   2. `studio edit apply`: C up one semitone is written and gives one warning (C sharp, C major); E up one semitone gives
//      none; a drum note and a song without a declared key give none.
// In-process (mg_ws_cli), offline: no provider.
#include "mg_test_main.h"
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/motif_develop.h"
#include "ws_cli.h"

using namespace mg;

namespace {
constexpr Tick kBar = 1920;

Composition song(const std::vector<int>& pitches, bool keyDeclared = true) {
    Composition c;
    c.keyDeclared = keyDeclared;
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    Track lead, drums;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    drums.id = c.allocateId();
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = kPercussionChannel;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = static_cast<Tick>(i) * 480;
        n.duration = 480;
        n.pitch = pitches[i];
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    Note kick;
    kick.id = c.allocateId();
    kick.duration = 120;
    kick.pitch = 36;
    kick.velocity = 100;
    drums.notes = {kick};
    c.tracks = {lead, drums};
    return c;
}

gen::motif::RelationReport answered(const Composition& c, int semitones) {
    const auto figure = gen::motif::figureFromNotes(c, {c.tracks[0].id, 0, kBar});
    gen::motif::AnswerSpec spec;
    spec.targetBegin = kBar;
    spec.semitones = semitones;
    return gen::motif::answer(c, figure.value(), spec).value().second;
}

struct Out {
    int code = -1;
    std::string out;   // stdout: the JSON answer
    std::string both;  // with stderr, for messages
    Json json() const {
        auto j = Json::parse(out);
        return j.ok() ? j.value() : Json();
    }
};

Out ws(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.out = o.str();
    r.both = r.out + e.str();
    return r;
}
}  // namespace

class TestMg2279LeftKey : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

    void write(const std::string& file, const std::string& bytes) {
        QFile f(QString::fromStdString(file));
        QVERIFY(f.open(QIODevice::WriteOnly));
        QCOMPARE(f.write(bytes.data(), static_cast<qint64>(bytes.size())), static_cast<qint64>(bytes.size()));
    }

    // Stores the song, transposes one note and returns the result of the edit.
    Out transposeOne(const Composition& c, const char* name, StableId note, int semitones) {
        const std::string base = (tmp_.path() + "/" + name).toStdString();
        if (!saveProject(base + ".mgproj", c).ok()) return {};
        if (auto im = ws({"import", base + ".mgproj", "--into", base, "--json"}); im.code != 0) return im;
        const std::string head = ws({"studio", "info", "--project", base, "--json"}).json()["result"]["head"]["revision"].asString();
        write(base + ".json", "[{\"op\": \"transpose\", \"notes\": [" + std::to_string(note) + "], \"semitones\": " + std::to_string(semitones) + "}]");
        return ws({"studio", "edit", "apply", "--ops", base + ".json", "--base-revision", head, "--project", base, "--json"});
    }

private slots:
    void motifAnswer() {
        const auto stays = answered(song({60, 64, 71}), 5);
        QVERIFY(stays.holds && stays.warnings.empty());
        QVERIFY(gen::motif::relationReportText(stays).find("warning") == std::string::npos);
        const auto leaves = answered(song({60, 65, 71}), 5);
        QCOMPARE(leaves.warnings.size(), std::size_t{1});
        const std::string text = leaves.warnings[0];
        QVERIFY2(text.find("moves 1 note out of the key: A#4, first at bar 2, outside C major") != std::string::npos, text.c_str());
        QVERIFY(gen::motif::relationReportText(leaves).find("warning: " + text) != std::string::npos);
        // The key where the answer sounds counts: F is in C major and outside G major.
        Composition turns = song({60, 65, 71});
        turns.keyChanges.push_back(KeyChange{1, KeySignature{7, "major"}});
        const auto repeated = answered(turns, 0);
        QCOMPARE(repeated.warnings.size(), std::size_t{1});
        QVERIFY2(repeated.warnings[0].find("F4, first at bar 2, outside G major") != std::string::npos, repeated.warnings[0].c_str());
    }
    void studioEdit() {
        QVERIFY(tmp_.isValid());
        const Composition c = song({60, 64, 67});
        const auto leaves = transposeOne(c, "leaves", c.tracks[0].notes[0].id, 1);
        QVERIFY2(leaves.code == 0, leaves.out.c_str());
        const Json w = leaves.json()["warnings"];
        QVERIFY2(w.size() == 1 && w.asArray()[0].asString().find("op 1: transposing moves 1 note out of the key: C#4") == 0, leaves.out.c_str());
        QCOMPARE(leaves.json()["result"]["changed"]["modified"].size(), std::size_t{1});
        const auto silent = [this](const Composition& song, const char* name, StableId note) {
            const Out r = transposeOne(song, name, note, 1);
            QVERIFY2(r.code == 0, (std::string(name) + ": " + r.both).c_str());
            const Json answer = r.json();
            QVERIFY2(answer["ok"].asBool() && answer["warnings"].size() == 0, (std::string(name) + ": " + r.both).c_str());
        };
        silent(c, "stays", c.tracks[0].notes[1].id);
        silent(c, "drum", c.tracks[1].notes[0].id);
        silent(song({60, 64, 67}, false), "no_key", c.tracks[0].notes[0].id);
    }
};

MG_QTEST_GUILESS_MAIN(mg2279_left_key, TestMg2279LeftKey)
#include "test_mg2279_left_key.moc"
