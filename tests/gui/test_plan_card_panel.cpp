// MG-451 plan card panel (offscreen, real SQLite workspace in a temporary folder): spoken names and keyboard focus; the
// stored plan of the current version is shown with its source; a preview from the brief panel says it is a preview;
// the advanced view is read-only and equals the canonical MGL text of the shown plan, which parses back to the same
// document; showing, previewing and toggling change neither the revision token nor the checkpoints, and send nothing.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "brief_panel.h"
#include "document.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/service.h"
#include "plan_card_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
template <class T>
T* child(QWidget& w, const char* name) {
    T* c = w.findChild<T*>(QString::fromLatin1(name));
    if (!c) qFatal("missing child %s", name);
    return c;
}
const char* kPlan = "MGL 1\nCOMPOSITION \"Panel plan\"\nKEY A_MINOR\nTEMPO 96\nSECTION A 8 BARS { TYPE VERSE }\n"
                    "SECTION B 8 BARS { TYPE CHORUS }\nHARMONY main { Am | F | C | G }\nTRACK BASS { ENGINE bass_octave; ROLE BASS }\n";
}  // namespace

class TestPlanCardPanel : public QObject {
    Q_OBJECT
private slots:
    void storedPreviewAndAdvanced() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path(), "Plan card").ok());
        // store a plan on the head version (as the MGL compile path would)
        auto* svc = doc.workspaceService();
        auto snap = svc->snapshot(doc.bridge()->branch());
        QVERIFY(snap.ok());
        auto parsed = mgl::parseText(kPlan);
        QVERIFY(parsed.ok());
        ws::RevisionEnvelope env = snap.value().envelope;
        env.planState = ws::PlanState::Attached;
        env.plan = *parsed.document;
        ws::ChangeRequest req;
        req.branch = doc.bridge()->branch();
        req.baseToken = snap.value().token.str();
        req.proposed = env;
        req.kind = ws::ChangeKind::MglCompile;
        req.reason = "test plan";
        QVERIFY(svc->commit(req, ws::Actor::user()).ok());

        BriefPanel brief(&doc);
        composer::SongBrief b;
        b.genre = "cinematic";
        b.durationSeconds = 120;
        brief.setBrief(b);
        PlanCardPanel panel(&doc, &brief);
        panel.show();
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        for (QWidget* c : panel.findChildren<QWidget*>()) {
            if (!c->objectName().startsWith(QStringLiteral("planCard")) || qobject_cast<QLabel*>(c) ||
                c->objectName() == QStringLiteral("planCardPanel"))
                continue;
            QVERIFY2(c->focusPolicy() & Qt::TabFocus, qPrintable(c->objectName()));
        }

        auto head = svc->snapshot(doc.bridge()->branch());
        const QString token = QString::fromStdString(head.value().token.str());
        const auto checkpoints = doc.checkpointView()->checkpoints;
        const auto counters = mg::qt::transportCounters();

        QVERIFY(panel.showStoredPlan());
        QVERIFY(panel.sourceText().contains(QStringLiteral("accepted")));
        QVERIFY(panel.cardText().contains(QStringLiteral("2 sections, 16 bars")));
        QVERIFY(panel.cardText().contains(QStringLiteral("| Am | F | C | G |")));
        auto canonical = mgl::formatText(*parsed.document);
        QVERIFY(canonical.ok());
        QCOMPARE(panel.advancedText(), QString::fromStdString(*canonical.text));
        auto back = mgl::parseText(panel.advancedText().toStdString());
        QVERIFY(back.ok() && mgl::sameAst(*back.document, *parsed.document));
        QVERIFY(child<QPlainTextEdit>(panel, "planCardMgl")->isReadOnly());
        QVERIFY(child<QPlainTextEdit>(panel, "planCardText")->isReadOnly());
        QVERIFY(!child<QPlainTextEdit>(panel, "planCardMgl")->isVisible());
        QTest::mouseClick(child<QCheckBox>(panel, "planCardAdvanced"), Qt::LeftButton);
        QVERIFY(child<QPlainTextEdit>(panel, "planCardMgl")->isVisible());

        QTest::mouseClick(child<QPushButton>(panel, "planCardPreview"), Qt::LeftButton);
        QVERIFY(panel.sourceText().contains(QStringLiteral("preview")));
        QVERIFY(panel.card() && panel.card()->source == composer::PlanSource::Preview);
        auto previewBack = mgl::parseText(panel.advancedText().toStdString());
        QVERIFY(previewBack.ok() && composer::advancedMatches(*panel.card(), *previewBack.document));

        QVERIFY(panel.showStoredPlan());
        auto after = svc->snapshot(doc.bridge()->branch());
        QCOMPARE(QString::fromStdString(after.value().token.str()), token);
        QCOMPARE(doc.checkpointView()->checkpoints, checkpoints);
        const auto c2 = mg::qt::transportCounters();
        QCOMPARE(c2.attempts, counters.attempts);
        QCOMPARE(c2.networkObjects, counters.networkObjects);
    }

    void noWorkspaceOrPlan() {
        StudioDocument legacy;
        PlanCardPanel panel(&legacy, nullptr);
        QVERIFY(!panel.showStoredPlan());
        QVERIFY(panel.sourceText().contains(QStringLiteral("No song workspace")));
        QVERIFY(!panel.previewFromBrief());
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path(), "Empty").ok());
        BriefPanel brief(&doc);
        PlanCardPanel p2(&doc, &brief);
        QVERIFY(!p2.showStoredPlan());
        QVERIFY(p2.sourceText().contains(QStringLiteral("no plan yet")));
        QVERIFY(!p2.previewFromBrief());  // empty brief
        QVERIFY(p2.sourceText().contains(QStringLiteral("No preview")));
    }
};

MG_QTEST_MAIN(test_plan_card_panel, TestPlanCardPanel)
#include "test_plan_card_panel.moc"
