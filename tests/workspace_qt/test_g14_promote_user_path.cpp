// Group 14 part 1 user path (MG-1634, with MG-4285's named store): the real assistant host `midigenesis_ws_mcp
// --workspace DIR --grant-merge main` on a real song folder.
//   PATH   MCP tool: song.promote {candidate_revision, candidate_hash, into: main, base_revision, apply: true}
//   INPUT  an assistant candidate on its own draft; the person edits main after the preview's version was read
//   SEES   the stale apply is answered as an error naming ws.service.stale; the apply with the current base answers
//          the new revision
//   STORED one new version on main (a promote with two parents), nothing for the refusal
//   KILL   the host is killed (TerminateProcess / SIGKILL) right after the stored apply answered, while it still runs;
//          the test fails when the host was not killed. Restarted on the same folder: main's head is the promoted
//          version, the version count is the same, and the same apply sent again is refused as already part of main (not stored twice)
//   NOT    the refused apply writes nothing: branch heads, sequence, events and decisions are unchanged
#include "mg_test_main.h"
#include <QDir>
#include <QElapsedTimer>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition song(int bar1, int bar2) {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int bar = 0; bar < 8; ++bar) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = bar * 1920;
        n.duration = 960;
        n.pitch = 60 + bar + (bar == 1 ? bar1 : 0) + (bar == 2 ? bar2 : 0);
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool commitScore(WorkspaceService& svc, const std::string& branch, const mg::Composition& score) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(score).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "person's edit";
    return svc.commit(r, Actor::user()).ok();
}

// Logical store state (read-only open): branch heads, highest sequence, events, decisions and main's version count.
std::string stateOf(const std::string& dir) {
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dir + "/workspace.sqlite", ro);
    if (!store.ok()) return "unreadable";
    auto rd = store.value()->read();
    if (!rd.ok()) return "unreadable";
    std::string out;
    for (const auto& b : rd.value()->branches().value()) out += b.name + "=" + (b.head ? b.head->str() : std::string("-")) + ";";
    out += "seq=" + std::to_string(rd.value()->maxSequence().value());
    out += ";events=" + std::to_string(rd.value()->events(100000).value().size());
    out += ";decisions=" + std::to_string(rd.value()->decisions(100000).value().size());
    return out;
}

struct Heads {
    std::string head, token;
    std::size_t versions = 0;
};
Heads mainOf(const std::string& dir) {
    Heads h;
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dir + "/workspace.sqlite", ro);
    if (!store.ok()) return h;
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return h;
    auto s = svc->snapshot("main");
    if (!s.ok()) return h;
    h.head = s->revision.id.str();
    h.token = s->token.str();
    if (auto hist = svc->history("main", kMaxHistoryLimit); hist.ok()) h.versions = hist->size();
    return h;
}

// A running host: one line in, the reply with that id out.
struct Host {
    QProcess p;
    QByteArray buffer;
    std::int64_t next = 1;
    bool start(const std::string& dir) {
        p.start(QStringLiteral(MG_WS_MCP_EXE), {"--workspace", QString::fromStdString(dir), "--grant-merge", "main"});
        if (!p.waitForStarted(20000)) return false;
        mg::Json init = mg::Json::parse(
                            R"({"jsonrpc":"2.0","id":0,"method":"initialize","params":{"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"t","version":"1"}}})")
                            .take();
        if (send(init).isNull()) return false;
        p.write(R"({"jsonrpc":"2.0","method":"notifications/initialized"})" "\n");
        return true;
    }
    mg::Json send(const mg::Json& msg) {
        const std::int64_t id = msg["id"].asInt();
        p.write(QByteArray::fromStdString(msg.dump() + "\n"));
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < 60000) {
            int nl;
            while ((nl = buffer.indexOf('\n')) >= 0) {
                const QByteArray line = buffer.left(nl).trimmed();
                buffer.remove(0, nl + 1);
                auto j = mg::Json::parse(line.toStdString());
                if (j.ok() && j.value().contains("id") && j.value()["id"].asInt() == id) return j.value();
            }
            if (p.state() != QProcess::Running) return mg::Json();
            if (p.waitForReadyRead(1000)) buffer += p.readAllStandardOutput();
        }
        return mg::Json();
    }
    mg::Json call(const char* tool, mg::Json args) {
        mg::Json params = mg::Json::object();
        params["name"] = mg::Json(tool);
        params["arguments"] = std::move(args);
        mg::Json msg = mg::Json::object();
        msg["jsonrpc"] = mg::Json("2.0");
        msg["id"] = mg::Json(next++);
        msg["method"] = mg::Json("tools/call");
        msg["params"] = std::move(params);
        return send(msg);
    }
};

bool isError(const mg::Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string text(const mg::Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    const auto& c = r["result"]["content"].asArray();
    return c.empty() ? std::string() : c[0]["text"].asString();
}

}  // namespace

class TestG14PromoteUserPath : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

private slots:
    void stalePromoteKillAndRestart() {
        const std::string dir = (tmp_.path() + "/song").toStdString();
        QDir().mkpath(QString::fromStdString(dir));
        std::string rev, hash, oldToken;
        {
            auto opened = openWorkspaceDirectory(dir, "test-g14-user-path");
            QVERIFY(opened.ok() && !opened->readOnly);
            auto svc = WorkspaceService::create(*opened->store, "Group 14 promote");
            QVERIFY(svc.ok());
            QVERIFY(commitScore(svc.value(), "main", song(0, 0)));
            auto head = svc->snapshot("main").take();
            auto saved = saveCandidate(svc.value(), head, "assistant/c", envelopeFromScore(song(5, 0)).value(), "assistant",
                                       "assistant candidate: bar 2 up");
            QVERIFY(saved.ok());
            rev = saved->revision.str();
            hash = saved->hash;
            oldToken = head.token.str();  // the version the preview was read against
            QVERIFY(commitScore(svc.value(), "main", song(0, 3)));  // the person edits main afterwards
        }
        auto args = [&](const std::string& base) {
            mg::Json a = mg::Json::object();
            a["candidate_revision"] = mg::Json(rev);
            a["candidate_hash"] = mg::Json(hash);
            a["into"] = mg::Json("main");
            a["base_revision"] = mg::Json(base);
            a["apply"] = mg::Json(true);
            return a;
        };

        auto host = std::make_unique<Host>();
        QVERIFY2(host->start(dir), "the host did not start");
        const std::string before = stateOf(dir);
        const Heads h0 = mainOf(dir);
        auto stale = host->call("song.promote", args(oldToken));
        QVERIFY2(isError(stale), stale.dump().c_str());
        QVERIFY2(text(stale).find("ws.service.stale") != std::string::npos, text(stale).c_str());
        QCOMPARE(stateOf(dir), before);

        auto ok = host->call("song.promote", args(h0.token));
        QVERIFY2(!isError(ok), ok.dump().c_str());
        const std::string promoted = ok["result"]["structuredContent"]["result"]["revision"].asString();
        QVERIFY(!promoted.empty());
        QVERIFY(text(ok).find(promoted) != std::string::npos || ok.dump().find(promoted) != std::string::npos);

        // Kill right after the stored apply answered, while the host is still running.
        QCOMPARE(host->p.state(), QProcess::Running);
        host->p.kill();
        QVERIFY(host->p.waitForFinished(20000));
        QVERIFY2(host->p.exitStatus() == QProcess::CrashExit, "the host was not killed");
        host.reset();

        const Heads h1 = mainOf(dir);
        QCOMPARE(h1.head, promoted);
        QCOMPARE(h1.versions, h0.versions + 1);
        const std::string afterKill = stateOf(dir);

        // Restart: the same apply again is refused, naming why (the candidate is already part of main), and nothing is
        // stored twice.
        auto again = std::make_unique<Host>();
        QVERIFY2(again->start(dir), "the host did not restart");
        auto resent = again->call("song.promote", args(h0.token));
        QVERIFY2(isError(resent), resent.dump().c_str());
        QVERIFY2(text(resent).find("ws.merge.nothing") != std::string::npos && text(resent).find("already part of branch 'main'") != std::string::npos,
                 text(resent).c_str());
        again->p.closeWriteChannel();
        QVERIFY(again->p.waitForFinished(20000));
        QCOMPARE(stateOf(dir), afterKill);
        const Heads h2 = mainOf(dir);
        QCOMPARE(h2.head, promoted);
        QCOMPARE(h2.versions, h1.versions);
    }
};

MG_QTEST_GUILESS_MAIN(g14_promote_user_path, TestG14PromoteUserPath)
#include "test_g14_promote_user_path.moc"
