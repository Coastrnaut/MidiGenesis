// MG-3487 backlog.mg_3487.ac01_stored_song_replay: `studio reproduce` never gives a song other notes silently.
//   1. a song made under sound rules 1 (as earlier builds made it; no mark) is stored and replays exactly, with
//      sound_rules 1 and a warning in the result;
//   2. a song made now (mark mgl.sound_rules) is stored and replays exactly, without either;
//   3. a plan file with the recording of 1 is reproduced under rules 1 and says so; with the recording of 2 it is not
//      mentioned; with another recording it is not_reproduced.
//   4. MG-3833 FR-008: a song made under sound rules 3 (mark "3") is stored and replays exactly, by the rules of its mark.
//   5. MG-1474 FR-007: a song made with one theme stream for the song (mark mgl.theme_stream) replays exactly.
// In-process (mg_ws_cli), offline: no provider.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

namespace {
constexpr const char* kPlan = "MGL 1\nKEY A_MINOR\nSECTION A 4 BARS\nTRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6 }\n";

// Rules 3 leave the loudness of a section that has an ENERGY alone; rules 2 let TENSION change it.
constexpr const char* kTensePlan =
    "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS { ENERGY 0.6; TENSION 0.9 }\nHARMONY main { C | F | G | C }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C6 }\n";

constexpr const char* kThemePlan =
    "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION V1 4 BARS { TYPE VERSE }\nSECTION C1 4 BARS { TYPE CHORUS }\nSECTION V2 4 BARS { TYPE VERSE }\n"
    "HARMONY main { C | Am | F | G }\nTRACK LEAD { ENGINE motif_repetition; ROLE LEAD; REGISTER C4..C6 }\n";

struct Out {
    int code = -1;
    std::string out;   // stdout: the JSON answer
    std::string both;  // with stderr, for messages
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
    r.out = o.str();
    r.both = r.out + e.str();
    return r;
}

mg::Composition song(int rules, const char* plan = kPlan, bool songTheme = false) {
    auto loaded = mg::mgl::loadPlanSource(plan);
    mg::mgl::CompileOptions o;
    o.soundRules = rules;
    o.songTheme = songTheme;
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
    // Stores the song with its plan, as `midigenesis_ws import` does, and replays it.
    Out storeAndReplay(const mg::Composition& p, const char* name, const char* plan = kPlan) {
        const std::string dir = path(name), file = dir + ".mgl";
        write(file, plan);
        auto read = mg::ws::readLegacy(file, mg::ws::LegacyFormat::Mgl);
        if (!read.ok() || !QDir().mkpath(QString::fromStdString(dir))) return {};
        read.value().envelope.score = p;  // the song as the build of its time made it
        {
            auto store = mg::ws::SqliteWorkspaceStore::open(dir + "/" + mg::ws::kDatabaseFileName);
            if (!store.ok()) return {-1, {}, store.error().message};
            auto svc = mg::ws::WorkspaceService::create(*store.value(), name);
            if (!svc.ok()) return {-1, {}, svc.error().message};
            auto im = mg::ws::importLegacy(svc.value(), read.value(), std::nullopt, mg::ws::hostActor(mg::ws::Host::Cli));
            if (!im.ok()) return {-1, {}, im.error().message};
        }
        return ws({"studio", "reproduce", "--project", dir, "--json"});
    }

private slots:
    void storedSongs() {
        QVERIFY(tmp_.isValid());
        const auto before = song(1), now = song(2);
        QVERIFY(smfHash(before) != smfHash(now));
        auto r1 = storeAndReplay(before, "before");
        QVERIFY2(r1.code == 0, r1.both.c_str());
        QCOMPARE(r1.result()["outcome"].asString(), std::string("reproduced"));
        QCOMPARE(r1.result()["smf_sha256"].asString(), smfHash(before));
        QCOMPARE(r1.result()["sound_rules"].asInt(), std::int64_t{1});
        QVERIFY2(r1.out.find("sound rules 1") != std::string::npos, r1.out.c_str());
        auto r2 = storeAndReplay(now, "now");
        QVERIFY2(r2.code == 0, r2.both.c_str());
        QCOMPARE(r2.result()["outcome"].asString(), std::string("reproduced"));
        QCOMPARE(r2.result()["smf_sha256"].asString(), smfHash(now));
        QVERIFY(r2.result()["sound_rules"].isNull());
    }
    void songOfRulesThree() {
        const auto three = song(3, kTensePlan), two = song(2, kTensePlan);
        QCOMPARE(three.metadata.at(mg::mgl::kSoundRulesMetadata), std::string("3"));
        QVERIFY(smfHash(three) != smfHash(two));  // a replay under rules 2 would be another song
        const auto r = storeAndReplay(three, "three", kTensePlan);
        QVERIFY2(r.code == 0, r.both.c_str());
        QCOMPARE(r.result()["outcome"].asString(), std::string("reproduced"));
        QCOMPARE(r.result()["smf_sha256"].asString(), smfHash(three));
        QVERIFY(r.result()["sound_rules"].isNull());  // that entry names rules 1 only
    }
    void songOfOneTheme() {
        const auto with = song(2, kThemePlan, true), without = song(2, kThemePlan);
        QCOMPARE(with.metadata.at("mgl.theme_stream"), std::string("song"));
        QVERIFY(smfHash(with) != smfHash(without));  // a replay that forgets the setting would be another song
        const auto r = storeAndReplay(with, "theme", kThemePlan);
        QVERIFY2(r.code == 0, r.both.c_str());
        QCOMPARE(r.result()["outcome"].asString(), std::string("reproduced"));
        QCOMPARE(r.result()["smf_sha256"].asString(), smfHash(with));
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
