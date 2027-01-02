// MG-3832 (extends MG-670) backlog.r8_362.ac06: `midigenesis_ws studio reproduce --archive` checks the versions of a song
// against its archive, beside the same-build replay. A real project folder and a real archive. One value of one archived
// version is then changed in the project's database: the notes still reproduce on the same build, and the lineage is
// changed and names the version and the value. Offline: no provider.
#include "mg_test_main.h"
#include <QDir>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <fstream>
#include <sstream>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/lineage_check.h"
#include "ws_cli.h"

namespace {
constexpr const char* kSeed = "20261203";

std::string song(const char* name) { return std::string(MG_R6_SONGS_DIR) + "/" + name + ".mgl"; }

struct Out {
    int code = -1;
    std::string out;
    mg::Json env() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value() : mg::Json();
    }
    mg::Json result() const { return env()["result"]; }
    std::string answer(const char* name) const { return result()["identities"][name]["state"].asString(); }
};

Out ws(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    return r;
}

// MG-4748: a build with uncommitted changes, or without a commit, cannot say that it wrote the record.
bool committedBuild() {
    const std::string& commit = mg::thisBuild().sourceCommit;
    return mg::compareSourceCommit(commit, commit).state == "same";
}

QStringList unpacked() { return QDir::temp().entryList({QStringLiteral("mg-reproduce-*")}, QDir::Dirs); }

// Runs one statement that must change exactly one row.
bool sql(const QString& database, const QString& statement) {
    bool done = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg3832"));
        db.setDatabaseName(database);
        if (db.open()) {
            {
                QSqlQuery q(db);
                done = q.exec(statement) && q.numRowsAffected() == 1;
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg3832"));
    return done;
}
}  // namespace

class TestMg3832Lineage : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    std::string path(const char* name) const { return (tmp_.path() + "/" + name).toStdString(); }

private slots:
    void archiveIsCheckedBesideTheReplay() {
        QVERIFY(tmp_.isValid());
        const std::string dir = path("song"), archive = path("song.mgarchive");
        QCOMPARE(ws({"import", song("main-02"), "--into", dir, "--seed", kSeed, "--json"}).code, 0);
        const Out ex = ws({"export", dir, "--out", archive});
        QVERIFY2(ex.code == 0, ex.out.c_str());
        const QStringList before = unpacked();

        // Without an archive: the song's own chain only.
        const Out alone = ws({"studio", "reproduce", "--project", dir, "--seeds", "1", "--json"});
        QVERIFY2(alone.code == 0, alone.out.c_str());
        QCOMPARE(alone.result()["lineage"]["state"].asString(), std::string("verified"));
        QCOMPARE(alone.result()["lineage"]["archive"]["state"].asString(), std::string("not_checked"));

        const std::vector<std::string> withArchive{"studio", "reproduce", "--project", dir, "--archive", archive, "--seeds", "1", "--json"};
        const Out own = ws(withArchive);
        QVERIFY2(own.code == 0, own.out.c_str());
        const mg::Json lineage = own.result()["lineage"];
        QVERIFY2(lineage["state"].asString() == "verified", lineage.dump().c_str());
        QCOMPARE(lineage["archive"]["state"].asString(), std::string("verified"));
        QVERIFY(lineage["archive"]["versions"].asInt() >= 1);
        QVERIFY(lineage["archive"]["added_since"].asInt() == 0);
        QVERIFY(lineage["builds"].size() == 1);
        QCOMPARE(own.answer("replay"), std::string(committedBuild() ? "valid" : "limited"));

        // A version made after the archive is counted and changes nothing.
        const std::string head = own.result()["revision"].asString();
        const Out applied = ws({"studio", "plan", "apply", "--mgl", song("main-01"), "--seed", kSeed, "--base-revision", head, "--project", dir, "--json"});
        QVERIFY2(applied.code == 0, applied.out.c_str());
        const Out later = ws(withArchive);
        QCOMPARE(later.result()["lineage"]["state"].asString(), std::string("verified"));
        QVERIFY(later.result()["lineage"]["archive"]["added_since"].asInt() == 1);

        // One value of the archived version changed in the project: same build, same notes, another lineage.
        const auto databases = QDir(QString::fromStdString(dir)).entryList({QStringLiteral("*.sqlite"), QStringLiteral("*.db")}, QDir::Files);
        QVERIFY(!databases.isEmpty());
        const QString database = QString::fromStdString(dir) + "/" + databases.front();
        QVERIFY(sql(database, QStringLiteral("UPDATE revisions SET author = 'someone-else' WHERE id = '%1'").arg(QString::fromStdString(head))));
        std::vector<std::string> older = withArchive;
        older.insert(older.end(), {"--revision", head});
        const Out changed = ws(older);
        QVERIFY2(changed.code == 0, changed.out.c_str());
        QCOMPARE(changed.answer("output"), std::string("identical"));
        QCOMPARE(changed.result()["build_match"].asString(), std::string(committedBuild() ? "same" : "unknown"));
        QCOMPARE(changed.answer("replay"), std::string("invalid"));
        const mg::Json broken = changed.result()["lineage"];
        QCOMPARE(broken["state"].asString(), std::string("changed"));
        QVERIFY2(broken["difference_count"].asInt() == 1, broken.dump().c_str());
        QCOMPARE(broken["differences"].asArray()[0]["value"].asString(), std::string("author"));
        QCOMPARE(broken["differences"].asArray()[0]["revision"].asString(), head);
        QCOMPARE(broken["differences"].asArray()[0]["now"].asString(), std::string("someone-else"));

        // The archive of another song.
        const std::string other = path("other"), otherArchive = path("other.mgarchive");
        QCOMPARE(ws({"import", song("main-01"), "--into", other, "--seed", kSeed, "--json"}).code, 0);
        QCOMPARE(ws({"export", other, "--out", otherArchive}).code, 0);
        const Out foreign = ws({"studio", "reproduce", "--project", dir, "--archive", otherArchive, "--seeds", "1", "--json"});
        QCOMPARE(foreign.result()["lineage"]["state"].asString(), std::string("changed"));
        QVERIFY(foreign.result()["lineage"]["reason"].asString().find("another song") != std::string::npos);

        // Refusals: not an archive, a plan file without a song. The temporary copy never stays.
        const std::string bad = path("bad.mgarchive");
        std::ofstream(bad, std::ios::binary) << "this is not an archive";
        const Out refused = ws({"studio", "reproduce", "--project", dir, "--archive", bad, "--json"});
        QVERIFY(refused.code != 0);
        QVERIFY2(refused.env()["error"]["code"].asString().rfind("ws.", 0) == 0, refused.out.c_str());
        const Out noSong = ws({"studio", "reproduce", "--mgl", song("main-01"), "--archive", archive, "--json"});
        QCOMPARE(noSong.code, 2);
        QCOMPARE(noSong.env()["error"]["code"].asString(), std::string("studio.usage.archive"));
        QCOMPARE(unpacked(), before);
    }

    // Every compared value, one at a time, on two equal descriptions.
    void everyValueIsCompared() {
        mg::ws::HistoryRevisionEntry one;
        one.id = "rev_1";
        one.sequence = 1;
        one.envelope = one.score = one.plan = one.constraints = one.locks = "recorded";
        one.author = "user";
        one.engine = one.compiler = one.fpMode = one.buildType = "recorded";
        mg::ws::HistoryRevisionEntry two = one;
        two.id = "rev_2";
        two.sequence = 2;
        two.parents = {"rev_1"};
        mg::ws::HistoryManifest was;
        was.revisions = {one, two};
        QVERIFY(mg::ws::checkLineage(was, "rev_2", &was).state == mg::ws::LineageState::Verified);
        const auto found = [&](const char* value, auto change) {
            mg::ws::HistoryManifest now = was;
            change(now.revisions[1]);
            const auto r = mg::ws::checkLineage(now, "rev_1", &was);
            return r.state == mg::ws::LineageState::Changed && r.differences.size() == 1 && r.differences[0].value == value && r.differences[0].sequence == 2;
        };
        QVERIFY(found("content", [](auto& r) { r.score = "x"; }));
        QVERIFY(found("content", [](auto& r) { r.envelope = "x"; }));
        QVERIFY(found("plan", [](auto& r) { r.plan = "x"; }));
        QVERIFY(found("constraints", [](auto& r) { r.constraints = "x"; }));
        QVERIFY(found("locks", [](auto& r) { r.locks = "x"; }));
        QVERIFY(found("parents", [](auto& r) { r.parents.clear(); }));
        QVERIFY(found("author", [](auto& r) { r.author = "x"; }));
        QVERIFY(found("engineVersion", [](auto& r) { r.engine = "x"; }));
        QVERIFY(found("compiler", [](auto& r) { r.compiler = "x"; }));
        QVERIFY(found("fpMode", [](auto& r) { r.fpMode = "x"; }));
        QVERIFY(found("buildType", [](auto& r) { r.buildType = "x"; }));
        // A version that is gone: changed, unless the song records a clean-up of it.
        mg::ws::HistoryManifest shorter = was;
        shorter.revisions.erase(shorter.revisions.begin());
        QVERIFY(mg::ws::checkLineage(shorter, "rev_2", &was).state == mg::ws::LineageState::Changed);
        QVERIFY(mg::ws::checkLineage(shorter, "rev_2").state == mg::ws::LineageState::Changed);
        shorter.removedSequences = {1};
        const auto cleaned = mg::ws::checkLineage(shorter, "rev_2", &was);
        QVERIFY(cleaned.state == mg::ws::LineageState::Verified && !cleaned.chainComplete && cleaned.removedSince == 1);
    }
};

MG_QTEST_GUILESS_MAIN(mg3832_lineage, TestMg3832Lineage)
#include "test_mg3832_lineage.moc"
