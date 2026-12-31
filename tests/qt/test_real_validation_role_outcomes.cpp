// MG-1141 truncated role answers in the aisong command of the real_validation developer tool, driven in process with
// MOCKS ONLY: the provider adapter is the tool's scripted mock, the key file holds a fake key and every spend file is
// temporary. Nothing is sent to any provider; every result is labelled mock and is never real evidence.
// US1: a role answer cut at the output limit (half an answer or no text) is counted per role with code `truncated`;
// a context-window stop is `context_exhausted`, not truncation; all_roles_model_written is false (mocks never count);
// the exit code is unchanged. US2: every fallback is announced once as a warning. FR-007: a clean run keeps every earlier
// generation field and adds only the MG-1141 fields.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <set>

#include "../tools/real_validation.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/reply_records.h"  // MG-4907
#include "midigenesis/orchestration/role_run_report.h"  // MG-2826

using namespace mg;

namespace {
QString fakeKey() { return QStringLiteral("sk-ant-fake-mg1141-") + QString(32, QChar('0')); }
QString account() { return QStringLiteral("acct-mg1141") + QChar('@') + QStringLiteral("fixture.invalid"); }

Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}

const std::set<std::string> kEarlierGenerationKeys = {"status",     "error",        "max_calls",      "steps",
                                                     "provider_calls", "usage",     "role_order",     "per_role_calls",
                                                     "tool_decisions", "tool_calls_by_name", "tool_calls", "tool_loops",
                                                     "tool_loops_durable", "tool_loop_failures", "proposals"};
const std::set<std::string> kNewGenerationKeys = {"role_activity", "role_outcomes",      "truncated_by_role", "fallback_by_role",      "roles_truncated",
                                                 "roles_fallback",     "all_roles_answered", "all_roles_model_written", "fallback_announced",
                                                 "roles_offline_by_design", "model_written_rule",  // MG-3475
                                                 "role_summary", "work"};  // MG-2826
}  // namespace

class TestRealValidationRoleOutcomes : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanRunAddsOnlyNewFields();
    void partialCutIsAnnouncedTruncation();
    void emptyCutIsTruncation();
    void contextStopIsNotTruncation();
    void offlineByDesignRule();
    void refusedAndEmptyAnswersAreAnnounced_data();
    void refusedAndEmptyAnswersAreAnnounced();
    void replyDiagnosisInTheRecords_data();
    void replyDiagnosisInTheRecords();

private:
    QTemporaryDir dir_;
    QString keyFile_;
    Json clean_;
    int run(const QStringList& args) { return mgrv::run(QStringList{QStringLiteral("real_validation")} + args); }
    QString path(const QString& name) const { return dir_.filePath(name); }
    QStringList claude(const QString& name, const QString& script) const {
        return {"aisong", "--out", path(name), "--work", path(name + "-work"), "--provider", "claude", "--key-file", keyFile_, "--spend-file",
                path(name + "-spend.jsonl"), "--mock", "yes", "--mock-script", script};
    }
    Json result(const QString& name) const { return readJson(QDir(path(name)).filePath("result.json")); }
    // The outcome of the one role with a truncated or context-cut answer (the cut role), checked to be unique.
    Json cutOutcome(const Json& r, const std::string& code) const {
        Json found;
        int n = 0;
        for (const auto& o : r["generation"]["role_outcomes"].asArray())
            if (o["fallback_reason_code"].asString() == code) {
                found = o;
                ++n;
            }
        if (n != 1)
            qWarning("no single %s outcome: outcomes %s; tool loop failures %s; warnings %s", code.c_str(),
                     r["generation"]["role_outcomes"].dump().c_str(), r["generation"]["tool_loop_failures"].dump().c_str(),
                     r["warnings"].dump().c_str());
        return n == 1 ? found : Json();
    }
    void checkAnnounced(const Json& r) const {
        const Json& g = r["generation"];
        QCOMPARE(std::int64_t(r["warnings"].asArray().size()), g["roles_fallback"].asInt());
        QVERIFY(g["fallback_announced"].asBool());
        QVERIFY(!g["all_roles_answered"].asBool());
        QVERIFY(!g["all_roles_model_written"].asBool());
        QVERIFY(!r["final"]["all_roles_model_written"].asBool());
        for (const auto& w : r["warnings"].asArray()) QVERIFY(w.asString().rfind("offline fallback (announced): role ", 0) == 0);
    }
};

void TestRealValidationRoleOutcomes::initTestCase() {
    QVERIFY(dir_.isValid());
    keyFile_ = path("keys.txt");
    QFile f(keyFile_);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write((account() + "\n" + fakeKey() + "\n").toUtf8());
    f.close();  // flushed before the run reads it
    QCOMPARE(run(claude("clean", "ok")), 0);
    clean_ = result("clean");
    QVERIFY(clean_.isObject());
}

void TestRealValidationRoleOutcomes::cleanRunAddsOnlyNewFields() {
    const Json& g = clean_["generation"];
    std::set<std::string> keys;
    for (const auto& [k, v] : g.asObject()) keys.insert(k);
    for (const auto& k : kEarlierGenerationKeys) QVERIFY2(keys.count(k), k.c_str());
    for (const auto& k : kNewGenerationKeys) QVERIFY2(keys.count(k), k.c_str());
    for (const auto& k : keys) QVERIFY2(kEarlierGenerationKeys.count(k) || kNewGenerationKeys.count(k), k.c_str());
    const auto& activity = g["role_activity"];
    QVERIFY(activity.isObject());
    QCOMPARE(activity.asObject().size(), std::size_t(7));
    for (const auto* key : {"provider_turns", "replayed_turns", "tool_invocations", "peak_tools_offered",
                            "tool_proposals", "proposals", "proposals_dropped"})
        QVERIFY2(activity[key].isInt() && activity[key].asInt() >= 0, key);
    QCOMPARE(activity["provider_turns"].asInt(), g["provider_calls"].asInt());
    QCOMPARE(activity["replayed_turns"].asInt(), std::int64_t(0));
    QVERIFY(activity["peak_tools_offered"].asInt() <= 20);
    QVERIFY(activity["tool_proposals"].asInt() <= activity["tool_invocations"].asInt());
    QCOMPARE(g["roles_truncated"].asInt(), std::int64_t(0));
    QVERIFY(!g["role_outcomes"].asArray().empty());
    QVERIFY(!g["all_roles_model_written"].asBool());  // mocks never count as model-written
    QCOMPARE(g["model_written_rule"].asInt(), std::int64_t(2));  // MG-3475
    QCOMPARE(g["roles_offline_by_design"].dump(), std::string(R"(["revision_specialist"])"));
    QCOMPARE(std::int64_t(clean_["warnings"].asArray().size()), g["roles_fallback"].asInt());
    QCOMPARE(g["fallback_announced"].asBool(), g["roles_fallback"].asInt() > 0);
    QCOMPARE(clean_["wire_log_totals"]["results_truncated"].asInt(), std::int64_t(0));
    QCOMPARE(clean_["wire_log_totals"]["results_context_exhausted"].asInt(), std::int64_t(0));
    for (const auto& o : g["role_outcomes"].asArray()) {
        QVERIFY(!o["truncated"].asBool());
        QCOMPARE(o["fallback_reason_code"].asString().empty(), !o["fallback"].asBool());
    }
}

void TestRealValidationRoleOutcomes::partialCutIsAnnouncedTruncation() {
    QCOMPARE(run(claude("cut", "role_cut")), 0);  // exit code unchanged
    const Json r = result("cut");
    const Json& g = r["generation"];
    const Json o = cutOutcome(r, "truncated");
    QVERIFY(o.isObject());
    const std::string role = o["role"].asString();
    QVERIFY(o["truncated"].asBool() && o["fallback"].asBool());
    QCOMPARE(o["truncated_responses"].asInt(), std::int64_t(1));
    QCOMPARE(QString::fromStdString(o["stop_reason_raw"].asString()), QString("max_tokens"));
    QCOMPARE(QString::fromStdString(o["source"].asString()), QString("offline"));
    QCOMPARE(g["roles_truncated"].asInt(), std::int64_t(1));
    QCOMPARE(g["truncated_by_role"][role].asInt(), std::int64_t(1));
    QVERIFY(g["fallback_by_role"][role].asInt() >= 1);
    QCOMPARE(g["roles_fallback"].asInt(), clean_["generation"]["roles_fallback"].asInt() + 1);
    checkAnnounced(r);
    int named = 0;
    for (const auto& w : r["warnings"].asArray()) named += w.asString().rfind("offline fallback (announced): role " + role + ": ", 0) == 0 ? 1 : 0;
    QVERIFY(named >= 1);
    QCOMPARE(r["wire_log_totals"]["results_truncated"].asInt(), std::int64_t(1));
    QCOMPARE(r["wire_log_totals"]["results_truncated_by_role"][role].asInt(), std::int64_t(1));
    QCOMPARE(r["wire_log_totals"]["dispatched_without_result"].asInt(), std::int64_t(0));
    // MG-2826: the summary names the cut role, its reason, the fallback and the false aggregate.
    const std::string line = orch::shortRoleName(role) + ": truncated, fallback used";
    int lines = 0;
    for (const auto& l : g["role_summary"]["lines"].asArray()) lines += l.asString() == line ? 1 : 0;
    QCOMPARE(lines, 1);
    const std::string text = g["role_summary"]["text"].asString();
    QVERIFY(text.find(line + "; ") != std::string::npos);
    QVERIFY(text.size() > 29 && text.compare(text.size() - 29, 29, "all_roles_model_written=false") == 0);
    QVERIFY(g["work"]["roles"].isArray());
}

void TestRealValidationRoleOutcomes::emptyCutIsTruncation() {
    QCOMPARE(run(claude("empty", "role_cut_empty")), 0);
    const Json r = result("empty");
    const Json o = cutOutcome(r, "truncated");
    QVERIFY(o.isObject());
    QVERIFY(o["truncated"].asBool());
    QCOMPARE(r["generation"]["roles_truncated"].asInt(), std::int64_t(1));
    QCOMPARE(r["wire_log_totals"]["results_truncated"].asInt(), std::int64_t(1));
    checkAnnounced(r);
}

void TestRealValidationRoleOutcomes::contextStopIsNotTruncation() {
    QCOMPARE(run(claude("context", "role_context")), 0);
    const Json r = result("context");
    const Json o = cutOutcome(r, "context_exhausted");
    QVERIFY(o.isObject());
    QVERIFY(!o["truncated"].asBool() && o["fallback"].asBool());
    QCOMPARE(r["generation"]["roles_truncated"].asInt(), std::int64_t(0));
    QCOMPARE(r["wire_log_totals"]["results_truncated"].asInt(), std::int64_t(0));
    QCOMPARE(r["wire_log_totals"]["results_context_exhausted"].asInt(), std::int64_t(1));
    checkAnnounced(r);
}

// MG-3475: the rule-2 flag from planted outcomes (no run, no provider).
void TestRealValidationRoleOutcomes::offlineByDesignRule() {
    auto outcome = [](const std::string& role, const std::string& source, int calls, bool fallback) {
        orch::RoleOutcome o;
        o.role = role;
        o.stage = "review";
        o.source = source;
        o.calls = calls;
        o.fallback = fallback;
        return o;
    };
    const auto lead = outcome("lead_composer", "model", 1, false);
    const auto theorist = outcome("music_theorist", "model", 2, false);
    const auto reviser = outcome("revision_specialist", "offline", 0, false);
    QVERIFY(mgrv::allRolesModelWritten({lead, theorist, reviser}));  // AC-2: the offline-by-design role is left out
    QVERIFY(mgrv::allRolesModelWritten({lead}));
    QVERIFY(!mgrv::allRolesModelWritten({}));  // no outcomes
    QVERIFY(!mgrv::allRolesModelWritten({lead, outcome("revision_specialist", "offline", 1, false)}));  // listed, but called
    QVERIFY(!mgrv::allRolesModelWritten({lead, outcome("revision_specialist", "offline", 0, true)}));    // listed, fell back
    QVERIFY(!mgrv::allRolesModelWritten({lead, outcome("music_theorist", "offline", 0, false)}));      // not listed
    QVERIFY(!mgrv::allRolesModelWritten({lead, outcome("music_theorist", "offline", 1, true)}));       // truncated/refused/empty fallback
    QVERIFY(!mgrv::allRolesModelWritten({outcome("lead_composer", "mock", 1, false), reviser}));        // mocks never count
    QCOMPARE(mgrv::offlineByDesignRoles(), std::vector<std::string>{"revision_specialist"});
}

// MG-3475 SC-002: a refused and an empty answer (the truncated ones are above) each make the flag false, with the role and the
// reason. One role more falls back than in the clean run, and it is named with this reason.
void TestRealValidationRoleOutcomes::refusedAndEmptyAnswersAreAnnounced_data() {
    QTest::addColumn<QString>("script");
    QTest::addColumn<QString>("code");
    QTest::addColumn<int>("wanted");  // a refusal stops every further request of the run (exit 3), an empty answer doesn't
    QTest::newRow("refused") << "role_refused" << "refusal" << 3;
    QTest::newRow("empty") << "role_empty" << "invalid_answer" << 0;
}
void TestRealValidationRoleOutcomes::refusedAndEmptyAnswersAreAnnounced() {
    QFETCH(QString, script);
    QFETCH(QString, code);
    QFETCH(int, wanted);
    QCOMPARE(run(claude(script, script)), wanted);
    const Json r = result(script);
    const auto withCode = [&](const Json& of) {
        std::vector<std::string> roles;
        for (const auto& o : of["generation"]["role_outcomes"].asArray())
            if (o["fallback"].asBool() && o["fallback_reason_code"].asString() == code.toStdString()) roles.push_back(o["role"].asString());
        return roles;
    };
    const std::vector<std::string> roles = withCode(r);
    QCOMPARE(roles.size(), withCode(clean_).size() + 1);
    std::int64_t stopped = 0;  // the roles after a refusal: not asked, so they fall back too
    for (const auto& o : r["generation"]["role_outcomes"].asArray())
        if (o["fallback_reason"].asString().find("real.halted") != std::string::npos) {
            QCOMPARE(o["calls"].asInt(), std::int64_t(0));
            ++stopped;
        }
    QCOMPARE(stopped > 0, wanted == 3);
    QCOMPARE(r["generation"]["roles_fallback"].asInt(), clean_["generation"]["roles_fallback"].asInt() + 1 + stopped);
    QCOMPARE(r["generation"]["roles_truncated"].asInt(), std::int64_t(0));
    checkAnnounced(r);
    const std::string summary = r["generation"]["role_summary"]["text"].asString();
    for (const auto& role : roles) {
        QVERIFY2(summary.find(orch::shortRoleName(role) + ": " + code.toStdString() + ", fallback used") != std::string::npos, summary.c_str());
        int named = 0;
        for (const auto& w : r["warnings"].asArray()) named += w.asString().rfind("offline fallback (announced): role " + role + ": ", 0) == 0 ? 1 : 0;
        QVERIFY2(named >= 1, role.c_str());
    }
}

// MG-4907 AC-2 (backlog.mg4907.ac02): the log line of each answer and result.json carry MG-2871's diagnosis, the same as the command
// reads from the folder. Planted fault: a reply cut at the output limit reported as delivered.
void TestRealValidationRoleOutcomes::replyDiagnosisInTheRecords_data() {
    QTest::addColumn<QString>("script");
    QTest::addColumn<QString>("cause");
    QTest::addColumn<QString>("status");  // empty: not looked at
    QTest::addColumn<int>("wanted");
    QTest::newRow("half an answer") << "role_cut" << "output_limit" << "delivered_partial" << 0;
    QTest::newRow("no word") << "role_cut_empty" << "output_limit" << "no_answer" << 0;
    QTest::newRow("context window") << "role_context" << "context_exhausted" << "" << 0;
    QTest::newRow("refused") << "role_refused" << "refusal" << "no_answer" << 3;
}
void TestRealValidationRoleOutcomes::replyDiagnosisInTheRecords() {
    QFETCH(QString, script);
    QFETCH(QString, cause);
    QFETCH(QString, status);
    QFETCH(int, wanted);
    const QString name = "diagnosis-" + script;
    QCOMPARE(run(claude(name, script)), wanted);
    const Json r = result(name);
    const Json& d = r["reply_diagnosis"];
    QCOMPARE(d["schema"].asString(), std::string(orch::kReplyDiagnosisSchema));
    QVERIFY(d["mock"].asBool());
    QCOMPARE(std::int64_t(d["replies"].asArray().size()), r["wire_log_totals"]["results"].asInt());

    const auto withCause = [&](const Json& replies) {
        std::vector<Json> out;
        for (const auto& x : replies.asArray())
            if (x["cause"].asString() == cause.toStdString()) out.push_back(x);
        return out;
    };
    const auto cut = withCause(d["replies"]);
    QCOMPARE(cut.size(), std::size_t(1));
    const std::string id = cut.front()["id"].asString(), role = cut.front()["role"].asString();
    QVERIFY(!id.empty() && !role.empty() && role != "plan");
    if (!status.isEmpty()) QCOMPARE(cut.front()["status"].asString(), status.toStdString());
    QVERIFY(cut.front()["status"].asString() != "delivered");  // the planted fault
    if (script == "role_cut") QCOMPARE(cut.front()["recoverable_notes"].asString(), std::string("no"));
    QVERIFY(withCause(clean_["reply_diagnosis"]["replies"]).empty());

    // The log line has the facts and the same diagnosis.
    QFile log(QDir(path(name)).filePath("wire.jsonl"));
    QVERIFY(log.open(QIODevice::ReadOnly));
    int lines = 0;
    while (!log.atEnd()) {
        const auto l = Json::parse(log.readLine().trimmed().toStdString());
        QVERIFY(l.ok());
        if (l.value()["event"].asString() != "result") continue;
        QVERIFY(l.value()["visible_chars"].isInt() && l.value()["tools_offered"].isInt() && l.value()["diagnosis"].isObject());
        if (l.value()["id"].asString() != id) continue;
        ++lines;
        QCOMPARE(l.value()["diagnosis"]["cause"].asString(), cause.toStdString());
        QCOMPARE(l.value()["diagnosis"]["status"].asString(), cut.front()["status"].asString());
    }
    QCOMPARE(lines, 1);

    // The spend file keeps its lines: none of the new keys.
    QFile spend(path(name + "-spend.jsonl"));
    QVERIFY(spend.open(QIODevice::ReadOnly));
    const QByteArray booked = spend.readAll();
    QVERIFY(booked.contains("\"result\""));
    for (const char* key : {"visible_chars", "notes_parsed", "reasoning_reported", "diagnosis"}) QVERIFY2(!booked.contains(key), key);

    // The command reads the same from the folder, and no word of an answer is in the diagnosis.
    const auto folder = orch::readRunReplies(pathFromUtf8(path(name).toStdString()));
    QVERIFY(folder.ok());
    QCOMPARE(orch::repliesJson({folder.value()}).dump(), d.dump());
    QVERIFY(d.dump().find("Checked the song") == std::string::npos);
}

MG_QTEST_GUILESS_MAIN(test_real_validation_role_outcomes, TestRealValidationRoleOutcomes)
#include "test_real_validation_role_outcomes.moc"
