// MG-2215 (RS-014 residual) backlog.cap_0574.ac01_bound_stdin_request_read: `midigenesis_ws command DIR --request -`
// and `midigenesis_ws studio --project DIR --request -` stop reading standard input at the 1 MiB request limit
// without waiting for end of input, refuse with ws.command.size (exit 4) and leave the song unchanged (same latest
// version, no lock held). Planted fault: a read to end of input never returns on the stalled stream, so the test fails
// on its timeout. The 30-second time limit is covered Qt-free by core.r6_studio_request_read. In process, offline.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <chrono>
#include <sstream>

#include "midigenesis/core/json.h"
#include "stalled_stream.h"
#include "studio_core.h"
#include "ws_cli.h"

namespace {

struct Out {
    int code = -1;
    std::string out, err;
    mg::Json json() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value() : mg::Json();
    }
};

Out ws(const std::vector<std::string>& args, std::istream& in) {
    std::ostringstream o, e;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();  // stdout only: the JSON document (the stderr line is kept apart)
    r.err = e.str();
    return r;
}

Out ws(const std::vector<std::string>& args) {
    std::istringstream in;
    return ws(args, in);
}

}  // namespace

class TestMg2215BoundStdin : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

private slots:
    void oversizeStalledRequestIsRefusedAtTheLimit() {
        QVERIFY(tmp_.isValid());
        const std::string dir = (tmp_.path() + "/ws").toStdString();
        auto im = ws({"import", std::string(MG_R6_SONGS_DIR) + "/main-01.mgl", "--into", dir, "--seed", "7", "--json"});
        QVERIFY2(im.code == 0, im.out.c_str());
        auto before = ws({"info", dir, "--json"});
        QVERIFY2(before.code == 0, before.out.c_str());
        const mg::Json latest = before.json()["latest"];
        QVERIFY(latest.isObject());

        using namespace std::chrono;
        const std::string over(mg::studio::kMaxRequestBytes + 1, ' ');
        // midigenesis_ws command
        {
            auto s = mgtest::makeStalled(over);
            const auto t0 = steady_clock::now();
            auto r = ws({"command", dir, "--request", "-"}, *s.in);
            const auto took = duration_cast<milliseconds>(steady_clock::now() - t0).count();
            s.release();
            QVERIFY2(r.code == 4, r.out.c_str());
            QVERIFY2((r.out + r.err).find("ws.command.size") != std::string::npos, (r.out + r.err).c_str());
            QVERIFY2(took < 5000, std::to_string(took).c_str());
        }
        // midigenesis_ws studio --project
        {
            auto s = mgtest::makeStalled(over);
            const auto t0 = steady_clock::now();
            auto r = ws({"studio", "--request", "-", "--project", dir, "--json"}, *s.in);
            const auto took = duration_cast<milliseconds>(steady_clock::now() - t0).count();
            s.release();
            QVERIFY2(r.code == 4, r.out.c_str());
            QCOMPARE(r.json()["error"]["code"].asString(), std::string("ws.command.size"));
            QVERIFY2(took < 5000, std::to_string(took).c_str());
        }
        // nothing was executed: same latest version, the lock is free
        auto after = ws({"info", dir, "--json"});
        QVERIFY2(after.code == 0, after.out.c_str());
        QCOMPARE(after.json()["latest"]["sequence"].asInt(), latest["sequence"].asInt());
        QCOMPARE(after.json()["latest"]["id"].asString(), latest["id"].asString());
        QCOMPARE(after.json()["inUse"].asBool(), false);
        // a request within the limit still runs
        std::istringstream ok(R"({"schema":"mg.workspace.command/1","command":"branch.list","params":{}})");
        auto fine = ws({"command", dir, "--request", "-"}, ok);
        QVERIFY2(fine.code == 0, fine.out.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(mg2215_bound_stdin, TestMg2215BoundStdin)
#include "test_mg2215_bound_stdin.moc"
