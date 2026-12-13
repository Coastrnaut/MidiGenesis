// MG-437 section editing panel (offscreen): every control has a spoken name; preview then commit by keyboard is one
// undo step equal to the preview; a document change invalidates the preview; a refused (locked) preview keeps commit
// disabled and the song unchanged.
#include "mg_test_main.h"
#include <QComboBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "section_edit_panel.h"
#include "midigenesis/arrange/section_edit.h"

using namespace mg;
using namespace mg::gui;

namespace {
bool same(const Composition& a, const Composition& b) { return toJson(a).dump() == toJson(b).dump(); }
Composition song() {
    Composition c;
    const char* labels[] = {"intro", "verse", "chorus"};
    for (int i = 0; i < 3; ++i) {
        Section s;
        s.label = labels[i];
        s.startBar = i * 2;
        s.bars = 2;
        c.sections.push_back(s);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    for (int b = 0; b < 6; ++b) t.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 60 + b, 90});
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

class TestSectionEditPanel : public QObject {
    Q_OBJECT
private slots:
    void namesAndKeyboardCommit() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        SectionEditPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        auto* section = panel.findChild<QComboBox*>("sectionEditSection");
        auto* target = panel.findChild<QComboBox*>("sectionEditTarget");
        auto* preview = panel.findChild<QPushButton*>("sectionEditPreview");
        auto* commit = panel.findChild<QPushButton*>("sectionEditCommit");
        QVERIFY(section && target && preview && commit);
        QCOMPARE(section->count(), 3);
        QCOMPARE(target->count(), 4);  // before each section + after the last
        QVERIFY(!commit->isEnabled());

        const int depth = undoDepth(doc);  // before the preview: undo/redo are document changes that invalidate it
        // Keyboard: chorus (index 2) before verse (index 1).
        section->setFocus();
        QTest::keyClick(section, Qt::Key_End);
        QCOMPARE(section->currentIndex(), 2);
        target->setFocus();
        QTest::keyClick(target, Qt::Key_Home);
        QTest::keyClick(target, Qt::Key_Down);
        QCOMPARE(target->currentIndex(), 1);
        preview->setFocus();
        QTest::keyClick(preview, Qt::Key_Space);
        QVERIFY(panel.hasValidPreview());
        QVERIFY(commit->isEnabled());
        QVERIFY(panel.summaryText().contains("Move section 'chorus' before 'verse'"));

        const Composition before = doc.comp();
        const auto expected = arrange::previewSectionEdit(before, panel.request());
        QVERIFY(expected.ok());
        commit->setFocus();
        QTest::keyClick(commit, Qt::Key_Space);
        QVERIFY2(same(doc.comp(), expected->result), qPrintable(panel.statusText()));
        QVERIFY(panel.statusText().contains("one undo step"));
        QVERIFY(!commit->isEnabled());
        QCOMPARE(undoDepth(doc), depth + 1);
        doc.undo();
        QVERIFY(same(doc.comp(), before));
    }

    void documentChangeInvalidatesPreview() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        SectionEditPanel panel(&doc);
        panel.findChild<QComboBox*>("sectionEditOperation")->setCurrentIndex(1);  // duplicate
        QVERIFY(panel.preview());
        QVERIFY(doc.apply("velocity", [](Composition& c) { c.tracks[0].notes[0].velocity = 10; return okStatus(); }));
        QVERIFY(!panel.hasValidPreview());
        QVERIFY(!panel.findChild<QPushButton*>("sectionEditCommit")->isEnabled());
        const Composition now = doc.comp();
        QVERIFY(!panel.commit());
        QVERIFY(same(doc.comp(), now));
    }

    void lockedPreviewRefused() {
        StudioDocument doc;
        Composition c = song();
        c.tracks[0].locked = true;
        doc.setComposition(c, "load");
        SectionEditPanel panel(&doc);
        panel.setSection(2);
        panel.findChild<QComboBox*>("sectionEditTarget")->setCurrentIndex(0);
        QVERIFY(!panel.preview());
        QVERIFY(panel.summaryText().contains("section.locked"));
        QVERIFY(panel.summaryText().contains("'lead'"));
        QVERIFY(!panel.findChild<QPushButton*>("sectionEditCommit")->isEnabled());
        QVERIFY(same(doc.comp(), c));
        // Markers only: allowed with the locked track.
        panel.findChild<QComboBox*>("sectionEditNotePolicy")->setCurrentIndex(1);
        QVERIFY(panel.preview());
        QVERIFY(panel.commit());
        QVERIFY(doc.comp().tracks == c.tracks);
        QCOMPARE(QString::fromStdString(doc.comp().sections[0].label), QString("chorus"));
    }

    // MG-2936: only the drums are locked; a duplicate would move their later notes.
    void duplicateWithLockedDrums() {
        Composition c = song();
        Track drums;
        drums.id = c.allocateId();
        drums.name = "Kit";
        drums.role = TrackRole::Drums;
        drums.channel = 9;
        for (int b = 0; b < 6; ++b) drums.notes.push_back({c.allocateId(), Tick(b) * 1920, 240, 36, 100});
        drums.locked = true;
        c.tracks.push_back(drums);
        {
            StudioDocument doc;
            doc.setComposition(c, "load");
            const int depth = undoDepth(doc);
            SectionEditPanel panel(&doc);
            panel.findChild<QComboBox*>("sectionEditOperation")->setCurrentIndex(1);  // duplicate after itself
            panel.setSection(1);
            QVERIFY(!panel.preview());
            QVERIFY(!panel.hasValidPreview());
            QVERIFY(panel.summaryText().contains("section.locked"));
            QVERIFY2(panel.summaryText().contains("'Kit'"), qPrintable(panel.summaryText()));
            QVERIFY2(!panel.summaryText().contains("'lead'"), qPrintable(panel.summaryText()));
            QVERIFY(!panel.findChild<QPushButton*>("sectionEditCommit")->isEnabled());
            QVERIFY(!panel.commit());
            QVERIFY(same(doc.comp(), c));
            // Notes stay in place: allowed, and no note of any track changes.
            panel.findChild<QComboBox*>("sectionEditNotePolicy")->setCurrentIndex(1);
            QVERIFY(panel.preview());
            QVERIFY(same(doc.comp(), c));
            QVERIFY(panel.commit());
            QVERIFY(doc.comp().tracks == c.tracks);
            QCOMPARE(doc.comp().sections.size(), std::size_t(4));
            QCOMPARE(undoDepth(doc), depth + 1);  // the refused preview and the refused commit added nothing
        }
        // Without the lock: the preview changes nothing until Commit, which is one undo step.
        c.tracks[1].locked = false;
        StudioDocument doc;
        doc.setComposition(c, "load");
        const int depth = undoDepth(doc);
        const QString revision = doc.revisionToken();
        SectionEditPanel panel(&doc);
        panel.findChild<QComboBox*>("sectionEditOperation")->setCurrentIndex(1);
        panel.setSection(1);
        QVERIFY(panel.preview());
        QVERIFY(same(doc.comp(), c));
        QCOMPARE(doc.revisionToken(), revision);
        QVERIFY(panel.commit());
        QCOMPARE(doc.comp().tracks[1].notes.size(), c.tracks[1].notes.size() + 2);  // the two bars of the section again
        QCOMPARE(undoDepth(doc), depth + 1);
    }

    // MG-1160: delete is one undo step that brings everything back; the only section cannot be deleted.
    void deleteAndUndo() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        const Composition before = doc.comp();
        const int depth = undoDepth(doc);
        SectionEditPanel panel(&doc);
        auto* op = panel.findChild<QComboBox*>("sectionEditOperation");
        auto* notes = panel.findChild<QComboBox*>("sectionEditNotePolicy");
        notes->setCurrentIndex(1);  // "stay in place" from an earlier edit does not matter for a delete
        op->setCurrentIndex(op->findText(QStringLiteral("Delete with its bars")));
        panel.setSection(1);
        QVERIFY(!notes->isEnabled());
        QVERIFY(!panel.findChild<QComboBox*>("sectionEditHarmonyPolicy")->isEnabled());
        QVERIFY(!panel.findChild<QComboBox*>("sectionEditTarget")->isEnabled());
        QVERIFY(!panel.findChild<QSpinBox*>("sectionEditValue")->isEnabled());
        QVERIFY2(panel.preview(), qPrintable(panel.summaryText()));
        QVERIFY(panel.summaryText().contains("Delete section 'verse'"));
        QVERIFY(same(doc.comp(), before));
        QVERIFY(panel.commit());
        QCOMPARE(doc.comp().sections.size(), std::size_t(2));
        QCOMPARE(doc.comp().tracks[0].notes.size(), std::size_t(4));
        QCOMPARE(undoDepth(doc), depth + 1);
        doc.undo();
        QVERIFY(same(doc.comp(), before));
        doc.redo();
        panel.setSection(0);
        QVERIFY(panel.preview());
        QVERIFY(panel.commit());
        const Composition last = doc.comp();
        QVERIFY(!panel.preview());
        QVERIFY(panel.summaryText().contains("section.last_section"));
        QVERIFY(same(doc.comp(), last));
    }

    void resizeAndSplitUseBars() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        SectionEditPanel panel(&doc);
        panel.findChild<QComboBox*>("sectionEditOperation")->setCurrentIndex(3);  // split
        auto* bars = panel.findChild<QSpinBox*>("sectionEditValue");
        QVERIFY(bars->isEnabled());
        QVERIFY(!panel.findChild<QComboBox*>("sectionEditNotePolicy")->isEnabled());
        bars->setValue(1);
        QVERIFY(panel.preview());
        QVERIFY(panel.commit());
        QCOMPARE(doc.comp().sections.size(), std::size_t(4));
        QCOMPARE(panel.findChild<QComboBox*>("sectionEditSection")->count(), 4);
    }
};

MG_QTEST_MAIN(test_section_edit_panel, TestSectionEditPanel)
#include "test_section_edit_panel.moc"
