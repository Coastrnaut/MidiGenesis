// MG-4175 (spec specs/4175-mg-4175-damaged-preference-event): one damaged stored choice does not block a task's
// preferences for good. On the person's way, the preference panel (offscreen):
//   - two readable choices and one damaged entry (choice "maybe") of the task, and one damaged entry of another task:
//     the list shows the 2 choices and one last line naming the task's damaged entry (not the other task's); the summary
//     counts 2 and names it; a new choice is counted (3).
//   - a confirmed reset asks about 3 choices and 1 stored choice that could not be read, says it retired both, and leaves
//     the list and the summary empty; its record carries retired_damaged 1.
//   - a task whose only entry after the reset is damaged can still be reset; afterwards the entry is not named.
//   - nothing is deleted: the store grows only by the reset records, and the damaged entries stay with their payload.
//   - a reset of a task without damaged entries is written as before (no retired_damaged).
// judgeLeftOut() and judgeReset() are the acceptance. Planted fault (SC-004): what the reading before MG-4175 shows (the
// list "Choices could not be read: ...", the reset refused as orch.preference.noop) must fail both.
#include "mg_test_main.h"
#include <QPushButton>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/core/json.h"
#include "preference_feedback_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {

// The list and the summary with the damaged entry left out and named: "" when they hold.
QString judgeLeftOut(const QStringList& lines, const QString& summary, int choices, const QString& damagedId, const QString& otherId) {
    if (lines.size() != choices + 1) return QString("want %1 choice lines and 1 left-out line, got: %2").arg(choices).arg(lines.join(" | "));
    for (int i = 0; i < choices; ++i)
        if (!lines[i].startsWith("Preferred") && !lines[i].startsWith("No preference")) return "not a choice line: " + lines[i];
    const QString last = lines.back();
    if (!last.startsWith("Left out: 1 stored choice(s) of this task could not be read (") || !last.contains(damagedId))
        return "the last line does not name the damaged entry: " + last;
    if (last.contains(otherId)) return "the last line names another task's entry: " + last;
    if (!summary.startsWith(QString::number(choices) + " choice(s) recorded by you")) return "the summary does not count the choices: " + summary;
    if (!summary.contains("1 stored choice(s) could not be read and are left out: " + damagedId + ".")) return "the summary does not name it: " + summary;
    return {};
}

// A confirmed reset with damaged entries: "" when it holds.
QString judgeReset(bool done, const QString& status, const QString& question, int choices, int damaged) {
    if (!done) return "the reset was refused: " + status;
    if (!question.contains(QString("Reset your %1 recorded choice(s) and %2 stored choice(s) that could not be read").arg(choices).arg(damaged)))
        return "the question does not count both: " + question;
    if (!status.startsWith(QString("%1 choice(s) and %2 stored choice(s) that could not be read no longer used").arg(choices).arg(damaged)))
        return "the status does not name both: " + status;
    return {};
}

std::string appendDamaged(ws::MemoryWorkspaceStore& store, ws::IdGenerator& ids, const std::string& subject, const std::string& a,
                          const std::string& b, std::int64_t at) {
    Json p = Json::object();
    p["schema"] = Json(kPreferenceEventSchema);
    p["first"] = Json(a);
    p["second"] = Json(b);
    p["choice"] = Json("maybe");
    p["reason"] = Json("");
    p["actor"] = Json("user");
    const auto id = ids.next<ws::IdKind::Event>().take();
    auto tx = store.write().take();
    if (!tx->appendEvent(ws::EventRecord{id, kPreferenceEvent, subject, p.dump(), ws::UtcTime{at}}).ok()) return {};
    if (!tx->commit().ok()) return {};
    return id.str();
}

std::size_t eventCount(ws::MemoryWorkspaceStore& store) { return store.read().take()->events(1000000).take().size(); }

// The payload of the newest reset record of the subject.
Json lastResetPayload(ws::MemoryWorkspaceStore& store, const std::string& subject) {
    for (const auto& e : store.read().take()->events(1000000).take())  // newest first
        if (e.kind == kPreferenceResetEvent && e.subject.value_or("") == subject) return Json::parse(e.payload).take();
    return Json();
}

bool stillStored(ws::MemoryWorkspaceStore& store, const std::string& id) {
    for (const auto& e : store.read().take()->events(1000000).take())
        if (e.id.str() == id) return Json::parse(e.payload).take()["choice"].asString() == "maybe";
    return false;
}

}  // namespace

class TestMg4175DamagedPreference : public QObject {
    Q_OBJECT
private slots:
    void damagedEntryIsLeftOutAndReset() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "prefer", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();
        const std::string task = c1.record.task.str();

        PreferenceFeedbackPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.setTaskOf(QString::fromStdString(c1.recordHash)));
        panel.setPair(0, 1);
        QVERIFY(panel.choose(PreferenceChoice::First));
        // the damaged entry sits between the two readable choices; another task has one too
        const QString damagedId = QString::fromStdString(appendDamaged(store, ids, task, c1.recordHash, c2.recordHash, 1700000000100));
        const QString otherId = QString::fromStdString(appendDamaged(store, ids, "task-other", c1.recordHash, c2.recordHash, 1700000000200));
        QVERIFY(!damagedId.isEmpty() && !otherId.isEmpty());
        QVERIFY(panel.choose(PreferenceChoice::NoPreference));  // refreshes the list after the damaged entry

        // Story 1: left out and named; the others count.
        QString why = judgeLeftOut(panel.choiceLines(), panel.summaryText(), 2, damagedId, otherId);
        QVERIFY2(why.isEmpty(), qPrintable(why));
        QVERIFY(panel.choose(PreferenceChoice::Second));
        why = judgeLeftOut(panel.choiceLines(), panel.summaryText(), 3, damagedId, otherId);
        QVERIFY2(why.isEmpty(), qPrintable(why));
        // planted (SC-004): the reading before MG-4175 stops at the damaged entry
        const QStringList plantedLines{"Choices could not be read: a stored choice is not readable"};
        QVERIFY(!judgeLeftOut(plantedLines, "Summary unavailable: a stored choice is not readable", 3, damagedId, otherId).isEmpty());

        // Story 2: the reset retires both; story 3: nothing is deleted.
        const std::size_t eventsBefore = eventCount(store);
        QString asked;
        panel.setResetConfirmation([&](const QString& q) { asked = q; return true; });
        const bool done = panel.reset();
        why = judgeReset(done, panel.statusText(), asked, 3, 1);
        QVERIFY2(why.isEmpty(), qPrintable(why));
        QVERIFY(!judgeReset(false, "Not reset: there are no choices to reset for this task", asked, 3, 1).isEmpty());  // planted
        QCOMPARE(panel.choiceLines().size(), 0);
        QVERIFY2(panel.summaryText().startsWith("0 choice(s)") && !panel.summaryText().contains("could not be read"), qPrintable(panel.summaryText()));
        QCOMPARE(eventCount(store), eventsBefore + 1);
        const Json first = lastResetPayload(store, task);
        QCOMPARE(first["retired"].asInt(), std::int64_t(3));
        QCOMPARE(first["retired_damaged"].asInt(), std::int64_t(1));
        QVERIFY(stillStored(store, damagedId.toStdString()) && stillStored(store, otherId.toStdString()));

        // A task whose only entry after the reset is damaged is still reset, and the entry is then not named.
        const QString onlyId = QString::fromStdString(appendDamaged(store, ids, task, c1.recordHash, c2.recordHash, 1700000000300));
        QVERIFY(panel.setTaskOf(QString::fromStdString(c1.recordHash)));  // re-reads the task
        QCOMPARE(panel.choiceLines().size(), 1);
        QVERIFY(panel.choiceLines().front().contains(onlyId));
        const std::size_t beforeSecond = eventCount(store);  // the damaged entry just appended is an event of its own
        asked.clear();
        QVERIFY2(panel.reset(), qPrintable(panel.statusText()));
        QVERIFY2(asked.contains("Reset your 0 recorded choice(s) and 1 stored choice(s) that could not be read"), qPrintable(asked));
        QCOMPARE(panel.choiceLines().size(), 0);
        QCOMPARE(eventCount(store), beforeSecond + 1);
        QVERIFY(stillStored(store, onlyId.toStdString()));
        // ... and with nothing after the latest reset there is nothing to reset.
        QVERIFY(!panel.reset());
        QCOMPARE(eventCount(store), beforeSecond + 1);

        // SC-005: a reset without damaged entries is written as before.
        QVERIFY(panel.choose(PreferenceChoice::First));
        QCOMPARE(panel.choiceLines().size(), 1);
        QVERIFY(panel.reset());
        QVERIFY2(panel.statusText().startsWith("1 choice(s) no longer used."), qPrintable(panel.statusText()));
        const Json plain = lastResetPayload(store, task);
        QCOMPARE(plain["retired"].asInt(), std::int64_t(1));
        QVERIFY(!plain.contains("retired_damaged"));
        QVERIFY(store.read().take()->attemptsForSession(sid).take().empty());  // nothing sent anywhere
    }
};

MG_QTEST_MAIN(test_mg4175_damaged_preference, TestMg4175DamagedPreference)
#include "test_mg4175_damaged_preference.moc"
