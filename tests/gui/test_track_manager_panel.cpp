// MG-438 track manager panel (offscreen): every control has a spoken name; rename, move, group and instrument by
// keyboard are one undo step each and keep track identities; removal asks for confirmation (cancel = no change,
// confirm = one undo step, undo exact); locked tracks refuse with a reason; colours go to the layer model only.
#include "mg_test_main.h"
#include <algorithm>

#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "track_manager_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::string dump(const Composition& c) { return toJson(c).dump(); }
Composition song() {
    Composition c;
    const char* names[] = {"lead", "bass", "pad"};
    for (int i = 0; i < 3; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = names[i];
        t.channel = i;
        for (int n = 0; n < 3; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 240, 50 + i, 90});
        c.tracks.push_back(t);
    }
    return c;
}
int undoDepth(StudioDocument& doc) {
    int n = 0;
    while (doc.canUndo()) { doc.undo(); ++n; }
    for (int i = 0; i < n; ++i) doc.redo();
    return n;
}
std::vector<StableId> ids(const Composition& c) {
    std::vector<StableId> v;
    for (const auto& t : c.tracks) v.push_back(t.id);
    return v;
}
}  // namespace

class TestTrackManagerPanel : public QObject {
    Q_OBJECT
private slots:
    void namesAndKeyboardOrganise() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        auto layers = roll::TrackLayerModel::fromSong(doc.comp()).value();
        TrackManagerPanel panel(&doc, &layers);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        auto* list = panel.findChild<QListWidget*>("trackManagerList");
        QVERIFY(list && list->count() == 3);
        const auto before = ids(doc.comp());
        const int depth = undoDepth(doc);

        // Rename the selected track (keyboard: select row, type, Enter on the button).
        list->setFocus();
        QTest::keyClick(list, Qt::Key_End);
        QCOMPARE(list->currentRow(), 2);
        auto* name = panel.findChild<QLineEdit*>("trackManagerName");
        name->setFocus();
        name->selectAll();
        QTest::keyClicks(name, "Strings");
        auto* rename = panel.findChild<QPushButton*>("trackManagerRename");
        rename->setFocus();
        QTest::keyClick(rename, Qt::Key_Space);
        QCOMPARE(QString::fromStdString(doc.comp().tracks[2].name), QString("Strings"));

        // Move it up (keyboard), group it, change its instrument.
        auto* up = panel.findChild<QPushButton*>("trackManagerUp");
        QTest::keyClick(up, Qt::Key_Space);
        QCOMPARE(doc.comp().tracks[1].id, before[2]);
        QCOMPARE(list->currentRow(), 1);  // selection follows the track identity
        auto* group = panel.findChild<QLineEdit*>("trackManagerGroup");
        group->setText("Harmony");
        QTest::keyClick(panel.findChild<QPushButton*>("trackManagerSetGroup"), Qt::Key_Space);
        QCOMPARE(QString::fromStdString(doc.comp().tracks[1].group), QString("Harmony"));
        panel.findChild<QSpinBox*>("trackManagerProgram")->setValue(49);  // 1-based GM number
        QTest::keyClick(panel.findChild<QPushButton*>("trackManagerSetProgram"), Qt::Key_Space);
        QCOMPARE(doc.comp().tracks[1].program, 48);
        QCOMPARE(undoDepth(doc), depth + 4);
        auto sorted = ids(doc.comp());
        std::sort(sorted.begin(), sorted.end());
        QCOMPARE(sorted, before);  // no identity changed
        for (int i = 0; i < 4; ++i) doc.undo();
        QCOMPARE(dump(doc.comp()), dump(song()));
    }

    void removalNeedsConfirmation() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        auto layers = roll::TrackLayerModel::fromSong(doc.comp()).value();
        TrackManagerPanel panel(&doc, &layers);
        QString asked;
        bool answer = false;
        panel.setConfirmer([&](const QString& text) { asked = text; return answer; });
        auto* list = panel.findChild<QListWidget*>("trackManagerList");
        list->setCurrentRow(1);
        auto* remove = panel.findChild<QPushButton*>("trackManagerRemove");
        const std::string original = dump(doc.comp());
        QTest::keyClick(remove, Qt::Key_Space);  // cancel
        QVERIFY(asked.contains("'bass'") && asked.contains("3 notes"));
        QCOMPARE(dump(doc.comp()), original);
        QVERIFY(panel.statusText().contains("not removed", Qt::CaseInsensitive));
        answer = true;
        QTest::keyClick(remove, Qt::Key_Space);  // confirm
        QCOMPARE(doc.comp().tracks.size(), std::size_t(2));
        QVERIFY(panel.statusText().contains("one undo step"));
        doc.undo();
        QCOMPARE(dump(doc.comp()), original);
    }

    void lockedAndColour() {
        StudioDocument doc;
        Composition c = song();
        c.tracks[0].locked = true;
        doc.setComposition(c, "load");
        auto layers = roll::TrackLayerModel::fromSong(doc.comp()).value();
        TrackManagerPanel panel(&doc, &layers);
        int asked = 0;
        panel.setConfirmer([&](const QString&) { ++asked; return true; });
        panel.findChild<QListWidget*>("trackManagerList")->setCurrentRow(0);
        panel.findChild<QPushButton*>("trackManagerRemove")->click();
        QCOMPARE(asked, 0);  // refused before asking
        QVERIFY(panel.statusText().contains("locked"));
        QCOMPARE(doc.comp().tracks.size(), std::size_t(3));

        const std::string before = dump(doc.comp());
        auto* colour = panel.findChild<QLineEdit*>("trackManagerColor");
        colour->setText("#FEFEFE");
        panel.findChild<QPushButton*>("trackManagerSetColor")->click();
        QVERIFY(panel.statusText().contains("contrast", Qt::CaseInsensitive));
        QVERIFY(!layers.find(c.tracks[0].id)->color.has_value());
        colour->setText("#1F3A93");
        panel.findChild<QPushButton*>("trackManagerSetColor")->click();
        QCOMPARE(QString::fromStdString(*layers.find(c.tracks[0].id)->color), QString("#1F3A93"));
        QCOMPARE(dump(doc.comp()), before);  // colour never touches the song
        panel.findChild<QPushButton*>("trackManagerResetColor")->click();
        QVERIFY(!layers.find(c.tracks[0].id)->color.has_value());
    }

    void groupOfALockedTrack_data() {
        QTest::addColumn<bool>("folder");
        QTest::newRow("classic song") << false;
        QTest::newRow("song folder, stored after 500 ms") << true;
    }

    // MG-3938: the group of a locked track can be set in both kinds of song, and Undo takes it back.
    void groupOfALockedTrack() {
        QFETCH(bool, folder);
        QTemporaryDir dir;
        StudioDocument doc;
        if (folder) QVERIFY(doc.attachWorkspace(dir.path(), "Group").ok());
        Composition c = song();
        c.tracks[0].locked = true;
        QVERIFY(doc.loadSong(c, "load").ok());
        if (folder) QVERIFY(doc.setAutosaveOptions({500, 2000}).ok());
        const std::string before = dump(doc.comp());
        auto layers = roll::TrackLayerModel::fromSong(doc.comp()).value();
        TrackManagerPanel panel(&doc, &layers);
        panel.findChild<QListWidget*>("trackManagerList")->setCurrentRow(0);
        panel.findChild<QLineEdit*>("trackManagerGroup")->setText("Band");
        panel.findChild<QPushButton*>("trackManagerSetGroup")->click();
        QCOMPARE(QString::fromStdString(doc.comp().tracks[0].group), QString("Band"));
        QTRY_VERIFY_WITH_TIMEOUT(!folder || !doc.dirty(), 10000);
        QCOMPARE(QString::fromStdString(doc.comp().tracks[0].group), QString("Band"));
        doc.undo();
        QCOMPARE(dump(doc.comp()), before);
        doc.redo();
        QCOMPARE(QString::fromStdString(doc.comp().tracks[0].group), QString("Band"));
    }

    void addTrack() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        auto layers = roll::TrackLayerModel::fromSong(doc.comp()).value();
        TrackManagerPanel panel(&doc, &layers);
        const StableId next = doc.comp().nextId;
        panel.findChild<QLineEdit*>("trackManagerAddName")->setText("Choir");
        panel.findChild<QPushButton*>("trackManagerAdd")->click();
        QCOMPARE(doc.comp().tracks.size(), std::size_t(4));
        QCOMPARE(doc.comp().tracks.back().id, next);
        QCOMPARE(panel.findChild<QListWidget*>("trackManagerList")->count(), 4);
        QVERIFY(layers.find(next));  // the layer model is reconciled with the new track
    }
};

MG_QTEST_MAIN(test_track_manager_panel, TestTrackManagerPanel)
#include "test_track_manager_panel.moc"
