// MG-3661: the studio's Song factory panel (offscreen). Briefs: a built pool is byte-identical to what `factory pool`
// writes, a pool with problems lists them and is not saved, an existing file is never overwritten. Sheets: the prompt
// view is the assembled outbound text byte for byte, with the twist variant named. Songs: planted records list their
// states, notes say "not listened to yet" until a person's listening note, each action adds one checked event, a run
// decision is chained and checks clean, picks are read in order, an empty folder says so. Keyboard: every button has a
// mnemonic, a tab stop and an accessible name. Synthetic data in a scratch folder; no provider, no network.
#include "mg_test_main.h"

#include <QComboBox>
#include <QDoubleSpinBox>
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
#include <ctime>
#include <fstream>
#include <functional>
#include <sstream>
#include <iterator>
#include <set>

#include "factory_panel.h"
#include "factory_run_page.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_cells.h"
#include "midigenesis/orchestration/factory_post.h"
#include "midigenesis/orchestration/factory_prompt.h"
#include "midigenesis/orchestration/factory_record.h"

using namespace mg;
using namespace mg::factory;
using mg::gui::FactoryPanel;
using mg::gui::FactoryRunPage;
namespace fs = std::filesystem;
namespace fac = mg::ai::factory;

namespace {

// MG-4369: a run and its consent name the same program sum; an empty or "unknown" sum never matches (consent.stale binary).
const std::string kTestProgramSha256(64, 'e');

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

void song(const fs::path& d, const std::string& title, int cell, const std::string& state, bool several = false) {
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
    if (several) r.data["joined_reply"] = true;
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


// The run fixtures: a mock arm, a scripted mock (cell 2 refused by the model, the rest a reply) and a cell pool.
const char* kMock =
    "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\"},"
    "\"briefs\":{\"a slow song about rain\":{\"failure\":{\"kind\":\"refusal\",\"message\":\"scripted refusal\"}}}}";

void runFixtures(const fs::path& dir) {
    put(dir / "mock.json", kMock);
    put(dir / "arm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock-model","mock":"mock.json"})");
    put(dir / "cli-arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"m","cli_version":"9.9.9"})");
    put(dir / "cells.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                            R"({"number":1,"title":"One","brief":"a fast funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a slow song about rain","seed":2},)"
                            R"({"number":3,"title":"Three","brief":"a march in five","seed":3}]})");
}

// The host resolver of the tests: the scripted mock only (mocks never count as real models); any other route is
// refused as the CLI's Qt-free host refuses it.
Result<std::unique_ptr<fac::Route>> mockOnly(const fac::Arm& arm, const fs::path&) {
    if (arm.route == "mock") return fac::makeMockRoute(arm);
    return Result<std::unique_ptr<fac::Route>>::fail("factory.route_unavailable", "the " + arm.route + " route is not in this host");
}

// A mock that applies the subscription guard (consent and the usage reading), as the CLI route does; the test switches
// it on to show the approval check. Still a mock: nothing leaves the machine.
bool gGuarded = false;
class GuardedMock : public fac::Route {
public:
    explicit GuardedMock(std::unique_ptr<fac::Route> inner) : inner_(std::move(inner)) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override { return inner_->identity(); }
    std::unique_ptr<fac::RouteSender> makeSender() override { return inner_->makeSender(); }

private:
    std::unique_ptr<fac::Route> inner_;
};

Result<std::unique_ptr<fac::Route>> switchable(const fac::Arm& arm, const fs::path& dir) {
    auto r = mockOnly(arm, dir);
    if (!r.ok() || !gGuarded) return r;
    return Result<std::unique_ptr<fac::Route>>(std::unique_ptr<fac::Route>(std::make_unique<GuardedMock>(std::move(r.value()))));
}

std::set<std::string> filesUnder(const fs::path& root) {
    std::set<std::string> out;
    for (const auto& e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file()) out.insert(e.path().lexically_relative(root).generic_string());
    return out;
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
    void rebuildNamesFilledRows();
    void keyboardAndNames();
    void runPlanApproveStartRerun();
    void approvalNamesRestartAndCoversReruns();
    void runRouteUnavailableAndFlags();
    void runPageTypedFiguresHonourTheStoredHold();
    void runPagePlanVersions();
    void runPageUsesThePlannedDialect();
    void runPageCostIsTheRunnersCost();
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

    // MG-3912 FR-031: only the song from several replies says so
    song(run / "cells" / "004", "Fourth", 4, "delivered", true);
    panel.refreshSongs();
    auto* rows = panel.findChild<QTableWidget*>(QStringLiteral("factorySongs"));
    QCOMPARE(rows->rowCount(), 4);
    QCOMPARE(rows->item(3, 4)->text(), QStringLiteral("clean; from several replies"));
    QCOMPARE(rows->item(0, 4)->text(), QStringLiteral("clean"));

    // MG-4253: drum rows that were filled with rests: counted in the song's row, each named in the notes field, also for a
    // song that has no notes yet; the newest scores count. Planted fault: the remarks left out of the event or the row.
    const auto scores = [&](const char* folder, JsonArray remarks) {
        auto e = ev("step");
        e.data = JsonObject{{"attempt", 1}, {"name", "scores"}, {"input_sha256", kHash}, {"output_sha256", kHash2}};
        if (!remarks.empty()) e.data["remarks"] = std::move(remarks);
        QVERIFY(appendEvent((run / "cells" / folder).string(), e).ok());
    };
    const std::string row9 = "chart.count.bar_steps: line 9: the drum row stops inside a bar: 36 steps, bars here have 16; filled with 12 rests to 3 bars";
    const std::string row12 = "chart.count.bar_steps: line 12: the drum row stops inside a bar: 33 steps, bars here have 16, 1 step over (maybe a miscount); "
                              "filled with 15 rests to 3 bars";
    song(run / "cells" / "005", "Fifth", 5, "");
    song(run / "cells" / "006", "Sixth", 6, "delivered");
    song(run / "cells" / "007", "Seventh", 7, "delivered");
    scores("005", {Json(row9)});
    scores("006", {Json(row9), Json("another remark"), Json(row12)});
    scores("007", {Json(row9)});
    scores("007", {});  // a later attempt without such a row
    panel.refreshSongs();
    QCOMPARE(rows->rowCount(), 7);
    QCOMPARE(rows->item(4, 4)->text(), QStringLiteral("clean; 1 drum row filled with rests"));
    QCOMPARE(rows->item(5, 4)->text(), QStringLiteral("clean; 2 drum rows filled with rests"));
    QCOMPARE(rows->item(6, 4)->text(), QStringLiteral("clean"));
    rows->selectRow(4);
    QVERIFY2(panel.notesText().contains(QStringLiteral("factory.notes_state")) && panel.notesText().contains(QString::fromStdString(row9)),
             qPrintable(panel.notesText()));
    rows->selectRow(5);
    QVERIFY2(panel.notesText().contains(QString::fromStdString(row9)) && panel.notesText().contains(QString::fromStdString(row12)) &&
                 panel.notesText().count(QStringLiteral("chart.count.bar_steps")) == 2,
             qPrintable(panel.notesText()));

    // MG-4188 FR-009: marks of the chart that had no effect: counted in the song's row beside the filled drum rows and
    // named in the notes field. Planted fault (T011, a patch removing factory_panel.cpp's two MG-4188 blocks): both rows
    // read as without marks and the notes field lacks the line.
    const std::string mark7 = "chart.mark.short_ignored: 4 notes on line(s) 7";
    const std::string carried = "chart.velocity.not_carried: 7 notes on line(s) 3, 5";
    song(run / "cells" / "008", "Eighth", 8, "delivered");
    song(run / "cells" / "009", "Ninth", 9, "delivered");
    scores("008", {Json(mark7)});
    scores("009", {Json(mark7), Json(row9), Json(carried)});
    panel.refreshSongs();
    QCOMPARE(rows->rowCount(), 9);
    QCOMPARE(rows->item(7, 4)->text(), QStringLiteral("clean; 1 kind of mark with no effect"));
    QCOMPARE(rows->item(8, 4)->text(), QStringLiteral("clean; 1 drum row filled with rests; 2 kinds of marks with no effect"));
    rows->selectRow(7);
    QVERIFY2(panel.notesText().contains(QStringLiteral("Mark with no effect: ") + QString::fromStdString(mark7)), qPrintable(panel.notesText()));
    rows->selectRow(8);
    QVERIFY2(panel.notesText().contains(QStringLiteral("Mark with no effect: ") + QString::fromStdString(mark7)) &&
                 panel.notesText().contains(QStringLiteral("Mark with no effect: ") + QString::fromStdString(carried)) &&
                 panel.notesText().contains(QString::fromStdString(row9)),
             qPrintable(panel.notesText()));

    // The person reads a sentence, not only a code, and each remark once. Planted: a code without its sentence.
    for (const auto& code : mg::chart::unplayedControlCodes()) QVERIFY2(!mg::chart::unplayedControlSentence(code).empty(), code.c_str());
    for (const char* code : {"chart.mark.short_ignored", "chart.velocity.not_carried"}) {
        QVERIFY2(panel.notesText().contains(QString::fromStdString(mg::chart::unplayedControlSentence(code))), qPrintable(panel.notesText()));
        QCOMPARE(panel.notesText().count(QString::fromLatin1(code)), 1);
    }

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

// MG-4253: a rebuild of a song from one reply says in the status and in the notes field which drum row was filled, with its
// pattern and section. Made-up chart. Planted fault: the rows left out of the panel's text.
void TestFactoryPanel::rebuildNamesFilledRows() {
    QTemporaryDir tmp;
    const fs::path root = fs::path(tmp.path().toStdString());
    song(root / "run" / "cells" / "001", "First", 1, "");
    put(root / "reply.txt",
        "CHART 3\nSONG \"Row Test\"\nTEMPO 100\nMETRE 4/4\nKEY E F# G A B C D\nPAT beat KIT\nsnare ....X.......X......X\n"
        "PAT low BASS\nN 1:4:E2:100\nSECTION \"Verse\" bars=4\n1-4 low, beat\nEND OF SONG\n");
    mg::orch::factory::PostOptions post;
    post.reply = (root / "reply.txt").string();
    post.songDir = (root / "run" / "cells" / "001").string();
    post.dialect = chart::Dialect::Funk;
    QVERIFY(mg::orch::factory::postReply(post).ok());
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    panel.show();
    panel.setRunDir(QString::fromStdString((root / "run").string()));
    auto* rows = panel.findChild<QTableWidget*>(QStringLiteral("factorySongs"));
    QCOMPARE(rows->rowCount(), 1);
    rows->selectRow(0);
    auto* author = child<QLineEdit>(&panel, "factoryAuthor");
    author->setText(QStringLiteral("Ann"));
    QVERIFY(QMetaObject::invokeMethod(author, "editingFinished"));
    auto* charts = child<QComboBox>(&panel, "factoryRebuildChart");
    const int chartAt = charts->findText(QStringLiteral("attempt-1/chart.mgchart"));
    QVERIFY(chartAt >= 0);
    charts->setCurrentIndex(chartAt);
    child<QComboBox>(&panel, "factoryRebuildMidi")->setEditText(QStringLiteral("again.mid"));
    child<QComboBox>(&panel, "factoryRebuildDialect")->setCurrentText(QStringLiteral("funk"));
    child<QLineEdit>(&panel, "factoryRebuildReason")->setText(QStringLiteral("made-up song"));
    QVERIFY2(panel.rebuildMidi(), qPrintable(panel.lastStatus()));
    const QString row = QStringLiteral("chart.count.bar_steps: line 7: the drum row stops inside a bar: 20 steps, bars here have 16; "
                                       "filled with 12 rests to 2 bars; pattern beat, section \"Verse\"");
    QVERIFY2(panel.lastStatus().contains(row), qPrintable(panel.lastStatus()));
    QVERIFY2(panel.notesText().contains(row), qPrintable(panel.notesText()));
    QCOMPARE(rows->item(0, 4)->text(), QStringLiteral("clean; 1 drum row filled with rests"));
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

// MG-4397: the plan on the Run page says what starting again, a rerun and a new plan send and cost, and the page does it: a second
// start sends nothing that was tried, a rerun runs under the same approval, a new plan in another folder needs its own.
void TestFactoryPanel::approvalNamesRestartAndCoversReruns() {
    QTemporaryDir tmp;
    const fs::path root(tmp.path().toStdString());
    runFixtures(root);
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    auto* page = new FactoryRunPage(&switchable, &panel);
    page->setSynchronous(true);
    panel.setRunPage(page);
    panel.show();
    const fs::path run = root / "run";
    panel.setRunDir(QString::fromStdString(run.string()));
    child<QLineEdit>(page, "factoryArmFile")->setText(QString::fromStdString((root / "arm.json").string()));
    child<QLineEdit>(page, "factoryPoolFile")->setText(QString::fromStdString((root / "cells.json").string()));
    const int width = page->minimumSizeHint().width();
    QVERIFY2(page->plan(), qPrintable(page->runStateText()));
    const QString again = QStringLiteral(
        "If you start this batch again, only songs that were not tried yet are sent; a finished, held, refused, "
        "failed or uncertain song is not sent again by itself. If you rerun a song, or make the batch again as a "
        "new plan, songs are sent again and cost again; an uncertain song may already have cost once. This "
        "approval covers reruns as long as it holds; a new plan needs its own.");
    const QString shown = child<QLabel>(page, "factoryPlanSha")->text();
    QVERIFY2(shown.split(QLatin1Char('\n')).count(again) == 1, qPrintable(shown));
    QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
    QVERIFY2(page->minimumSizeHint().width() <= width + 100, "the long text wraps and does not widen the window");
    QVERIFY(!fs::exists(run / "consent.json"));

    QVERIFY2(page->approve(), qPrintable(page->runStateText()));
    QVERIFY2(page->start(), qPrintable(page->runStateText()));
    const QByteArray approval = readAll(QString::fromStdString((run / "consent.json").string()));
    QVERIFY(!approval.isEmpty());
    QVERIFY2(page->start(), qPrintable(page->runStateText()));
    for (int cell = 1; cell <= 3; ++cell) QVERIFY(!fs::exists(fac::attemptFolder(run, cell, 2)));

    gGuarded = true;  // from here on the approval is checked, as for Claude Code
    QVERIFY(fac::writeUsage(run, 10, 10, static_cast<std::int64_t>(std::time(nullptr))).ok());
    page->refresh();
    page->cells()->selectRow(1);
    const bool rerun = page->rerunSelected();
    const QString said = page->runStateText();
    panel.setRunDir(QString::fromStdString((root / "run-b").string()));
    const bool planned = page->plan(), started = page->start();
    const QString code = page->lastCode();
    gGuarded = false;
    QVERIFY2(rerun, qPrintable(said));
    QVERIFY(fs::exists(fac::attemptFolder(run, 2, 2) / "record.json"));
    QVERIFY(!fs::exists(fac::attemptFolder(run, 1, 2)) && !fs::exists(fac::attemptFolder(run, 3, 2)));
    QCOMPARE(readAll(QString::fromStdString((run / "consent.json").string())), approval);
    QVERIFY(planned && !started);
    QCOMPARE(code, QStringLiteral("consent.required"));
    QVERIFY(!fs::exists(fac::attemptFolder(root / "run-b", 1, 1)));
}

void TestFactoryPanel::runPlanApproveStartRerun() {
    QTemporaryDir tmp;
    const fs::path root(tmp.path().toStdString());
    runFixtures(root);
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    auto* page = new FactoryRunPage(&switchable, &panel);
    page->setSynchronous(true);
    panel.setRunPage(page);
    panel.show();
    QCOMPARE(panel.tabs()->widget(2), static_cast<QWidget*>(page));
    const fs::path run = root / "run";
    panel.setRunDir(QString::fromStdString(run.string()));
    child<QLineEdit>(page, "factoryArmFile")->setText(QString::fromStdString((root / "arm.json").string()));
    child<QLineEdit>(page, "factoryPoolFile")->setText(QString::fromStdString((root / "cells.json").string()));

    // Plan: the recorded plan, its sha256 and each cell's exact request; nothing is sent.
    QVERIFY2(page->plan(), qPrintable(page->runStateText()));
    QVERIFY(!page->planSha().isEmpty());
    QCOMPARE(page->planTable()->rowCount(), 3);
    fac::Cell one{1, "One", "a fast funk song", 1};
    QCOMPARE(page->cellRequestText().toStdString(), fac::cellRequestText(one).value());
    QCOMPARE(page->planTable()->item(0, 2)->text(), QStringLiteral("a fast funk song"));  // FR-004: the brief
    QCOMPARE(page->planTable()->item(0, 3)->text().toStdString(), sha256Hex(fac::cellRequestText(one).value()));
    {  // FR-004: the caps are shown with the plan sha256
        const QString shown = child<QLabel>(page, "factoryPlanSha")->text();
        QVERIFY2(shown.contains(page->planSha()) && shown.contains(QStringLiteral("cell cap")) &&
                     shown.contains(QStringLiteral("pilot")) && shown.contains(QStringLiteral("five-hour")),
                 qPrintable(shown));
    }
    QVERIFY(!fs::exists(fac::attemptFolder(run, 1, 1)));

    // Start without the approval on a guarded route: refused by the runner, nothing sent.
    gGuarded = true;
    QVERIFY(!page->start());
    QCOMPARE(page->lastCode(), QStringLiteral("consent.required"));
    QVERIFY(!fs::exists(fac::attemptFolder(run, 1, 1)));
    gGuarded = false;

    // Approve the shown plan once, then run.
    QVERIFY2(page->approve(), qPrintable(page->runStateText()));
    QVERIFY2(page->start(), qPrintable(page->runStateText()));
    auto states = fac::cellStates(run);
    QVERIFY(states.ok());
    QCOMPARE(QString::fromStdString(states.value()[0].state), QStringLiteral("replied"));
    QCOMPARE(QString::fromStdString(states.value()[1].state), QStringLiteral("held"));
    QCOMPARE(QString::fromStdString(states.value()[2].state), QStringLiteral("replied"));
    auto* table = page->cells();
    QCOMPARE(table->rowCount(), 3);
    for (int r = 0; r < 3; ++r) {
        QCOMPARE(table->item(r, 3)->text().toStdString(), states.value()[std::size_t(r)].state);
        QCOMPARE(table->item(r, 2)->text().toInt(), states.value()[std::size_t(r)].attempt);
    }
    QVERIFY(!table->item(1, 5)->text().isEmpty());  // the held cell names its next action

    // Parity: the runner called directly (as `factory plan`, `consent`, `run`) makes the same plan and the same folder.
    const fs::path cliRun = root / "cli-run";
    std::string sha, schema;
    std::string dialect = "unknown";
    auto cells = mg::factory::readCellsOrBriefPool(root / "cells.json", sha, schema, dialect);
    auto arm = fac::readArm(root / "arm.json");
    QVERIFY(cells.ok() && arm.ok());
    fac::RunOptions ro;
    ro.runDir = cliRun;
    ro.programSha256 = kTestProgramSha256;  // MG-4369
    ro.poolSchema = schema;
    ro.dialect = dialect;
    ro.dryRun = true;
    auto planned = fac::runFactory(arm.value(), cells.value(), sha, &mockOnly, ro);
    QVERIFY(planned.ok());
    QCOMPARE(QString::fromStdString(planned.value().planSha256), page->planSha());
    QVERIFY(fac::writeConsent(cliRun, planned.value().planSha256, static_cast<std::int64_t>(std::time(nullptr)), kTestProgramSha256).ok());
    ro.dryRun = false;
    QVERIFY(fac::runFactory(arm.value(), cells.value(), sha, &mockOnly, ro).ok());
    QCOMPARE(filesUnder(cliRun), filesUnder(run));
    auto cliStates = fac::cellStates(cliRun);
    for (std::size_t i = 0; i < 3; ++i) {
        QCOMPARE(cliStates.value()[i].state, states.value()[i].state);
        QCOMPARE(cliStates.value()[i].code, states.value()[i].code);
        QCOMPARE(cliStates.value()[i].attempt, states.value()[i].attempt);
    }

    // No automatic resend: a replied cell cannot be rerun; the held cell is rerun only when asked, as attempt 2 of that
    // cell alone. MG-3914 FR-004: a held cell reruns with no question (the counting decider is never called).
    int asked = 0;
    bool answer = false;
    int askedCell = 0;
    page->setRerunAsk([&](int cell) -> bool {
        ++asked;
        askedCell = cell;
        return answer;
    });
    QCOMPARE(states.value()[1].state, std::string("held"));
    table->selectRow(0);
    QVERIFY(!child<QPushButton>(page, "factoryRerun")->isEnabled());
    QVERIFY(!page->rerunSelected());
    table->selectRow(1);
    QVERIFY(child<QPushButton>(page, "factoryRerun")->isEnabled());
    QVERIFY2(page->rerunSelected(), qPrintable(page->runStateText()));
    auto after = fac::cellStates(run);
    QCOMPARE(after.value()[1].attempt, 2);
    QCOMPARE(after.value()[0].attempt, 1);
    QCOMPARE(after.value()[2].attempt, 1);
    QVERIFY(fs::exists(fac::attemptFolder(run, 2, 1) / "record.json"));  // the earlier attempt stays
    QCOMPARE(asked, 0);  // held: no question

    // MG-3914: an uncertain cell (a send with no outcome, planted as cell 3 attempt 2) is rerun only after a yes.
    auto plantSending = [&](int cell, int attempt) {
        fs::create_directories(fac::attemptFolder(run, cell, attempt));
        std::ofstream(fac::attemptFolder(run, cell, attempt) / "record.json") << R"({"schema":"mg.factory.attempt/1","state":"sending"})";
    };
    plantSending(3, 2);
    page->refresh();
    QCOMPARE(page->cells()->item(2, 3)->text(), QStringLiteral("uncertain"));
    table->selectRow(2);
    QVERIFY(child<QPushButton>(page, "factoryRerun")->isEnabled());
    QVERIFY(!page->rerunSelected());  // cancelled: nothing sent, no attempt added
    QCOMPARE(asked, 1);
    QCOMPARE(askedCell, 3);
    QCOMPARE(page->lastCode(), QStringLiteral("factory.rerun_cancelled"));
    QVERIFY(!fs::exists(fac::attemptFolder(run, 3, 3)));
    answer = true;
    table->selectRow(2);
    QVERIFY2(page->rerunSelected(), qPrintable(page->runStateText()));  // confirmed: exactly one new attempt
    QCOMPARE(asked, 2);
    QVERIFY(fs::exists(fac::attemptFolder(run, 3, 3) / "record.json"));
    QVERIFY(!fs::exists(fac::attemptFolder(run, 3, 4)));
    QCOMPARE(fac::cellStates(run).value()[2].attempt, 3);
    // MG-1373 amendment 002: a held song whose reply was kept after a crash is rerun only after its own question.
    {
        const fs::path kept = fac::attemptFolder(run, 2, 3);
        const std::string reply = "SONG \"kept\"\nEND OF SONG\n";
        plantSending(2, 3);
        std::ofstream(kept / "reply.txt", std::ios::binary) << reply;
        std::ofstream(kept / "recovery.json") << R"({"schema":"mg.factory.recovery/1","state":"held","class":"ok","code":"factory.recovered_from_disk","reply_sha256":")" +
                                                     sha256Hex(reply) + R"("})";
        page->refresh();
        QCOMPARE(page->cells()->item(1, 3)->text(), QStringLiteral("held"));
        answer = false;
        table->selectRow(1);
        QVERIFY(!page->rerunSelected());
        QCOMPARE(asked, 3);
        QCOMPARE(askedCell, 2);
        QCOMPARE(page->lastCode(), QStringLiteral("factory.rerun_cancelled"));
        QVERIFY(!fs::exists(fac::attemptFolder(run, 2, 4)));
        answer = true;
        table->selectRow(1);
        QVERIFY2(page->rerunSelected(), qPrintable(page->runStateText()));
        QCOMPARE(asked, 4);
        QVERIFY(fs::exists(fac::attemptFolder(run, 2, 4) / "record.json"));
        auto box = FactoryRunPage::makeRerunQuestion(page, 2, true);
        QVERIFY(box->text().contains(QStringLiteral("already has a stored answer")));
        QVERIFY(box->text().contains(QStringLiteral("Rerun cell 2 now?")));
        QVERIFY(box->defaultButton() == box->button(QMessageBox::No));
    }
    // MG-3914 FR-002: the question's title, text and default answer (contracts/rerun-question.md).
    {
        auto box = FactoryRunPage::makeRerunQuestion(page, 3);
        // The question itself is in the text on every platform; macOS shows no title on a message box (windowTitle() is
        // empty there), so the title is compared elsewhere only.
        QVERIFY(box->text().contains(QStringLiteral("Rerun cell 3 now?")));
#ifndef Q_OS_MACOS
        QCOMPARE(box->windowTitle(), QStringLiteral("Rerun an uncertain cell?"));
#endif
        QVERIFY(box->text().contains(QStringLiteral("Cell 3 started a send and has no outcome")));
        QVERIFY(box->text().contains(QStringLiteral("may already have been sent and used allowance")));
        QVERIFY(box->text().contains(QStringLiteral("check the account before you rerun")));
        QVERIFY(box->defaultButton() == box->button(QMessageBox::No));
        QVERIFY(box->button(QMessageBox::Yes) && box->button(QMessageBox::No));
    }

    // MG-4745: a song that a usage limit stopped after an answer, or when that can't be read, is sent again only after a yes;
    // a request that was refused before it answered needs no question.
    {
        const int held = fac::cellStates(run).value()[1].attempt;
        const fs::path recPath = fac::attemptFolder(run, 2, held) / "record.json";
        std::string before;
        {
            std::ifstream in(recPath, std::ios::binary);
            before.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        const auto plant = [&](std::optional<int> answers, bool seen = true) {
            Json r = Json::parse(before).value();
            r["state"] = Json("refused");
            r["class"] = Json("spend");
            r["code"] = Json("cli.weekly_limit");
            r["limit"] = Json(mg::JsonObject{{"kind", Json("weekly")}});
            if (answers) r["limit_answers"] = Json(static_cast<std::int64_t>(*answers));
            std::ofstream(recPath, std::ios::binary | std::ios::trunc) << r.dump();
            if (!seen) return;  // the table stays older than the folder
            page->refresh();
            table->selectRow(1);
        };
        const auto bytes = [](const fs::path& p) {
            std::ifstream in(p, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        };
        const std::string log = bytes(run / "events.log");
        const auto takeBack = [&] {  // the new try and its lines, so that no try counts as lost
            std::error_code gone;
            fs::remove_all(fac::attemptFolder(run, 2, held + 1), gone);
            std::ofstream(run / "events.log", std::ios::binary | std::ios::trunc) << log;
        };
        answer = false;
        for (const std::optional<int> answers : {std::optional<int>(1), std::optional<int>()}) {
            plant(answers);
            const int was = asked;
            QVERIFY(!page->rerunSelected());
            QCOMPARE(asked, was + 1);
            QCOMPARE(page->lastCode(), QStringLiteral("factory.rerun_cancelled"));
            QVERIFY(!fs::exists(fac::attemptFolder(run, 2, held + 1)));
            const QString next = page->cells()->item(1, 5)->text();
            QVERIFY2(next.startsWith(QStringLiteral("Wait until")) && !next.contains(QStringLiteral("rerun")), qPrintable(next));
        }
        // MG-4409 amendment 001: an output that can't be read to its end is a failed song, and may be paid for: the page asks here too.
        for (const char* code : {"cli.malformed", "cli.uncertain"}) {
            Json r = Json::parse(before).value();
            r["state"] = Json("failed");
            r["class"] = Json("malformed");
            r["code"] = Json(code);
            std::ofstream(recPath, std::ios::binary | std::ios::trunc) << r.dump();
            page->refresh();
            table->selectRow(1);
            QCOMPARE(page->cells()->item(1, 3)->text(), QStringLiteral("failed"));
            const int was = asked;
            QVERIFY(!page->rerunSelected());
            QCOMPARE(asked, was + 1);
            QCOMPARE(page->lastCode(), QStringLiteral("factory.rerun_cancelled"));
            QVERIFY(!fs::exists(fac::attemptFolder(run, 2, held + 1)));
        }
        plant(0);
        QVERIFY(!fac::cellStates(run).value()[1].usageLimit->answers);
        for (const bool paid : {true, false}) {
            auto box = FactoryRunPage::makeLimitRerunQuestion(page, 2, paid);
            QVERIFY(box->text().contains(paid ? QStringLiteral("Part of cell 2 was already paid before the usage limit.") : QStringLiteral("can't be read")));
            QVERIFY(box->text().contains(QStringLiteral("Send it again and use allowance again?")));
            QVERIFY(box->defaultButton() == box->button(QMessageBox::No));
        }
        const int was = asked;  // refused before it answered: no question, one new attempt
        QVERIFY2(page->rerunSelected(), qPrintable(page->runStateText()));
        QCOMPARE(asked, was);
        QVERIFY(fs::exists(fac::attemptFolder(run, 2, held + 1) / "record.json"));
        takeBack();
        // MG-5423: the page's yes goes to the runner, which has the same rule: one question, one send, no second refusal.
        answer = true;
        for (const std::optional<int> answers : {std::optional<int>(1), std::optional<int>()}) {
            plant(answers);
            const int before2 = asked;
            QVERIFY2(page->rerunSelected(), qPrintable(page->runStateText()));
            QCOMPARE(asked, before2 + 1);
            QVERIFY(fs::exists(fac::attemptFolder(run, 2, held + 1) / "record.json"));
            QVERIFY(!fs::exists(fac::attemptFolder(run, 2, held + 2)));
            QVERIFY(bytes(run / "events.log").find("\tpaid_part_accepted\t2\t" + std::to_string(held) + "\trefused\t") != std::string::npos);
            takeBack();
        }
        // The table is older than the folder: the page looks at the folder, so it asks all the same.
        plant(0);
        plant(1, false);
        answer = false;
        const int older = asked;
        QVERIFY(!page->rerunSelected());
        QCOMPARE(asked, older + 1);
        QVERIFY(!fs::exists(fac::attemptFolder(run, 2, held + 1)));
        std::ofstream(recPath, std::ios::binary | std::ios::trunc) << before;
        page->refresh();
    }

    // MG-4369 T042: a cell whose record names Claude Code's own repeats says so in plain words in the Run page's table;
    // a cell without them (an old record, or none measured) shows its next action as before.
    {
        const int held = fac::cellStates(run).value()[1].attempt;
        const fs::path recPath = fac::attemptFolder(run, 2, held) / "record.json";
        std::string text;
        {
            std::ifstream in(recPath, std::ios::binary);
            text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        auto rec = Json::parse(text);
        QVERIFY(rec.ok());
        Json changed = rec.value();
        mg::ai::CliRepeatLine a1, a2;
        a1.attempt = 1;
        a1.error = "unknown";
        a2.attempt = 2;
        a2.error = "rate_limit";
        a2.status = 429;
        changed["repeats"] = mg::ai::cliRepeatsJson({a1, a2}, {});
        std::ofstream(recPath, std::ios::binary | std::ios::trunc) << changed.dump();
        page->refresh();
        QVERIFY2(page->cells()->item(1, 5)->text().contains(QStringLiteral("Claude Code repeated the request 2 times")),
                 qPrintable(page->cells()->item(1, 5)->text()));
        QVERIFY(!page->cells()->item(0, 5)->text().contains(QStringLiteral("repeated the request")));
        std::ofstream(recPath, std::ios::binary | std::ios::trunc) << text;  // as it was
        page->refresh();
        QVERIFY(!page->cells()->item(1, 5)->text().contains(QStringLiteral("repeated the request")));
    }

    // MG-3914 FR-005: while a live runner holds the lock, a cell in mid-send reads sending (class live) with Rerun off;
    // once the runner is gone, the same cell reads uncertain.
    const int next = fac::cellStates(run).value()[0].attempt + 1;
    plantSending(1, next);
    std::string owner;
    QVERIFY(fac::takeRunnerLock(run, static_cast<std::int64_t>(std::time(nullptr)), {}, &owner).ok());
    page->refresh();
    QCOMPARE(page->cells()->item(0, 3)->text(), QStringLiteral("sending"));
    QVERIFY(!page->cells()->item(0, 5)->text().contains(QStringLiteral("rerun --cell")));
    table->selectRow(0);
    QVERIFY(!child<QPushButton>(page, "factoryRerun")->isEnabled());
    QVERIFY(!page->rerunSelected());
    fac::releaseRunnerLock(run, owner);
    page->refresh();
    QCOMPARE(page->cells()->item(0, 3)->text(), QStringLiteral("uncertain"));

    // MG-4409 FR-009: the table is older than the folder. It says failed, the send has no known end by now: the runner refuses,
    // the page shows why and reads the folder again, and the next press asks.
    const auto plantState = [&](const char* state) {
        std::ofstream(fac::attemptFolder(run, 1, next) / "record.json", std::ios::binary | std::ios::trunc) << R"({"schema":"mg.factory.attempt/1","state":")" << state << R"("})";
    };
    plantState("failed");
    page->refresh();
    QCOMPARE(page->cells()->item(0, 3)->text(), QStringLiteral("failed"));
    plantState("sending");
    asked = 0;
    answer = true;
    table->selectRow(0);
    QVERIFY(!page->rerunSelected());
    QCOMPARE(asked, 0);
    QCOMPARE(page->lastCode(), QStringLiteral("factory.rerun_uncertain"));
    QVERIFY2(page->runStateText().contains(QStringLiteral("may already have been paid for")) && !page->runStateText().contains(QStringLiteral("--pay-again")),
             qPrintable(page->runStateText()));
    QVERIFY(!fs::exists(fac::attemptFolder(run, 1, next + 1)));
    QCOMPARE(page->cells()->item(0, 3)->text(), QStringLiteral("uncertain"));
    table->selectRow(0);
    QVERIFY2(page->rerunSelected(), qPrintable(page->runStateText()));  // the yes counts: one new try
    QCOMPARE(asked, 1);
    QVERIFY(fs::exists(fac::attemptFolder(run, 1, next + 1) / "record.json"));
    QVERIFY(!fs::exists(fac::attemptFolder(run, 1, next + 2)));
}

// MG-4563: the Cost column shows the runner's cost_usd_eq. No reported cost is "unknown", and only a reported 0 is shown as 0.
void TestFactoryPanel::runPageCostIsTheRunnersCost() {
    QTemporaryDir tmp;
    const fs::path root(tmp.path().toStdString());
    runFixtures(root);
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    auto* page = new FactoryRunPage(&switchable, &panel);
    page->setSynchronous(true);
    panel.setRunPage(page);
    panel.show();
    const fs::path run = root / "run";
    panel.setRunDir(QString::fromStdString(run.string()));
    child<QLineEdit>(page, "factoryArmFile")->setText(QString::fromStdString((root / "arm.json").string()));
    child<QLineEdit>(page, "factoryPoolFile")->setText(QString::fromStdString((root / "cells.json").string()));
    QVERIFY2(page->plan() && page->approve() && page->start(), qPrintable(page->runStateText()));

    const fs::path file = fac::attemptFolder(run, 1, 1) / "record.json";
    const auto record = [&] {
        std::ifstream in(file, std::ios::binary);
        std::stringstream ss;
        ss << in.rdbuf();
        return Json::parse(ss.str()).value();
    };
    QVERIFY2(record().contains("cost_usd_eq"), "the runner writes the cost under the name that the page reads");
    const auto shown = [&](const std::function<void(JsonObject&)>& change) {
        Json r = record();
        change(r.mutObject());
        put(file, r.dump(2));
        page->refresh();
        return page->cells()->item(0, 7)->text();
    };
    QCOMPARE(shown([](JsonObject& r) { r["cost_usd_eq"] = Json(0.12345); }), QStringLiteral("0.1235"));
    QCOMPARE(shown([](JsonObject& r) { r["cost_usd_eq"] = Json(0); }), QStringLiteral("0.0000"));
    QCOMPARE(shown([](JsonObject& r) { r["cost_usd_eq"] = Json(0.00001); }), QStringLiteral("< 0.0001"));
    QCOMPARE(shown([](JsonObject& r) { r["cost_usd_eq"] = Json(); }), QStringLiteral("unknown"));
    QCOMPARE(shown([](JsonObject& r) { r["cost_usd_eq"] = Json(-1); }), QStringLiteral("unknown"));
    QCOMPARE(shown([](JsonObject& r) { r["cost_usd_eq"] = Json("2"); }), QStringLiteral("unknown"));
    QCOMPARE(shown([](JsonObject& r) { r.erase("cost_usd_eq"); r["cost_usd"] = Json(3.0); }), QStringLiteral("unknown"));  // the old name is nobody's
    // A song that was sent and has no answer: nothing while a runner is at it, "unknown" when nobody is any more, also without its record.
    const fs::path lock = run / "runner.lock";
    put(lock, R"({"pid":1,"start_time":"x","host":"another-computer.test","owner":"other","epoch":9,"heartbeat_at":)" +
                  std::to_string(std::time(nullptr)) + "}");
    QCOMPARE(shown([](JsonObject& r) { r["state"] = Json("sending"); }), QString());
    QCOMPARE(page->cells()->item(0, 3)->text(), QStringLiteral("sending"));
    QVERIFY(fs::remove(lock));
    page->refresh();
    QCOMPARE(page->cells()->item(0, 3)->text(), QStringLiteral("uncertain"));
    QCOMPARE(page->cells()->item(0, 7)->text(), QStringLiteral("unknown"));
    const Json kept = record();
    QVERIFY(fs::remove(file));
    page->refresh();
    QCOMPARE(page->cells()->item(0, 7)->text(), QStringLiteral("unknown"));
    put(file, kept.dump(2));
    (void)shown([](JsonObject& r) {
        r["usage"] = Json(JsonObject{{"reported", Json(true)}, {"input_tokens", Json(10)}, {"cache_creation_input_tokens", Json(200)},
                                     {"cache_read_input_tokens", Json(3000)}, {"output_tokens", Json(40000)}});
    });
    QCOMPARE(page->cells()->item(0, 6)->text(), QStringLiteral("43210"));  // the cached input counts too
}

void TestFactoryPanel::runRouteUnavailableAndFlags() {
    QTemporaryDir tmp;
    const fs::path root(tmp.path().toStdString());
    runFixtures(root);
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    auto* page = new FactoryRunPage(&mockOnly, &panel);
    page->setSynchronous(true);
    panel.setRunPage(page);
    panel.show();
    const fs::path run = root / "run";
    panel.setRunDir(QString::fromStdString(run.string()));
    child<QLineEdit>(page, "factoryArmFile")->setText(QString::fromStdString((root / "cli-arm.json").string()));
    child<QLineEdit>(page, "factoryPoolFile")->setText(QString::fromStdString((root / "cells.json").string()));

    // A route this host lacks is refused; nothing runs in its place.
    bool refused = !page->plan();
    if (!refused) {
        QVERIFY(page->approve());
        refused = !page->start() || page->lastCode() == QStringLiteral("factory.route_unavailable");
    }
    QVERIFY(refused);
    QCOMPARE(page->lastCode(), QStringLiteral("factory.route_unavailable"));
    QVERIFY(!fs::exists(fac::attemptFolder(run, 1, 1)));

    // MG-3912: the plan shows the warning of `factory plan` for effort max without allow_continuation, in the same words.
    put(root / "max-arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"m","effort":"max","cli_version":"9.9.9"})");
    child<QLineEdit>(page, "factoryArmFile")->setText(QString::fromStdString((root / "max-arm.json").string()));
    panel.setRunDir(QString::fromStdString((root / "run-max").string()));
    QVERIFY(page->plan());
    const std::string words = fac::continuationWarning(fac::readArm(root / "max-arm.json").value());
    QVERIFY(!words.empty() && child<QLabel>(page, "factoryPlanSha")->text().contains(QString::fromStdString(words)));

    // The flags are the CLI's files.
    child<QLineEdit>(page, "factoryArmFile")->setText(QString::fromStdString((root / "arm.json").string()));
    const fs::path run2 = root / "run2";
    panel.setRunDir(QString::fromStdString(run2.string()));
    QVERIFY(page->plan());
    QVERIFY(!child<QLabel>(page, "factoryPlanSha")->text().contains(QStringLiteral("allow_continuation")));
    QVERIFY(page->pause());
    QVERIFY(fs::exists(run2 / "PAUSE"));
    QVERIFY(page->stop());
    QVERIFY(fs::exists(run2 / "STOP"));
    QVERIFY(page->resume());
    QVERIFY(!fs::exists(run2 / "PAUSE") && !fs::exists(run2 / "STOP"));

    // A typed-in usage reading is recorded and shown with its source and age.
    child<QDoubleSpinBox>(page, "factoryFive")->setValue(12.5);
    child<QDoubleSpinBox>(page, "factoryWeekly")->setValue(30);
    QVERIFY(page->useReadings());
    QVERIFY(fs::exists(run2 / "usage.json"));
    const QString reading = child<QLabel>(page, "factoryReading")->text();
    QVERIFY2(reading.contains(QStringLiteral("12.5")) && reading.contains(QStringLiteral("entered")), qPrintable(reading));
    // MG-3910 FR-015: a figure that the reading does not have is shown as unknown, never as 0 %.
    QVERIFY(fac::writeUsage(run2, 0, 0, 1800000000, false, false).ok());
    panel.setRunDir(QString::fromStdString(root.string()));
    panel.setRunDir(QString::fromStdString(run2.string()));
    const QString missing = child<QLabel>(page, "factoryReading")->text();
    QVERIFY2(missing.contains(QStringLiteral("five-hour unknown, weekly unknown")) && !missing.contains(QStringLiteral("0.0")), qPrintable(missing));

    // Keyboard and names on the Run page.
    for (auto* b : page->findChildren<QPushButton*>()) {
        QVERIFY2(!b->accessibleName().isEmpty(), qPrintable(b->objectName()));
        QVERIFY2(b->text().contains(QLatin1Char('&')), qPrintable(b->objectName()));
    }
}

MG_QTEST_MAIN(test_factory_panel, TestFactoryPanel)

// MG-3929 amendment 001: on the Run page the person types the figures in, and the login's stored hold still counts:
// while extra usage is held for the login the run stops before its first song with cli.usage.extra_usage and nothing
// is sent. The studio wires the hold to its Claude Code route (studio_shell.cpp); here it is planted.
void TestFactoryPanel::runPageTypedFiguresHonourTheStoredHold() {
    QTemporaryDir tmp;
    const fs::path root(tmp.path().toStdString());
    runFixtures(root);
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    auto* page = new FactoryRunPage(&switchable, &panel);
    page->setSynchronous(true);
    int looked = 0;
    page->setUsageShare([](const std::string&) -> std::optional<mg::ai::UsageReading> { return std::nullopt; },
                        [&looked]() -> std::optional<mg::Error> {
                            ++looked;
                            return mg::Error{"cli.usage.extra_usage", "planted: extra usage is held for this login"};
                        });
    panel.setRunPage(page);
    const fs::path run = root / "run";
    panel.setRunDir(QString::fromStdString(run.string()));
    child<QLineEdit>(page, "factoryArmFile")->setText(QString::fromStdString((root / "arm.json").string()));
    child<QLineEdit>(page, "factoryPoolFile")->setText(QString::fromStdString((root / "cells.json").string()));
    struct Unguard {
        ~Unguard() { gGuarded = false; }
    } unguard;
    gGuarded = true;
    QVERIFY2(page->plan(), qPrintable(page->runStateText()));
    QVERIFY2(page->approve(), qPrintable(page->runStateText()));
    QVERIFY(fac::writeUsage(run, 10, 20, static_cast<std::int64_t>(std::time(nullptr)), true, true).ok());  // typed in
    (void)page->start();
    QVERIFY(looked >= 1);
    // nothing was sent; MG-4462 FR-007: the held song has a refused attempt with the hold's code
    std::ifstream heldFile(fac::attemptFolder(run, 1, 1) / "record.json", std::ios::binary);
    const std::string held((std::istreambuf_iterator<char>(heldFile)), std::istreambuf_iterator<char>());
    QVERIFY2(held.find("\"state\": \"refused\"") != std::string::npos && !fs::exists(fac::attemptFolder(run, 1, 1) / "stream.jsonl"), held.c_str());
    QVERIFY2(page->lastCode() == QStringLiteral("cli.usage.extra_usage") || page->runStateText().contains(QStringLiteral("extra usage")),
             qPrintable(page->lastCode() + " / " + page->runStateText()));
}

// MG-4210 FR-002, on a person's way: a run planned with `factory plan --dialect funk` is started on the studio's page, which has no
// field for a dialect. A song that is cut inside a line is joined as funk. Planted: the plan's dialect is not read.
namespace {
const std::string kCutSong = "SONG \"Cut\"\nTEMPO 100\nMETRE 4/4\n\nPAT bassA BASS\nM @90 A1 4 C2 4 E2 8\n\nSECTION \"A\" bars=2\n1-2 bassA\n\nEND OF SONG\n";
class CutRoute : public fac::Route {
public:
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<fac::RouteSender> makeSender() override {
        struct Sender : fac::RouteSender {
            fac::SendOutcome send(const mg::ai::StructuredRequest&, const fs::path&) override {
                const std::size_t cut = kCutSong.find("C2 4") + 1;  // "C" and "2 4 E2 8"
                fac::StreamFacts facts;
                facts.synthetic = true;
                facts.numTurns = 2;
                facts.replies.resize(2);
                facts.replies[0].id = "a";
                facts.replies[0].text = kCutSong.substr(0, cut);
                facts.replies[0].cutOff = true;
                facts.replies[1].id = "b";
                facts.replies[1].text = kCutSong.substr(cut);
                fac::SendOutcome o;
                o.response.ok = true;
                o.response.isMock = true;
                o.response.text = facts.replies[1].text;
                o.response.stopReason = mg::ai::StopReason::EndTurn;
                o.facts = facts;
                return o;
            }
        };
        return std::make_unique<Sender>();
    }
};
}  // namespace
// MG-4574 plan version (lead, decision 449): the Run page plans a pool naming plan_version 2 as a version-2 plan whose hash
// covers the command lines, and a pool from before as before (the hash leaves argv out); the shown hash is that one.
void TestFactoryPanel::runPagePlanVersions() {
    QTemporaryDir tmp;
    const fs::path root(tmp.path().toStdString());
    runFixtures(root);
    put(root / "cells2.json", R"({"schema":"mg.factory.cells/1","plan_version":2,"cells":[)"
                              R"({"number":1,"title":"One","brief":"a fast funk song","seed":1}]})");
    FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
    auto* page = new FactoryRunPage(&mockOnly, &panel);
    page->setSynchronous(true);
    panel.setRunPage(page);
    panel.show();
    child<QLineEdit>(page, "factoryArmFile")->setText(QString::fromStdString((root / "cli-arm.json").string()));
    const auto planned = [&](const char* pool, const char* run) {
        child<QLineEdit>(page, "factoryPoolFile")->setText(QString::fromStdString((root / pool).string()));
        panel.setRunDir(QString::fromStdString((root / run).string()));
        const bool ok = page->plan();
        auto pin = Json::parse(readAll(QString::fromStdString((root / run / "run.json").string())).toStdString());
        return std::make_pair(ok && pin.ok() ? pin.value() : Json(), page->planSha());
    };
    const auto withoutArgv = [](const Json& pin) {
        Json copy = Json::parse(pin.dump()).value();
        for (Json& row : copy.mutObject()["cells"].mutArray())
            for (const char* k : {"argv_sha256", "argv", "argv_error"}) row.mutObject().erase(k);
        return QString::fromStdString(sha256Hex(copy.dump()));
    };
    const auto [v1, sha1] = planned("cells.json", "run-v1");
    // this host has no Claude Code program, so the row pins argv_sha256 "" with argv_error: still left out of a version-1 hash
    QVERIFY2(v1.isObject() && !v1.contains("plan_version") && v1["cells"].asArray().front().contains("argv_sha256"),
             qPrintable(page->runStateText()));
    QCOMPARE(sha1, withoutArgv(v1));  // a pool from before: the hash as before MG-4574
    QVERIFY(sha1 != QString::fromStdString(sha256Hex(v1.dump())));
    const auto [v2, sha2] = planned("cells2.json", "run-v2");
    QVERIFY2(v2.isObject() && v2["plan_version"].asInt() == 2, qPrintable(page->runStateText()));
    QCOMPARE(sha2, QString::fromStdString(sha256Hex(v2.dump())));  // version 2: the hash covers the command lines
    QVERIFY(sha2 != withoutArgv(v2));
}

void TestFactoryPanel::runPageUsesThePlannedDialect() {
    QTemporaryDir tmp;
    const fs::path root(tmp.path().toStdString());
    runFixtures(root);
    put(root / "arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"m","cli_version":"9.9.9","allow_continuation":true})");  // served by the planted route below
    put(root / "cells.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a fast funk song","seed":1}]})");
    const fac::RouteResolver routes = [](const fac::Arm&, const fs::path&) -> Result<std::unique_ptr<fac::Route>> {
        return std::unique_ptr<fac::Route>(std::make_unique<CutRoute>());
    };
    for (const bool withDialect : {true, false}) {
        const fs::path run = root / (withDialect ? "funk" : "none");
        {  // factory plan, with and without --dialect funk
            const auto arm = fac::readArm(root / "arm.json");
            QVERIFY(arm.ok());
            std::string sha, schema, poolDialect = "unknown";
            const auto cells = mg::factory::readArmCells(arm.value(), root / "arm.json", root / "cells.json", sha, schema, poolDialect);
            QVERIFY(cells.ok());
            fac::RunOptions ro;
            ro.runDir = run;
            ro.dryRun = ro.replanCaps = true;
            ro.poolSchema = schema;
            ro.planDialect = withDialect ? "funk" : "";
            QVERIFY(fac::runFactory(arm.value(), cells.value(), sha, routes, ro).ok());
        }
        FactoryPanel panel(nullptr, tmp.filePath(QStringLiteral("settings.ini")));
        auto* page = new FactoryRunPage(routes, &panel);
        page->setSynchronous(true);
        panel.setRunPage(page);
        panel.setRunDir(QString::fromStdString(run.string()));
        child<QLineEdit>(page, "factoryArmFile")->setText(QString::fromStdString((root / "arm.json").string()));
        child<QLineEdit>(page, "factoryPoolFile")->setText(QString::fromStdString((root / "cells.json").string()));
        QVERIFY2(page->plan(), qPrintable(page->runStateText()));
        QVERIFY2(page->start(), qPrintable(page->runStateText()));
        const auto states = fac::cellStates(run);
        QVERIFY(states.ok());
        const fs::path attempt = fac::attemptFolder(run, 1, 1);
        const QByteArray record = readAll(QString::fromStdString((attempt / "record.json").string()));
        QVERIFY2(states.value()[0].state == (withDialect ? "replied" : "held"), record.constData());
        if (withDialect) QCOMPARE(readAll(QString::fromStdString((attempt / "joined.txt").string())), QByteArray::fromStdString(kCutSong));
        else QVERIFY2(record.contains("no dialect was given"), record.constData());
        const QByteArray label = withDialect ? "\"dialect\":\"funk\"" : "\"dialect\":\"unknown\"";
        QVERIFY2(readAll(QString::fromStdString((run / "envelope.json").string())).replace(": ", ":").contains(label), "the summary file names the dialect");
    }
}

#include "test_factory_panel.moc"
