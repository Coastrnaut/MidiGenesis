// MG-686 (R6-066) cli.r6_studio_plan: `midigenesis_ws studio plan apply` on real (SQLite) project directories. For the
// frozen plan item 004 songs main-01..03 at seed 20261203, the music the studio command commits (score without the plan mirror)
// equals what `midigenesis mgl compile --seed S --project x.mgproj` followed by `midigenesis_ws import x.mgproj` stores
// (both through the real executables). An invalid plan (syntax: exit 4, validation: exit 5) through the real
// midigenesis_ws executable leaves the project's database bytes unchanged, as does a dry run. A transcript (command,
// exit code, error code, hashes) is written to MG_R6_STUDIO_PLAN_TRANSCRIPT for the evidence. Offline: no provider.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <cstdlib>
#include <fstream>
#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using namespace mg::ws;

namespace {
constexpr const char* kSeed = "20261203";

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

std::ostringstream& transcript() {
    static std::ostringstream t;
    return t;
}

struct Out {
    int code = -1;
    std::string out, err;
    mg::Json json() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value() : mg::Json();
    }
};

void record(const std::string& label, const Out& r, const std::string& extra = {}) {
    const std::string err = r.json()["error"]["code"].asString();
    transcript() << label << " | exit " << r.code << (err.empty() ? "" : " | " + err) << (extra.empty() ? "" : " | " + extra) << "\n";
}

// One midigenesis_ws call in process (the code of the executable).
Out ws(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

// One call of a real executable.
Out exe(const char* program, const QStringList& args) {
    QProcess p;
    p.start(QString::fromUtf8(program), args);
    Out r;
    if (!p.waitForStarted(20000) || !p.waitForFinished(300000)) return r;
    r.code = p.exitCode();
    r.out = p.readAllStandardOutput().toStdString();
    r.err = p.readAllStandardError().toStdString();
    return r;
}

QByteArray dbHash(const std::string& dir) {
    QCryptographicHash h(QCryptographicHash::Sha256);
    for (const char* name : {"/workspace.sqlite", "/workspace.sqlite-wal"}) {
        QFile f(QString::fromStdString(dir) + name);
        h.addData(QByteArray(name));
        if (f.open(QIODevice::ReadOnly)) h.addData(f.readAll());
    }
    return h.result();
}

struct Head {
    std::string revision, scoreHash, musicHash;
    std::uint64_t sequence = 0;
};

std::string musicHashOf(mg::Composition score) {
    score.metadata.erase(kPlanMirrorKey);
    return contentHash(BlobKind::Score, mg::toJson(score).dump());
}

Head headOf(const std::string& dir) {
    Head h;
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dir + "/workspace.sqlite", ro);
    if (!store.ok()) return h;
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return h;
    auto s = svc->snapshot("main");
    if (!s.ok()) return h;
    h.revision = s->revision.id.str();
    h.scoreHash = s->revision.scoreHash;
    h.musicHash = musicHashOf(s->envelope.score);
    h.sequence = s->revision.sequence;
    return h;
}
}  // namespace

class TestR6StudioPlan : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

    std::string path(const QString& name) { return u8(tmp_.path() + "/" + name); }
    static std::string song(const char* name) { return std::string(MG_R6_SONGS_DIR) + "/" + name; }

    // An empty project directory through `midigenesis_ws create`.
    bool created(const std::string& dir) {
        auto r = ws({"create", dir, "--title", "R6 plan song", "--json"});
        return r.code == 0;
    }

private slots:
    void applyEqualsCompilePlusImport() {
        for (const char* name : {"main-01.mgl", "main-02.mgl", "main-03.mgl"}) {
            const QString stem = QString::fromUtf8(name).chopped(4);
            const std::string a = path(stem + "-studio"), b = path(stem + "-import");
            QVERIFY(created(a));
            const Head before = headOf(a);
            QVERIFY(!before.revision.empty());
            // Dry run first: exit 0, database bytes unchanged.
            const QByteArray bytes = dbHash(a);
            auto dry = ws({"studio", "plan", "apply", "--mgl", song(name), "--seed", kSeed, "--dry-run", "--project", a, "--json"});
            record(std::string("studio plan apply --mgl ") + name + " --seed " + kSeed + " --dry-run", dry);
            QVERIFY2(dry.code == 0, dry.out.c_str());
            QCOMPARE(dbHash(a), bytes);
            // The studio command.
            auto r = ws({"studio", "plan", "apply", "--mgl", song(name), "--seed", kSeed, "--base-revision", before.revision, "--project", a, "--json"});
            const mg::Json res = r.json()["result"];
            record(std::string("studio plan apply --mgl ") + name + " --seed " + kSeed + " --base-revision <head>", r,
                   "music_hash " + res["music_hash"].asString());
            QVERIFY2(r.code == 0, r.out.c_str());
            const Head after = headOf(a);
            QCOMPARE(after.sequence, before.sequence + 1);
            QCOMPARE(after.revision, res["revision"].asString());
            QCOMPARE(after.musicHash, res["music_hash"].asString());
            QCOMPARE(res["plan_state"].asString(), std::string("attached"));
            QCOMPARE(dry.json()["result"]["music_hash"].asString(), res["music_hash"].asString());
            // The stand-alone compiler plus import, through the real executables.
            const std::string mgproj = path(stem + ".mgproj"), mid = path(stem + ".mid");
            auto c = exe(MG_EXE, {"mgl", "compile", QString::fromStdString(song(name)), "--out", QString::fromStdString(mid), "--seed", kSeed,
                                  "--project", QString::fromStdString(mgproj)});
            record(std::string("midigenesis mgl compile ") + name + " --seed " + kSeed + " --project <x.mgproj>", c);
            QVERIFY2(c.code == 0, c.err.c_str());
            auto im = exe(MG_WS_EXE, {"import", QString::fromStdString(mgproj), "--into", QString::fromStdString(b), "--json"});
            record("midigenesis_ws import <x.mgproj> --into <dir>", im);
            QVERIFY2(im.code == 0, (im.out + im.err).c_str());
            const Head imported = headOf(b);
            transcript() << name << " | studio music_hash " << after.musicHash << " | compile+import score " << imported.musicHash
                         << (after.musicHash == imported.musicHash ? " | equal" : " | DIFFERENT") << "\n";
            QCOMPARE(after.musicHash, imported.musicHash);
        }
    }

    void invalidLeavesProjectUnchanged() {
        const std::string a = path("invalid");
        QVERIFY(created(a));
        const Head head = headOf(a);
        const std::string syntax = path("syntax.mgl"), invalid = path("validation.mgl");
        {
            std::ofstream f(syntax, std::ios::binary);
            f << "MGL 1\nCOMPOSITION \"Broken\"\nTRACK LEAD { ROLE LEAD; REGISTER\n";
        }
        {
            std::ifstream in(song("main-01.mgl"), std::ios::binary);
            std::ostringstream s;
            s << in.rdbuf();
            std::string text = s.str();
            const auto at = text.find("ENGINE bass_octave");
            QVERIFY(at != std::string::npos);
            text.replace(at, 18, "ENGINE no_such_engine");
            std::ofstream f(invalid, std::ios::binary);
            f << text;
        }
        const QByteArray bytes = dbHash(a);
        struct Case {
            std::string file;
            const char* label;
            int exit;
            const char* code;
        };
        for (const Case& c : {Case{syntax, "syntax.mgl", 4, "studio.parse.mgl"}, Case{invalid, "validation.mgl", 5, "studio.validation.mgl"}}) {
            auto r = exe(MG_WS_EXE, {"studio", "plan", "apply", "--mgl", QString::fromStdString(c.file), "--seed", kSeed, "--base-revision",
                                     QString::fromStdString(head.revision), "--project", QString::fromStdString(a), "--json"});
            record(std::string("midigenesis_ws studio plan apply --mgl ") + c.label + " --base-revision <head> (executable)", r);
            QCOMPARE(r.code, c.exit);
            QCOMPARE(r.json()["error"]["code"].asString(), std::string(c.code));
            QVERIFY(r.json()["result"]["diagnostics"].size() > 0);
            QCOMPARE(dbHash(a), bytes);
        }
    }

    void cleanupTestCase() {
        const char* p = std::getenv("MG_R6_STUDIO_PLAN_TRANSCRIPT");
        if (p && *p) {
            std::ofstream f(p, std::ios::binary);
            f << "# cli.r6_studio_plan transcript (MG-686): command | exit code | error code | detail\n" << transcript().str();
        }
    }
};

MG_QTEST_GUILESS_MAIN(r6_studio_plan, TestR6StudioPlan)
#include "test_r6_studio_plan.moc"
