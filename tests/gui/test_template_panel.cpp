// MG-449 prompt template panel (offscreen): spoken names; the list equals the built-in catalogue and narrows by category
// and text; generated editors per parameter kind; the preview equals renderTemplate; Use template fills the brief panel
// exactly (description and structured fields) and only marks the attached workspace draft dirty, with no transport
// activity; a non-empty brief needs confirmation, and declining keeps it.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "brief_panel.h"
#include "document.h"
#include "midigenesis/composer/templates.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "template_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
template <class T>
T* child(QWidget& w, const char* name) {
    T* c = w.findChild<T*>(QString::fromLatin1(name));
    if (!c) qFatal("missing child %s", name);
    return c;
}
}  // namespace

class TestTemplatePanel : public QObject {
    Q_OBJECT
private slots:
    void listFilterAndNames() {
        BriefPanel brief(nullptr);
        TemplatePanel panel(&brief);
        panel.show();
        QCOMPARE(panel.listedCount(), int(composer::builtinTemplates().size()));
        auto* category = child<QComboBox>(panel, "promptTemplateCategory");
        category->setCurrentIndex(category->findData(QStringLiteral("arrangement")));
        QCOMPARE(panel.listedCount(), int(composer::filterTemplates("", composer::TemplateCategory::Arrangement).size()));
        category->setCurrentIndex(0);
        child<QLineEdit>(panel, "promptTemplateFilter")->setText(QStringLiteral("ambient"));
        QCOMPARE(panel.listedCount(), int(composer::filterTemplates("ambient").size()));
        child<QLineEdit>(panel, "promptTemplateFilter")->clear();
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        // every control, including the generated parameter editors, takes keyboard focus
        QVERIFY(panel.selectTemplate(QStringLiteral("ambient_soundscape")));
        int editors = 0;
        for (QWidget* c : panel.findChildren<QWidget*>()) {
            if (!c->objectName().startsWith(QStringLiteral("promptTemplate")) || qobject_cast<QLabel*>(c) ||
                c->objectName() == QStringLiteral("promptTemplatePanel"))
                continue;
            if (c->objectName().startsWith(QStringLiteral("promptTemplateParam_"))) ++editors;
            QVERIFY2(c->focusPolicy() & Qt::TabFocus, qPrintable(c->objectName()));
        }
        QCOMPARE(editors, 3);
    }

    void previewEqualsRender() {
        BriefPanel brief(nullptr);
        TemplatePanel panel(&brief);
        for (const auto& t : composer::builtinTemplates()) {
            QVERIFY(panel.selectTemplate(QString::fromStdString(t.id)));
            auto r = composer::renderTemplate(t, composer::defaultValues(t));
            QVERIFY(r.ok());
            QCOMPARE(panel.previewText(), QString::fromStdString(r.value().preview));
        }
        QVERIFY(panel.selectTemplate(QStringLiteral("ambient_soundscape")));
        QVERIFY(panel.setValue(QStringLiteral("mood"), QStringLiteral("dreamy")));
        QVERIFY(panel.setValue(QStringLiteral("lead"), QStringLiteral("soft bells")));
        QVERIFY(panel.setValue(QStringLiteral("length"), QStringLiteral("300")));
        const auto* t = composer::builtinTemplates().data();
        for (const auto& x : composer::builtinTemplates())
            if (x.id == "ambient_soundscape") t = &x;
        auto r = composer::renderTemplate(*t, {{"mood", "dreamy"}, {"lead", "soft bells"}, {"length", "300"}});
        QVERIFY(r.ok());
        QCOMPARE(panel.previewText(), QString::fromStdString(r.value().preview));
        // a hidden character typed into a text parameter is refused: no preview, apply disabled
        QVERIFY(panel.setValue(QStringLiteral("lead"), QString::fromUtf8("bells\xE2\x80\x8B")));
        QVERIFY(panel.previewText().isEmpty());
        QVERIFY(!panel.applyTemplate());
    }

    void applyFillsBriefOnly() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path(), "Templates").ok());
        BriefPanel brief(&doc);
        TemplatePanel panel(&brief);
        const auto counters = mg::qt::transportCounters();
        QVERIFY(panel.selectTemplate(QStringLiteral("cinematic_rise")));
        QVERIFY(panel.setValue(QStringLiteral("tempo"), QStringLiteral("100")));
        int applied = 0;
        connect(&panel, &TemplatePanel::applied, this, [&](const QString&) { ++applied; });
        QVERIFY(panel.applyTemplate());  // empty brief: no confirmation needed
        QCOMPARE(applied, 1);
        const composer::SongBrief b = brief.brief();
        QCOMPARE(QString::fromStdString(b.prompt), panel.previewText());
        QVERIFY(b.tempo && *b.tempo == 100.0);
        QVERIFY(b.genre && *b.genre == "cinematic");
        QCOMPARE(*doc.draft(QString::fromLatin1(composer::kBriefDraftKey)), QString::fromStdString(composer::canonicalBriefText(b)));
        QVERIFY(doc.checkpointView()->dirty);
        const auto after = mg::qt::transportCounters();
        QCOMPARE(after.attempts, counters.attempts);
        QCOMPARE(after.networkObjects, counters.networkObjects);
        // non-empty brief: declining the confirmation keeps it
        composer::SongBrief mine;
        mine.prompt = "My own words";
        brief.setBrief(mine);
        panel.setConfirmHook([] { return false; });
        QVERIFY(panel.selectTemplate(QStringLiteral("jazz_trio")));
        QVERIFY(!panel.applyTemplate());
        QCOMPARE(brief.brief().prompt, std::string("My own words"));
        panel.setConfirmHook([] { return true; });
        QVERIFY(panel.applyTemplate());
        QCOMPARE(QString::fromStdString(brief.brief().prompt), panel.previewText());
        QVERIFY(!brief.brief().tempo || *brief.brief().tempo == 120.0);
    }
};

MG_QTEST_MAIN(test_template_panel, TestTemplatePanel)
#include "test_template_panel.moc"
