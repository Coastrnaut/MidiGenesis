// MG-3661: the studio's Song factory panel (offscreen). Briefs: a built pool is byte-identical to what `factory pool`
// writes, a pool with problems lists them and is not saved, an existing file is never overwritten. Sheets: the prompt
// view is the assembled outbound text byte for byte, with the twist variant named. Songs: planted records list their
// states, notes say "not listened to yet" until a person's listening note, each action adds one checked event, a run
// decision is chained and checks clean, picks are read in order, an empty folder says so. Keyboard: every button has a
// mnemonic, a tab stop and an accessible name. Synthetic data in a scratch folder; no provider, no network.
#include "mg_test_main.h"

#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QTableWidget>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <filesystem>
#include <fstream>

#include "factory_panel.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_prompt.h"
#include "midigenesis/orchestration/factory_record.h"

using namespace mg;
using namespace mg::factory;
using mg::gui::FactoryPanel;
namespace fs = std::filesystem;

namespace {

const std::string kHash(64, 'a');
const std::string kHash2(64, 'b');

Json header(const std::string& title, int cell) {
    Json h = Json::object();
    h["schema"] = kSongSchema;
    h["run_id"] = "run-panel";
    h["cell"] = cell;
    h["purpose"] = "dev";
    h["mock"] = false;
    h["build"] = JsonObject{{"version", "0.0.0-test"}, {"commit", "0000000"}};
    h["brief"] = JsonObject{{"sha256", kHash}, {"seed", "7"}, {"title", title}};
    h["prompt"] = JsonObject{{"schema", "mg.factory.prompt/1"}, {"sha256", kHash2}};
    h["arm"] = JsonObject{{"label", "cli x funk-chart3@1"}, {"route", "cli"}, {"model", "test-model"}, {"effort", "default"}, {"tools", "none"}};
    h["cli"] = JsonObject{{"version", "0.0.0"}, {"flags", JsonArray{}}, {"argv_sha256", kHash}, {"auth_mode", "subscription"}};
    h["consent"] = "consent-test-1";
    h["created"] = JsonObject{{"utc", "2026-12-17T20:00:00Z"}, {"est", "2026-12-17T15:00:00-05:00"}};
    return h;
}

EventInput ev(const std::string& kind, std::vector<std::string> files = {}) {
    EventInput e;
    e.kind = kind;
    e.authorKind = "tool";
    e.author = "test";
    e.authorVersion = "1";
    e.reason = "test";
    e.files = std::move(files);
    e.utc = "2026-12-17T20:01:00Z";
    return e;
}

void put(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

void song(const fs::path& d, const std::string& title, int cell, const std::string& state) {
    fs::create_directories(d);
    writeHeader(d.string(), header(title, cell));
    if (state.empty()) return;
    auto s = ev("send");
    s.data = JsonObject{{"attempt", "first"}, {"user_sha256", kHash}, {"system_sha256", kHash2}};
    appendEvent(d.string(), s);
    const std::string reply = "BEGIN CHART\nEND CHART\n";
    put(d / "reply.txt", reply);
    auto r = ev("result", {"reply.txt"});
    r.data = JsonObject{{"outcome", "ok"}, {"reply_sha256", sha256Hex(reply)}};
    appendEvent(d.string(), r);
    auto z = ev("state");
    z.data = JsonObject{{"value", state}, {"reasons", state == "held" ? JsonArray{Json("length 80 s")} : JsonArray{}}};
    appendEvent(d.string(), z);
}

QByteArray readAll(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll();
}

template <class W>
W* child(QWidget* w, const char* name) {
    return w->findChild<W*>(QString::fromLatin1(name));
}

}  // namespace

class TestFactoryPanel : public QObject {
    Q_OBJECT
private slots:
    void briefsBuildCheckSave();
    void poolWithProblemsIsNotSaved();
    void promptIsTheOutboundText();
    void songsNotesDecisionsPicks();
    void keyboardAndNames();
};

void TestFactoryPanel::briefsBuildCheckSave() {
    QTemporaryDir tmp;
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    panel.show();  // clicks reach only a shown widget
    QString target = tmp.filePath(QStringLiteral("pool.json"));
    panel.setFilePicker([&](const QString&, const QString&, bool save) { return save ? target : QString(); });
    auto* profile = child<QComboBox>(&panel, "factoryProfile");
    const int funk = profile->findText(QStringLiteral("funk@1"));
    QVERIFY(funk >= 0);
    profile->setCurrentIndex(funk);
    child<QSpinBox>(&panel, "factoryCount")->setValue(5);
    child<QLineEdit>(&panel, "factorySeed")->setText(QStringLiteral("7"));
    QVERIFY(!child<QPushButton>(&panel, "factorySavePool")->isEnabled());
    QTest::mouseClick(child<QPushButton>(&panel, "factoryBuild"), Qt::LeftButton);
    QVERIFY2(panel.poolChecked(), qPrintable(panel.lastStatus()));
    QVERIFY(child<QPushButton>(&panel, "factorySavePool")->isEnabled());

    auto expected = makePool("funk@1", 5, 7);
    QVERIFY(expected);
    const std::string bytes = poolToJson(expected.value()).dump(1) + "\n";  // what `factory pool` writes
    QCOMPARE(panel.poolDocument().dump(1) + "\n", bytes);
    QVERIFY(panel.savePool());
    QCOMPARE(readAll(target), QByteArray::fromStdString(bytes));
    // never overwritten
    QVERIFY(!panel.savePool());
    QVERIFY2(panel.lastStatus().startsWith(QStringLiteral("factory.exists")), qPrintable(panel.lastStatus()));
    QCOMPARE(readAll(target), QByteArray::fromStdString(bytes));
    // a bad seed is refused with its code
    child<QLineEdit>(&panel, "factorySeed")->setText(QStringLiteral("seven"));
    panel.buildPool();
    QVERIFY(panel.lastStatus().startsWith(QStringLiteral("cli.usage")));
}

void TestFactoryPanel::poolWithProblemsIsNotSaved() {
    QTemporaryDir tmp;
    auto p = makePool("funk@1", 3, 11);
    QVERIFY(p);
    Json doc = poolToJson(p.value());
    auto& briefs = doc["briefs"].mutArray();
    briefs[1] = briefs[0];  // a duplicate brief
    const QString bad = tmp.filePath(QStringLiteral("bad.json"));
    {
        QFile f(bad);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArray::fromStdString(doc.dump(1)));
    }
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    panel.show();
    const QString target = tmp.filePath(QStringLiteral("out.json"));
    panel.setFilePicker([&](const QString&, const QString&, bool save) { return save ? target : bad; });
    QTest::mouseClick(child<QPushButton>(&panel, "factoryOpenPool"), Qt::LeftButton);
    QVERIFY(!panel.poolChecked());
    QVERIFY(!panel.poolProblems().empty());
    auto* list = child<QListWidget>(&panel, "factoryPoolProblems");
    QCOMPARE(list->count(), int(panel.poolProblems().size()));
    QVERIFY(list->item(0)->text().contains(QString::fromStdString(panel.poolProblems().front().code)));
    QVERIFY(!child<QPushButton>(&panel, "factorySavePool")->isEnabled());
    QVERIFY(!panel.savePool());
    QVERIFY(!QFile::exists(target));
}

void TestFactoryPanel::promptIsTheOutboundText() {
    QTemporaryDir tmp;
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    auto* profile = child<QComboBox>(&panel, "factoryProfile");
    profile->setCurrentIndex(profile->findText(QStringLiteral("funk@1")));
    child<QSpinBox>(&panel, "factoryCount")->setValue(4);
    child<QLineEdit>(&panel, "factorySeed")->setText(QStringLiteral("3"));
    panel.buildPool();
    QVERIFY(panel.poolChecked());
    auto pool = makePool("funk@1", 4, 3);
    QVERIFY(pool);
    auto* sheets = child<QListWidget>(&panel, "factorySheets");
    auto* brief = child<QComboBox>(&panel, "factoryBriefPick");
    auto* variant = child<QLabel>(&panel, "factoryVariant");
    QCOMPARE(sheets->count(), int(builtinSheets().size()));
    QCOMPARE(brief->count(), 4);
    int shown = 0;
    for (int s = 0; s < sheets->count(); ++s) {
        sheets->setCurrentRow(s);
        for (int b = 0; b < brief->count(); ++b) {
            brief->setCurrentIndex(b);
            auto sheet = findSheet(sheets->item(s)->text().toStdString());
            QVERIFY(sheet);
            auto a = assemblePrompt(sheet.value(), pool.value().briefs[std::size_t(b)]);
            if (!a) {
                QVERIFY(panel.promptText().isEmpty());
                QVERIFY(variant->text().startsWith(QString::fromStdString(a.error().code)));
                continue;
            }
            const std::string expected = a.value().system.empty() ? a.value().user : a.value().system + "\n\n" + a.value().user;
            QCOMPARE(panel.promptText().toStdString(), expected);
            QVERIFY(variant->text().contains(QString::fromStdString(a.value().manifest["sha256"].asString())));
            if (a.value().manifest["variant"].isObject())
                QVERIFY(variant->text().contains(QString::fromStdString(a.value().manifest["variant"]["id"].asString())));
            else
                QVERIFY(variant->text().contains(QStringLiteral("no twist")));
            ++shown;
        }
    }
    QVERIFY(shown > 0);
    QVERIFY(child<QPlainTextEdit>(&panel, "factoryPrompt")->isReadOnly());
}

void TestFactoryPanel::songsNotesDecisionsPicks() {
    QTemporaryDir tmp;
    const fs::path run = fs::path(tmp.path().toStdString()) / "run";
    song(run / "cells" / "001", "First", 1, "delivered");
    song(run / "cells" / "002", "Second", 2, "held");
    song(run / "cells" / "003", "Third", 3, "");
    put(run / "0 Play first" / "picks.json",
        "{\"schema\":\"mg.factory.picks/1\",\"picks\":[{\"order\":1,\"cell\":2,\"file\":\"01 - song 0002 - Second.mid\",\"sha256\":\"" + kHash + "\"}]}");

    const QString settings = tmp.filePath(QStringLiteral("settings.ini"));
    FactoryPanel panel(nullptr, settings);
    panel.show();
    QString opened;
    panel.setFolderOpener([&](const QString& d) { opened = d; });
    panel.setRunDir(QString::fromStdString(tmp.filePath(QStringLiteral("empty")).toStdString()));
    QVERIFY(child<QLabel>(&panel, "factorySongsState")->text().contains(QStringLiteral("No song records")));
    QVERIFY(!child<QPushButton>(&panel, "factoryAddListen")->isEnabled());

    panel.setRunDir(QString::fromStdString(run.string()));
    QCOMPARE(int(panel.songs().size()), 3);
    QCOMPARE(QString::fromStdString(panel.songs()[0].state), QStringLiteral("delivered"));
    QCOMPARE(QString::fromStdString(panel.songs()[1].state), QStringLiteral("held"));
    QCOMPARE(QString::fromStdString(panel.songs()[2].state), QStringLiteral("planned"));
    auto* picks = child<QListWidget>(&panel, "factoryPicks");
    QCOMPARE(picks->count(), 1);
    QVERIFY(picks->item(0)->text().contains(QStringLiteral("cell 2")));

    // the delivered song is selected first; its notes say nobody listened yet
    QVERIFY2(panel.notesText().contains(QStringLiteral("not listened to yet")), qPrintable(panel.notesText()));
    QTest::mouseClick(child<QPushButton>(&panel, "factoryOpenFolder"), Qt::LeftButton);
    QVERIFY(opened.endsWith(QStringLiteral("001")));

    // without a name nothing is written
    const int before = panel.songs()[0].events;
    child<QPlainTextEdit>(&panel, "factoryListen")->setPlainText(QStringLiteral("the stop at bar 33 lands"));
    QVERIFY(!panel.addListeningNote());
    QVERIFY(panel.lastStatus().startsWith(QStringLiteral("factory.author")));
    QCOMPARE(checkRecord((run / "cells" / "001").string()).events, before);

    auto* author = child<QLineEdit>(&panel, "factoryAuthor");
    author->setText(QStringLiteral("Ann"));
    QVERIFY(QMetaObject::invokeMethod(author, "editingFinished"));
    QVERIFY2(panel.addListeningNote(), qPrintable(panel.lastStatus()));
    const auto after = checkRecord((run / "cells" / "001").string());
    QCOMPARE(after.events, before + 1);
    QVERIFY(after.problems.empty());
    QVERIFY(panel.notesText().contains(QStringLiteral("the stop at bar 33 lands")));
    QVERIFY(!panel.notesText().contains(QStringLiteral("not listened to yet")));
    QVERIFY(fs::exists(run / "cells" / "001" / "notes.txt"));

    // the name is kept for next time
    FactoryPanel again(nullptr, settings);
    QCOMPARE(again.author(), QStringLiteral("Ann"));

    // a run decision: one chained, checked entry by the person
    QVERIFY(!panel.recordDecision());  // empty fields refused
    child<QLineEdit>(&panel, "factoryDecisionRule")->setText(QStringLiteral("length"));
    child<QLineEdit>(&panel, "factoryDecisionValue")->setText(QStringLiteral("60"));
    child<QLineEdit>(&panel, "factoryDecisionReason")->setText(QStringLiteral("short songs are fine for this run"));
    QVERIFY2(panel.recordDecision(), qPrintable(panel.lastStatus()));
    const auto d = checkDecisions(run.string());
    QCOMPARE(d.events, 1);
    QVERIFY(d.problems.empty());

    // a record that does not check clean offers only Open record folder
    put(run / "cells" / "002" / "reply.txt", "changed\n");
    panel.refreshSongs();
    QVERIFY(!panel.songs()[1].problems.empty());
    auto* table = panel.findChild<QTableWidget*>(QStringLiteral("factorySongs"));
    table->selectRow(1);
    QVERIFY(child<QPushButton>(&panel, "factoryOpenFolder")->isEnabled());
    QVERIFY(!child<QPushButton>(&panel, "factoryAddListen")->isEnabled());
    QVERIFY(!child<QPushButton>(&panel, "factoryRebuild")->isEnabled());
    QVERIFY(panel.notesText().contains(QStringLiteral("factory.record_mismatch")));
}

void TestFactoryPanel::keyboardAndNames() {
    QTemporaryDir tmp;
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    panel.show();
    const auto buttons = panel.findChildren<QPushButton*>();
    QVERIFY(buttons.size() >= 10);
    for (auto* b : buttons) {
        QVERIFY2(!b->accessibleName().isEmpty(), qPrintable(b->objectName()));
        QVERIFY2(b->text().contains(QLatin1Char('&')), qPrintable(b->objectName()));
        QVERIFY2(b->focusPolicy() & Qt::TabFocus, qPrintable(b->objectName()));
    }
    for (auto* w : panel.findChildren<QWidget*>()) {
        if (w->objectName().startsWith(QStringLiteral("factory")) && (qobject_cast<QLineEdit*>(w) || qobject_cast<QComboBox*>(w) ||
                                                                       qobject_cast<QListWidget*>(w) || qobject_cast<QPlainTextEdit*>(w)))
            QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
    }
    // Space on the focused Build button builds the pool
    auto* profile = child<QComboBox>(&panel, "factoryProfile");
    profile->setCurrentIndex(profile->findText(QStringLiteral("funk@1")));
    child<QSpinBox>(&panel, "factoryCount")->setValue(2);
    auto* build = child<QPushButton>(&panel, "factoryBuild");
    build->setFocus();
    QTest::keyClick(build, Qt::Key_Space);
    QVERIFY2(panel.poolChecked(), qPrintable(panel.lastStatus()));
    QCOMPARE(panel.tabs()->count(), 4);
}

MG_QTEST_MAIN(test_factory_panel, TestFactoryPanel)
#include "test_factory_panel.moc"
