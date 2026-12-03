// MG-442 arrangement template panel (offscreen): spoken names on every control; the list equals the catalog and the
// filter/family narrow it; detail and preview text; Create alternative never changes the open song: legacy mode writes a
// new file and refuses an existing one, attached mode stores an alternative branch while the main head token stays the
// same; a stale preview is refused and refreshed; locked material disables creation.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "arrangement_template_panel.h"
#include "document.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::string dump(const Composition& c) { return toJson(c).dump(); }
Composition song() {
    Composition c;
    const char* types[] = {"intro", "verse", "chorus", "outro"};
    for (int i = 0; i < 4; ++i) {
        Section s;
        s.label = types[i];
        s.type = types[i];
        s.startBar = i * 2;
        s.bars = 2;
        s.energy = 0.2 * (i + 1);
        c.sections.push_back(s);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    t.role = TrackRole::Lead;
    for (int b = 0; b < 8; ++b) t.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 60 + b, 80});
    c.tracks.push_back(t);
    return c;
}
int undoDepth(StudioDocument& doc) {
    int n = 0;
    while (doc.canUndo()) { doc.undo(); ++n; }
    for (int i = 0; i < n; ++i) doc.redo();
    return n;
}
}  // namespace

class TestArrangementTemplatePanel : public QObject {
    Q_OBJECT
private slots:
    void browseAndNames() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        ArrangementTemplatePanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.listedCount(), int(gen::arrangementTemplates().size()));
        auto* filter = panel.findChild<QLineEdit*>("templateFilter");
        filter->setFocus();
        QTest::keyClicks(filter, "pop");
        QCOMPARE(panel.listedCount(), int(arrange::filterTemplates("pop").size()));
        QVERIFY(panel.listedCount() > 0);
        filter->clear();
        auto* family = panel.findChild<QComboBox*>("templateFamily");
        family->setCurrentIndex(1);
        QCOMPARE(panel.listedCount(), int(arrange::filterTemplates("", family->currentData().toString().toStdString()).size()));
        family->setCurrentIndex(0);
        QVERIFY(panel.selectTemplate("pop"));
        QVERIFY(panel.detailText().contains("Total:"));
        QVERIFY(panel.previewText().contains("The open song is not changed"));
        // keyboard reaches every control
        for (const char* name : {"templateFilter", "templateFamily", "templateList", "templateApplyRoles", "templateCreate"}) {
            auto* w = panel.findChild<QWidget*>(name);
            QVERIFY2(w && w->focusPolicy() != Qt::NoFocus, name);
        }
    }

    void legacyFileNeverOverwrites() {
        QTemporaryDir dir;
        StudioDocument doc;
        doc.setComposition(song(), "load");
        const QString open = dir.filePath("song.mgproj");
        QVERIFY(doc.save(open).ok());
        const std::string before = dump(doc.comp());
        const int depth = undoDepth(doc);
        const QString token = doc.revisionToken();
        ArrangementTemplatePanel panel(&doc);
        QVERIFY(panel.selectTemplate("pop"));
        QVERIFY(!panel.createAlternative(open));
        QVERIFY(panel.statusText().contains("never written over"));
        const QString alt = dir.filePath("alt.mgproj");
        QVERIFY(panel.createAlternative(alt));
        QVERIFY(QFile::exists(alt));
        QVERIFY(panel.statusText().contains("open song is unchanged"));
        QCOMPARE(dump(doc.comp()), before);
        QCOMPARE(doc.revisionToken(), token);  // nothing was committed to the open song
        QCOMPARE(undoDepth(doc), depth);        // and its undo history is unchanged
        QVERIFY(!panel.createAlternative(alt));  // exists now
        auto loaded = loadProject(alt.toStdString());
        QVERIFY(loaded.ok());
        QCOMPARE(loaded->metadata.at("arrangement.template"), std::string("pop"));
    }

    void stalePreviewAndLocks() {
        QTemporaryDir dir;
        StudioDocument doc;
        doc.setComposition(song(), "load");
        ArrangementTemplatePanel panel(&doc);
        QVERIFY(panel.selectTemplate("pop"));
        // a change after the preview: the panel re-previews on change, so storing still matches the current song
        QVERIFY(doc.apply("tweak", [](Composition& c) {
            c.tracks[0].notes[0].velocity = 90;
            return okStatus();
        }));
        QVERIFY(panel.createAlternative(dir.filePath("a.mgproj")));
        Composition locked = song();
        locked.tracks[0].locked = true;
        doc.setComposition(locked, "lock");
        QVERIFY(!panel.findChild<QPushButton*>("templateCreate")->isEnabled());
        QVERIFY(panel.previewText().contains("Locked material would change"));
        QVERIFY(!panel.createAlternative(dir.filePath("b.mgproj")));
        QVERIFY(panel.statusText().contains("locked"));
        QVERIFY(!QFile::exists(dir.filePath("b.mgproj")));
    }

    void attachedCreatesAlternativeBranch() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        QVERIFY(doc.apply("seed", [](Composition& c) {
            c = song();
            return okStatus();
        }));
        const QString token = doc.revisionToken();
        const std::string before = dump(doc.comp());
        ArrangementTemplatePanel panel(&doc);
        QVERIFY(panel.selectTemplate("pop"));
        QVERIFY2(panel.createAlternative(), qPrintable(panel.statusText()));
        QVERIFY(panel.lastBranch().startsWith("template/pop-"));
        QCOMPARE(doc.revisionToken(), token);
        QCOMPARE(dump(doc.comp()), before);
        auto snap = doc.workspaceService()->snapshot("main");
        QVERIFY(snap.ok());
        QCOMPARE(QString::fromStdString(snap->token.str()), token);
        auto alt = doc.workspaceService()->snapshot(panel.lastBranch().toStdString());
        QVERIFY(alt.ok());
        QCOMPARE(alt->branch.kind, ws::BranchKind::Alternative);
        QCOMPARE(alt->revision.author, std::string("user"));
        QVERIFY(panel.createAlternative());
        QVERIFY(panel.lastBranch().endsWith("-2"));
    }
};

MG_QTEST_MAIN(test_arrangement_template_panel, TestArrangementTemplatePanel)
#include "test_arrangement_template_panel.moc"
