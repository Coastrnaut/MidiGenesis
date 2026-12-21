// MG-3487 backlog.mg_3487.ac01_stored_song_replay: `studio reproduce` never gives a song other notes silently.
//   1. a song made under sound rules 1 (as earlier builds made it; no mark) is stored and replays exactly, with
//      sound_rules 1 and a warning in the result;
//   2. a song made now (mark mgl.sound_rules) is stored and replays exactly, without either;
//   3. a plan file with the recording of 1 is reproduced under rules 1 and says so; with the recording of 2 it is not
//      mentioned; with another recording it is not_reproduced.
// In-process (mg_ws_cli), offline: no provider.
#include "mg_test_main.h"
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/midi/smf.h"
#include "ws_cli.h"

namespace {
constexpr const char* kPlan = "MGL 1\nKEY A_MINOR\nSECTION A 4 BARS\nTRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6 }\n";

struct Out {
    int code = -1;
    std::string out;
    mg::Json result() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value()["result"] : mg::Json();
    }
};

Out ws(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str() + e.str();
    return r;
}

mg::Composition song(int rules) {
    auto loaded = mg::mgl::loadPlanSource(kPlan);
    mg::mgl::CompileOptions o;
    o.soundRules = rules;
    auto c = mg::mgl::compile(*loaded.document, o);
    return *c.composition;
}

std::string smfHash(const mg::Composition& c) {
    return mg::sha256Hex(mg::midi::writeSmf(mg::midi::compositionToSmf(c, mg::midi::SmfExportVersion::V3)));
}
}  // namespace

class TestMg3487StoredArp : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

    std::string path(const char* name) const { return (tmp_.path() + "/" + name).toStdString(); }
    void write(const std::string& file, const std::string& bytes) {
        QFile f(QString::fromStdString(file));
        QVERIFY(f.open(QIODevice::WriteOnly));
        QCOMPARE(f.write(bytes.data(), static_cast<qint64>(bytes.size())), static_cast<qint64>(bytes.size()));
    }
    // Stores the song (project file, then import) and replays it.
    Out storeAndReplay(const mg::Composition& p, const char* name) {
        const std::string file = path(name) + ".mgproj", dir = path(name);
        if (!mg::saveProject(file, p, kPlan).ok()) return {};
        auto im = ws({"import", file, "--into", dir, "--json"});
        if (im.code != 0) return im;
        return ws({"studio", "reproduce", "--project", dir, "--json"});
    }

private slots:
    void storedSongs() {
        QVERIFY(tmp_.isValid());
        const auto before = song(1), now = song(2);
        QVERIFY(smfHash(before) != smfHash(now));
        auto r1 = storeAndReplay(before, "before");
        QVERIFY2(r1.code == 0, r1.out.c_str());
        QCOMPARE(r1.result()["outcome"].asString(), std::string("reproduced"));
        QCOMPARE(r1.result()["smf_sha256"].asString(), smfHash(before));
        QCOMPARE(r1.result()["sound_rules"].asInt(), std::int64_t{1});
        QVERIFY2(r1.out.find("sound rules 1") != std::string::npos, r1.out.c_str());
        auto r2 = storeAndReplay(now, "now");
        QVERIFY2(r2.code == 0, r2.out.c_str());
        QCOMPARE(r2.result()["outcome"].asString(), std::string("reproduced"));
        QCOMPARE(r2.result()["smf_sha256"].asString(), smfHash(now));
        QVERIFY(r2.result()["sound_rules"].isNull());
    }
    void planFile() {
        const std::string file = path("song.mgl");
        write(file, kPlan);
        auto old = ws({"studio", "reproduce", "--mgl", file, "--expect-sha256", smfHash(song(1)), "--json"});
        QCOMPARE(old.result()["outcome"].asString(), std::string("reproduced"));
        QCOMPARE(old.result()["sound_rules"].asInt(), std::int64_t{1});
        auto now = ws({"studio", "reproduce", "--mgl", file, "--expect-sha256", smfHash(song(2)), "--json"});
        QCOMPARE(now.result()["outcome"].asString(), std::string("reproduced"));
        QVERIFY(now.result()["sound_rules"].isNull());
        auto other = ws({"studio", "reproduce", "--mgl", file, "--expect-sha256", std::string(64, 'a'), "--json"});
        QCOMPARE(other.result()["outcome"].asString(), std::string("not_reproduced"));
        QVERIFY(other.result()["sound_rules"].isNull());
    }
};

MG_QTEST_GUILESS_MAIN(mg3487_stored_arp, TestMg3487StoredArp)
#include "test_mg3487_stored_arp.moc"
