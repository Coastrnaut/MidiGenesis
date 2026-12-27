// MG-4152 mg4152.moved_note: `studio edit apply` names a note that a move in time takes out of the key (specs/4152-*).
//   1. a song in C major that changes to G major at bar 2: F4 in bar 1 moved one bar later gives exactly one warning
//      ("op 1: moving puts 1 note out of the key: F4, first at bar 2, outside G major") and the note is written (modified);
//      the same F moved one bar later and three semitones up (G#4) gives one warning, the note counted once;
//   2. the same F moved one bar later and one semitone up (F#4, in G major) gives none; E4 moved one bar later in a song
//      in C major only gives none.
// Planted fault: the pitch-only condition of MG-2279 -> case 1 gives no warning and this test fails.
// In-process (mg_ws_cli), offline: no provider.
#include "mg_test_main.h"
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "ws_cli.h"

using namespace mg;

namespace {
constexpr Tick kBar = 1920;

// C4 E4 F4 G4 in bar 1 of a 4-bar lead part; G major from bar 2 when `turns`.
Composition song(bool turns) {
    Composition c;
    c.keyDeclared = true;
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    if (turns) c.keyChanges.push_back(KeyChange{1, KeySignature{7, "major"}});
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    const int pitches[] = {60, 64, 65, 67};
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = static_cast<Tick>(i) * 480;
        n.duration = 480;
        n.pitch = pitches[i];
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks = {lead};
    return c;
}

struct Out {
    int code = -1;
    std::string out, both;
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

class TestMg4152MovedNote : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

    void write(const std::string& file, const std::string& bytes) {
        QFile f(QString::fromStdString(file));
        QVERIFY(f.open(QIODevice::WriteOnly));
        QCOMPARE(f.write(bytes.data(), static_cast<qint64>(bytes.size())), static_cast<qint64>(bytes.size()));
    }

    // Stores the song, moves one note and returns the result of the edit.
    Out moveOne(const Composition& c, const char* name, StableId note, Tick ticks, int pitch) {
        const std::string base = (tmp_.path() + "/" + name).toStdString();
        if (!saveProject(base + ".mgproj", c).ok()) return {};
        if (auto im = ws({"import", base + ".mgproj", "--into", base, "--json"}); im.code != 0) return im;
        const std::string head = ws({"studio", "info", "--project", base, "--json"}).json()["result"]["head"]["revision"].asString();
        write(base + ".json", "[{\"op\": \"move\", \"notes\": [" + std::to_string(note) + "], \"delta_ticks\": " + std::to_string(ticks) +
                                  (pitch ? ", \"delta_pitch\": " + std::to_string(pitch) : std::string()) + "}]");
        return ws({"studio", "edit", "apply", "--ops", base + ".json", "--base-revision", head, "--project", base, "--json"});
    }

private slots:
    void moveAcrossKeyChange() {
        QVERIFY(tmp_.isValid());
        const Composition c = song(true);
        const StableId f = c.tracks[0].notes[2].id;
        const Out r = moveOne(c, "turns", f, kBar, 0);
        QVERIFY2(r.code == 0, r.both.c_str());
        const Json w = r.json()["warnings"];
        QVERIFY2(w.size() == 1, r.out.c_str());
        const std::string text = w.asArray()[0].asString();
        QVERIFY2(text.find("op 1: moving puts 1 note out of the key: F4, first at bar 2, outside G major") == 0, text.c_str());
        QCOMPARE(r.json()["result"]["changed"]["modified"].size(), std::size_t{1});
        // A new place and a new pitch that leaves G major: one note, counted once.
        const Out both = moveOne(c, "both", f, kBar, 3);
        QVERIFY2(both.code == 0 && both.json()["warnings"].size() == 1, both.both.c_str());
        const std::string once = both.json()["warnings"].asArray()[0].asString();
        QVERIFY2(once.find("op 1: moving puts 1 note out of the key: ") == 0 && once.find("outside G major") != std::string::npos, once.c_str());
    }
    void movesThatStay() {
        const Composition turns = song(true);
        const Out up = moveOne(turns, "sharp", turns.tracks[0].notes[2].id, kBar, 1);  // F#4 in G major: in the key
        QVERIFY2(up.code == 0 && up.json()["warnings"].size() == 0, up.both.c_str());
        const Composition plain = song(false);
        const Out stay = moveOne(plain, "plain", plain.tracks[0].notes[1].id, kBar, 0);  // E4 in C major
        QVERIFY2(stay.code == 0 && stay.json()["warnings"].size() == 0, stay.both.c_str());
        const Out f = moveOne(plain, "plain_f", plain.tracks[0].notes[2].id, kBar, 0);  // F4 stays in C major
        QVERIFY2(f.code == 0 && f.json()["warnings"].size() == 0, f.both.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(mg4152_moved_note, TestMg4152MovedNote)
#include "test_mg4152_moved_note.moc"
