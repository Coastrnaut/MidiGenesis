// `midigenesis_ws compose --progress` that stops part-way, on a real song folder. The program writes one progress line to
// its error stream when a stage starts; the test acts at that line, so each stop falls on a known stage.
// MG-1457: the song file is held by another program in the orchestration stage: the drafts written before are kept, named
//   and playable, the exit code is the failure's own and main is unchanged.
// MG-3034, MG-3020: the time limit passes at the start of the rhythm stage: the unwritten parts are in `run_timeline`, in the
//   "timeline:" line and in the states of the parts.
// MG-3028: Ctrl+C at the start of the rhythm stage and before the review.
#include "mg_test_main.h"
#include <QDir>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <streambuf>

#include "midigenesis/core/platform.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "ws_cli_support.h"

using namespace wstest;

namespace {
// Collects the text; calls `act` once when a complete line contains `at`.
class LineTrap : public std::streambuf {
public:
    LineTrap(std::string at, std::function<void()> act) : at_(std::move(at)), act_(std::move(act)) {}
    std::string text;
    bool fired = false;

protected:
    int overflow(int ch) override {
        if (ch == EOF) return 0;
        text += static_cast<char>(ch);
        line_ += static_cast<char>(ch);
        if (ch == '\n') {
            const bool hit = !fired && line_.find(at_) != std::string::npos;
            line_.clear();
            if (hit) {
                fired = true;
                act_();
            }
        }
        return ch;
    }

private:
    std::string at_, line_;
    std::function<void()> act_;
};
}  // namespace

class TestWsCliComposeStops : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

    QString makeSong(const char* name) {
        const QString dir = tmp_.filePath(QString::fromLatin1(name));
        if (!QDir().mkpath(dir)) return {};
        auto opened = mg::ws::openWorkspaceDirectory(u8(dir), "test-ws-cli-compose");
        if (!opened.ok() || !mg::ws::WorkspaceService::create(*opened->store, "Compose").ok()) return {};
        return dir;
    }
    static Out compose(const QString& dir, std::vector<std::string> more, LineTrap& trap, const char* rounds = "0") {
        std::vector<std::string> args{"compose", u8(dir), "--rounds", rounds, "--progress"};
        args.insert(args.end(), more.begin(), more.end());
        std::ostringstream o;
        std::ostream e(&trap);
        std::istringstream in;
        Out r;
        r.code = mg::wscli::run(args, o, e, in);
        r.out = o.str();
        r.err = trap.text;
        return r;
    }

    static std::size_t count(const std::string& text, const std::string& part) {
        std::size_t n = 0;
        for (auto at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) ++n;
        return n;
    }
    // The states of the parts after a stop: those the stop lists were never attempted, for this reason; all others are accepted.
    static QString statesFault(const mg::Json& j, const char* record, const std::string& reason) {
        std::size_t never = 0, accepted = 0;
        for (const auto& w : j["windows"].asArray()) {
            if (w["nothing_planned"].asBool()) continue;  // MG-3020 R6: its track rests there; counted apart, never missing
            const std::string state = w["attempt_state"].asString();
            if (state == "never_attempted" && w["not_sent_reason"].asString() == reason) ++never;
            else if (state == "accepted" && w["source_response"]["source"].asString() == "offline_engine") ++accepted;
            else return "a part is " + QString::fromStdString(w.dump());
        }
        if (accepted == 0 || never == 0 || never != j["report"][record]["remaining"].size()) return QStringLiteral("%1 accepted, %2 never attempted").arg(accepted).arg(never);
        return {};
    }
    // The text after a stop: its own list has every missing part once, the counts agree with it, and no second list follows.
    static QString textFault(const std::string& out, const std::string& first) {
        if (out.rfind(first, 0) != 0) return "it doesn't begin with the reason";
        const auto listed = count(out, "\n  section ");
        if (listed == 0 || out.find("remaining parts (" + std::to_string(listed) + "):\n") == std::string::npos) return "the list and its number differ";
        if (out.find(" accepted, 0 attempted, " + std::to_string(listed) + " never attempted") == std::string::npos) return "the counts differ from the list";
        if (out.find("never attempted: ") != std::string::npos || out.find("\n  paused: ") != std::string::npos || out.find("\n  missing: ") != std::string::npos)
            return "a part is listed twice";
        if (out.find("NOT COMPLETE, only the written parts of ") == std::string::npos) return "it reads as complete";
        return {};
    }

private slots:
    void failedStageNamesItsDrafts_data() {
        QTest::addColumn<bool>("json");
        QTest::newRow("json") << true;
        QTest::newRow("text") << false;
    }
    void failedStageNamesItsDrafts() {
        QFETCH(bool, json);
        const QString dir = makeSong(json ? "fail-json.mgworkspace" : "fail-text.mgworkspace");
        QVERIFY(!dir.isEmpty());
        const std::string mainBefore = runCli({"history", u8(dir), "--json"}).out;
        const QString connection = QStringLiteral("compose-stops-writer");
        QString held;
        LineTrap trap("orchestration: running", [&] {  // another program starts to write the song file and does not finish
            auto db = QSqlDatabase::addDatabase("QSQLITE", connection);
            db.setDatabaseName(QDir(dir).filePath("workspace.sqlite"));
            if (!db.open()) held = db.lastError().text();
            else if (QSqlQuery q(db); !q.exec("BEGIN IMMEDIATE")) held = q.lastError().text();
        });
        const Out r = compose(dir, json ? std::vector<std::string>{"--json"} : std::vector<std::string>{}, trap);
        {
            auto db = QSqlDatabase::database(connection, false);
            QSqlQuery(db).exec("ROLLBACK");
            db.close();
        }
        QSqlDatabase::removeDatabase(connection);
        QVERIFY2(trap.fired && held.isEmpty(), qPrintable(held + QString::fromStdString(r.err)));
        QVERIFY2(r.code != 0 && r.code != 9, (std::to_string(r.code) + r.out).c_str());
        std::string draft;
        if (json) {
            const mg::Json j = r.json();
            QVERIFY(!j["ok"].asBool());
            QVERIFY2(j["error"]["code"].asString().rfind("ws.", 0) == 0, r.out.substr(0, 400).c_str());
            const mg::Json& f = j["report"]["stage_failure"];
            QCOMPARE(f["stage"].asString(), std::string("orchestration"));
            QCOMPARE(f["kept"].size(), std::size_t{3});
            draft = f["kept"].asArray()[2]["branch"].asString();
        } else {
            const auto at = r.out.find("\n  rhythm: draft branch ");
            QVERIFY2(r.out.find("The compose stopped in the orchestration stage") != std::string::npos && at != std::string::npos, r.out.c_str());
            QVERIFY(r.out.find("composed \"") == std::string::npos);
            const auto from = at + std::string("\n  rhythm: draft branch ").size();
            draft = r.out.substr(from, r.out.find('\n', from) - from);
        }
        const QString midi = tmp_.filePath(json ? "json.mid" : "text.mid");
        const Out saved = runCli({"export", u8(dir), "--branch", draft, "--out", u8(midi)});
        QVERIFY2(saved.code == 0 && QFileInfo(midi).size() > 200, (saved.out + saved.err).c_str());
        QCOMPARE(runCli({"history", u8(dir), "--json"}).out, mainBefore);
    }

    void timeLimitShowsTheTimeline_data() { failedStageNamesItsDrafts_data(); }
    void timeLimitShowsTheTimeline() {
        QFETCH(bool, json);
        const QString dir = makeSong(json ? "time-json.mgworkspace" : "time-text.mgworkspace");
        QVERIFY(!dir.isEmpty());
        LineTrap trap("rhythm: running", [] { QTest::qSleep(20500); });  // past the limit, whatever the machine needed before it
        std::vector<std::string> more{"--time-limit", "20"};
        if (json) more.push_back("--json");
        const Out r = compose(dir, more, trap);
        QVERIFY2(trap.fired, r.err.c_str());
        QVERIFY2(r.code == 9, (std::to_string(r.code) + r.out.substr(0, 600)).c_str());
        if (json) {
            const mg::Json j = r.json();
            QVERIFY(j["time_stop"].asBool());
            const mg::Json& t = j["run_timeline"];
            QCOMPARE(t["schema"].asString(), std::string("mg.run_timeline/1"));
            QVERIFY(t["stopped"].asInt() > 0 && t["entries"].size() > 0);
            QCOMPARE(t["entries"].asArray()[0]["stage"].asString(), std::string("rhythm"));
            const QString fault = statesFault(j, "time_stop", "time_stop");
            QVERIFY2(fault.isEmpty(), qPrintable(fault));
            QVERIFY(!j.contains("cancelled"));
        } else {
            QVERIFY2(r.out.find("\ntimeline: 0 rejected, ") != std::string::npos && r.out.find("cascade from rhythm ") != std::string::npos, r.out.c_str());
            const QString fault = textFault(r.out, "time limit: ");
            QVERIFY2(fault.isEmpty(), qPrintable(fault + "\n" + QString::fromStdString(r.out)));
        }
    }

    void cancelNamesWhatIsLeft_data() { failedStageNamesItsDrafts_data(); }
    void cancelNamesWhatIsLeft() {
        QFETCH(bool, json);
        const QString dir = makeSong(json ? "cancel-json.mgworkspace" : "cancel-text.mgworkspace");
        QVERIFY(!dir.isEmpty());
        const std::string mainBefore = runCli({"history", u8(dir), "--json"}).out;
        LineTrap trap("rhythm: running", [] { mg::platform::StopKey::pressed(mg::platform::StopKey::Press::Key); });
        const Out r = compose(dir, json ? std::vector<std::string>{"--json"} : std::vector<std::string>{}, trap, "1");
        QVERIFY2(trap.fired, r.err.c_str());
        QVERIFY2(r.code == 5, (std::to_string(r.code) + r.out.substr(0, 600)).c_str());
        QVERIFY(r.err.find("review: running") == std::string::npos);
        std::string draft;
        if (json) {
            const mg::Json j = r.json();
            QVERIFY(!j["ok"].asBool(true) && !j["complete"].asBool(true) && j["cancelled"].asBool() && !j.contains("time_stop"));
            QCOMPARE(j["outcome"].asString(), std::string("paused"));
            const QString fault = statesFault(j, "cancel_stop", "cancel");
            QVERIFY2(fault.isEmpty(), qPrintable(fault));
            draft = j["proposal"]["branch"].asString();
        } else {
            const QString fault = textFault(r.out, "cancelled: ");
            QVERIFY2(fault.isEmpty(), qPrintable(fault + "\n" + QString::fromStdString(r.out)));
            const auto from = r.out.find("proposal on draft branch ") + 25;
            draft = r.out.substr(from, r.out.find(' ', from) - from);
        }
        const QString midi = tmp_.filePath(json ? "cancel-json.mid" : "cancel-text.mid");
        const Out saved = runCli({"export", u8(dir), "--branch", draft, "--out", u8(midi)});
        QVERIFY2(saved.code == 0 && QFileInfo(midi).size() > 200, (draft + saved.out + saved.err).c_str());
        QCOMPARE(runCli({"history", u8(dir), "--json"}).out, mainBefore);
    }
    // Every part is written, but the review the person asked for did not run.
    void cancelBeforeTheReview_data() { failedStageNamesItsDrafts_data(); }
    void cancelBeforeTheReview() {
        QFETCH(bool, json);
        const QString dir = makeSong(json ? "cancel-review-json.mgworkspace" : "cancel-review-text.mgworkspace");
        QVERIFY(!dir.isEmpty());
        LineTrap trap("orchestration: done", [] { mg::platform::StopKey::pressed(mg::platform::StopKey::Press::Key); });
        const Out r = compose(dir, json ? std::vector<std::string>{"--json"} : std::vector<std::string>{}, trap, "1");
        QVERIFY2(trap.fired && r.code == 5, (std::to_string(r.code) + r.out.substr(0, 600)).c_str());
        if (!json) {
            QVERIFY2(r.out.rfind("cancelled: the review stage did not run: the compose was cancelled\n", 0) == 0, r.out.c_str());
            QVERIFY2(r.out.find("composed \"") == std::string::npos && r.out.find("\nwhole song, review cancelled: \"") != std::string::npos, r.out.c_str());
            return;
        }
        const mg::Json j = r.json();
        QVERIFY(j["complete"].asBool() && j["cancelled"].asBool() && !j["ok"].asBool(true));
        QCOMPARE(j["report"]["critique_stop"].asString(), std::string("skipped_cancel"));
    }
    // The review has begun: the song is whole and stays, but the answer is not that of a compose that ran to its end.
    void cancelDuringTheReview_data() { failedStageNamesItsDrafts_data(); }
    void cancelDuringTheReview() {
        QFETCH(bool, json);
        const QString dir = makeSong(json ? "during-review-json.mgworkspace" : "during-review-text.mgworkspace");
        QVERIFY(!dir.isEmpty());
        LineTrap trap("review: running", [] { mg::platform::StopKey::pressed(mg::platform::StopKey::Press::Key); });
        const Out r = compose(dir, json ? std::vector<std::string>{"--json"} : std::vector<std::string>{}, trap, "1");
        QVERIFY2(trap.fired && r.code == 5, (std::to_string(r.code) + r.out.substr(0, 600)).c_str());
        if (!json) {
            QVERIFY2(r.out.rfind("cancelled: the compose was cancelled during the review; 0 of 1 review rounds ran, and the song is whole\n", 0) == 0, r.out.c_str());
            QVERIFY(r.out.find("NOT COMPLETE") == std::string::npos && r.out.find("proposal on draft branch ") != std::string::npos);
            QVERIFY2(r.out.find("composed \"") == std::string::npos && r.out.find("\nwhole song, review cancelled: \"") != std::string::npos, r.out.c_str());
            return;
        }
        const mg::Json j = r.json();
        QVERIFY(j["complete"].asBool() && j["cancelled"].asBool() && !j["ok"].asBool(true) && j["missing_parts"].asArray().empty());
        QCOMPARE(j["report"]["critique_stop"].asString(), std::string("cancelled"));
        QVERIFY(!j["proposal"]["branch"].asString().empty());
    }
    // Nobody stops it: every part is accepted, and no field or line of a stop is there.
    void wholeSongShowsNoStop_data() { failedStageNamesItsDrafts_data(); }
    void wholeSongShowsNoStop() {
        QFETCH(bool, json);
        const QString dir = makeSong(json ? "whole-json.mgworkspace" : "whole-text.mgworkspace");
        QVERIFY(!dir.isEmpty());
        LineTrap trap("never", [] {});
        const Out r = compose(dir, json ? std::vector<std::string>{"--json"} : std::vector<std::string>{}, trap);
        QVERIFY2(r.code == 0, r.out.c_str());
        if (json) {
            const mg::Json j = r.json();
            QVERIFY(j["ok"].asBool() && !j.contains("cancelled") && !j.contains("time_stop") && !j.contains("error"));
            QVERIFY(!j["windows"].asArray().empty());
            for (const auto& w : j["windows"].asArray())
                if (!w["nothing_planned"].asBool()) QCOMPARE(w["attempt_state"].asString(), std::string("accepted"));  // MG-3020 R6
        } else {
            QVERIFY2(r.out.rfind("  parts: ", 0) == 0 && r.out.find(" accepted, 0 attempted, 0 never attempted") != std::string::npos, r.out.c_str());
            QVERIFY(r.out.find("attempted: ") == std::string::npos && r.out.find("cancelled") == std::string::npos);
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_ws_cli_compose_stops, TestWsCliComposeStops)
#include "test_ws_cli_compose_stops.moc"
