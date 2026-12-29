// MG-5292 with MG-5313: the song's list of entries can be read only up to a point, so nothing new is asked of a model. An answer that only
// the window holds stays in its box then, also when the person had let it go, and one that is on its way still arrives. Scripted models
// only: no network, no key.
#include "mg_test_main.h"

#include "mg5313_records.h"
#include "paid_answer_studio.h"

using namespace paid_answer;
using mg5313::Broken;
using mg5313::setApart;

namespace {
const QString kDispatched = QStringLiteral("toolloop.turn_dispatched");
const QString kAsked = QString::fromUtf8(orch::kLlmPlanRequestEvent);
const QString kPlanRefused = QStringLiteral("Nothing was sent: part of the song's records can't be read (ws.store.part_read).");
}  // namespace

class TestAnswerPartRead : public QObject {
    Q_OBJECT
private slots:
    // Compose with AI: the new request is refused after the question, and the answer is still here.
    void planAnswerStays() {
        QTemporaryDir d;
        Studio s(d);
        QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
        SHOWS(s.plan(), goodPlan());
        QString lost;
        setApart(s.song, kAsked, &lost);
        if (QTest::currentTestFailed()) return;
        s.planMock = std::make_shared<Mock>(std::vector{says(goodPlan())}, 1);
        Presser discard(QStringLiteral("Discard the answer"));
        {
            Broken list(s.song, lost);
            QVERIFY(list.works());
            QVERIFY(!s.flow()->askForPlan());
            QCOMPARE(s.flow()->statusText(), kPlanRefused);
            QCOMPARE(s.planMock->requests.load(), 0);
            SHOWS(s.plan(), goodPlan());
        }
        QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
        QCOMPARE(discard.asked, QStringList({kPaidQuestion, kPaidQuestion}));
        QTRY_VERIFY_WITH_TIMEOUT(s.planMock->held.load(), 60000);
        QVERIFY(!s.plan().shown());
    }

    // The Session tab: a new start is refused, and so is Resume, which asks nothing.
    void sessionAnswerStays() {
        QTemporaryDir d;
        Studio s(d);
        QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
        SHOWS(s.session(), kReadable);
        QString lost;
        setApart(s.song, kDispatched, &lost);
        if (QTest::currentTestFailed()) return;
        Presser discard(QStringLiteral("Discard the answer"));
        Broken list(s.song, lost);
        QVERIFY(list.works());
        s.mock = std::make_shared<Mock>(std::vector{says(kReadable)});
        QVERIFY(!s.run()->resumeRun(s.mock));
        QCOMPARE(discard.asked, QStringList());
        SAYS(s.run()->statusText(), QStringLiteral("ws.store.part_read"));
        SHOWS(s.session(), kReadable);
        QVERIFY(!s.start(std::make_shared<Mock>(std::vector{says(kReadable)})));
        SAYS(s.run()->statusText(), QStringLiteral("Not started: the records of an earlier AI run in this song can't be read (ws.store.part_read)"));
        QCOMPARE(s.mock->requests.load(), 0);
        SHOWS(s.session(), kReadable);
    }

    // The list breaks off while a plan request runs: its answer is stored under that request, and the plan is there to review.
    void planOnItsWayIsStored() {
        QTemporaryDir d;
        Studio s(d);
        s.brief();
        s.planMock = std::make_shared<Mock>(std::vector{says(goodPlan())}, 1, true);
        QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(s.planMock->held.load(), 60000);
        QString asked;
        setApart(s.song, kAsked, &asked);
        if (QTest::currentTestFailed()) return;
        {
            Broken list(s.song, asked);
            QVERIFY(list.works());
            s.planMock->released = true;
            s.flow()->waitForIdle();
            QTRY_VERIFY_WITH_TIMEOUT(!s.flow()->isBusy(), 60000);
            QCoreApplication::processEvents();
            QVERIFY2(s.flow()->step() == composer::AiFlowStep::Review || s.plan().shown(), qPrintable(s.flow()->statusText()));
        }
        QCOMPARE(s.planMock->requests.load(), 1);
        const QString results = QStringLiteral(" FROM events WHERE kind = '%1'").arg(QString::fromUtf8(orch::kLlmPlanResultEvent));
        QCOMPARE(mg5313::sql(s.song, "SELECT count(*)" + results).toInt(), 1);
        QVERIFY(mg5313::sql(s.song, "SELECT payload" + results).toString().contains(asked));
    }

    // The same with a request of the session, whose record can't be stored either: the words are in the box.
    void roleAnswerOnItsWayIsShown() {
        QTemporaryDir d;
        Studio s(d);
        std::unique_ptr<Broken> list;
        const bool lost = s.lose(says(kReadable), 1, kAnswered, [&] {
            QString sent;
            setApart(s.song, kDispatched, &sent);
            if (!QTest::currentTestFailed()) list = std::make_unique<Broken>(s.song, sent);
        });
        QVERIFY2(lost && list && list->works(), qPrintable(s.run()->statusText()));
        SHOWS(s.session(), kReadable);
        SAYS(s.run()->statusText(), QStringLiteral("could not be stored in the song, so nothing more was sent."));
    }
};

MG_QTEST_MAIN(test_answer_part_read, TestAnswerPartRead)
#include "test_answer_part_read.moc"
