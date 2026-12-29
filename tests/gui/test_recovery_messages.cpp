// MG-1077 recovery messages for an invalid brief and a failed export (Studio 2.0 shell, offscreen, no provider).
// - briefRefusals: on the Compose page each reachable shell.simple code (empty brief, too long; tempo, length and style
//   through settings outside the page's ranges) shows recoveryText(recoveryMessage(code, facts)), the code in the
//   tooltip and accessible description, keeps the typed brief and settings, focuses the description and leaves the song
//   and its revision unchanged; key and plan cannot be produced from the page's controls (recorded not_run). In the
//   quick-start wizard the title and empty-brief refusals read from the catalogue and focus their field.
// - exportFaults: routes compose_export, file_production, file_bundle and assistant x faults missing_folder,
//   existing_destination, write_failure (injected after the first file) and read_only_folder (POSIX permission bits;
//   Windows: not_run with the reason): catalogue text, song hash and revision unchanged, destination listing (names
//   and sizes) unchanged with no staging folder left, exportAttempts() +1 and still +1 after 2 s of events.
// - interruptedExport (MG-1041): a bundle left aside by a stopped export is renamed back and Cancel says so; two such
//   folders are refused and the visible message names both.
// - notABundle (MG-1041): a folder with the person's own files is refused without a question and stays as it is; the
//   question about an empty folder does not call it a bundle.
// - otherFilesInBundle (MG-4876): a bundle that also holds a file of the person is refused without a question, the visible
//   message names the file; without it the question comes and does not say that own files are removed.
// - The same code reads the same on every route that raises it (production.no_parent: compose, file, assistant).
// - Writes midigenesis.recovery_report/1 to MG_RECOVERY_REPORT when set (last test function) and re-reads it.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QHash>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSaveFile>
#include <QSettings>
#include <QSpinBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <algorithm>
#include <functional>

#include "brief_panel.h"
#include "document.h"
#include "export_assistant_dialog.h"
#include "mainwindow.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/shell/recovery.h"
#include "midigenesis/shell/simple.h"
#include "quick_start_wizard.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::FlowState;

namespace {
MainWindow::Options opts(const QString& dir, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = dir + "/settings.ini";
    o.journalPath = dir + "/recovery.mgj";
    o.libraryPath = dir + "/library.sqlite";
    o.extensionDir = dir + "/extensions";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    return o;
}
QWidget* focus() { return QApplication::focusWidget(); }
void settle() {
    for (int i = 0; i < 8; ++i) QCoreApplication::processEvents();
}
bool waitFor(const std::function<bool()>& ok, int ms = 120000) {
    QElapsedTimer t;
    t.start();
    while (!ok()) {
        if (t.elapsed() > ms) return false;
        QTest::qWait(20);
    }
    return true;
}
bool showActive(QWidget& w) {
    w.show();
    if (!QTest::qWaitForWindowExposed(&w)) return false;
    w.activateWindow();
    return QTest::qWaitForWindowActive(&w);
}
QString catalogueText(std::string_view code, const shell::RecoveryFacts& f = {}) {
    return QString::fromStdString(shell::recoveryText(shell::recoveryMessage(code, f)));
}
shell::RecoveryFacts named(const QString& n) {
    shell::RecoveryFacts f;
    f.name = n.toStdString();
    return f;
}
// Names and sizes of every entry under `root` (hidden ones too: a staging folder would show), sorted.
QStringList listing(const QString& root) {
    QStringList out;
    if (!QDir(root).exists()) return {QStringLiteral("(absent)")};
    QDirIterator it(root, QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString p = it.next();
        out << QStringLiteral("%1\t%2").arg(QDir(root).relativeFilePath(p)).arg(QFileInfo(p).isDir() ? -1 : QFileInfo(p).size());
    }
    out.sort();
    return out;
}

// A folder the exporter takes for a complete bundle: the manifest and the one file it lists.
bool plantBundle(const QString& folder) {
    if (!QDir().mkpath(folder)) return false;
    QFile song(folder + "/full_composition.mid"), manifest(folder + "/manifest.json");
    return song.open(QIODevice::WriteOnly) && song.write("old export") > 0 && manifest.open(QIODevice::WriteOnly) &&
           manifest.write(R"({"schema": "midigenesis.bundle", "files": {"full_composition.mid": "-"}})") > 0;
}

struct BriefCase {
    QString surface, code, message, outcome, reason;
    bool kept = false, focused = false, songUnchanged = false;
};
struct FaultCase {
    QString route, fault, code, message, outcome, reason;
    bool songUnchanged = false, listingUnchanged = false, stagingAbsent = false;
    int attempts = 0;
};
QList<BriefCase> g_brief;
QList<FaultCase> g_faults;
}  // namespace

class TestRecoveryMessages : public QObject {
    Q_OBJECT
private slots:
    void briefRefusals();
    void wizardRefusals();
    void exportFaults();
    void interruptedExport();
    void notABundle();
    void otherFilesInBundle();
    void report();
};

void TestRecoveryMessages::briefRefusals() {
    QTemporaryDir d, ws;
    MainWindow w(opts(d.path(), ws.path()));
    QVERIFY(showActive(w));
    SimpleComposePage* p = w.studioShell()->composePage();
    auto* state = p->findChild<QLabel*>(QStringLiteral("simpleState"));
    auto* tempo = p->findChild<QSpinBox*>(QStringLiteral("simpleTempo"));
    auto* length = p->findChild<QSpinBox*>(QStringLiteral("simpleLength"));
    auto* style = p->findChild<QComboBox*>(QStringLiteral("simpleStyle"));
    QVERIFY(state && tempo && length && style);
    StudioDocument* doc = w.document();
    const int tempoUnset = tempo->value(), lengthUnset = length->value();
    struct Setup {
        QString code, prompt;
        std::function<void()> settings;
        shell::RecoveryFacts facts;
    };
    shell::RecoveryFacts tf;
    tf.value = "250";
    tf.range = "40-200";
    shell::RecoveryFacts lf;
    lf.value = "5000";
    lf.range = "60-1200";
    const QList<Setup> setups{
        {"shell.simple.empty_brief", "", {}, {}},
        {"shell.simple.prompt_too_long", QString(int(shell::kMaxPromptChars) + 1, QLatin1Char('a')), {}, {}},
        {"shell.simple.tempo", "calm piano", [&] { tempo->setRange(0, 999); tempo->setValue(250); }, tf},
        {"shell.simple.length", "calm piano", [&] { length->setRange(0, 99999); length->setValue(5000); }, lf},
        {"shell.simple.genre", "calm piano", [&] { style->addItem(QStringLiteral("Unknown style"), QStringLiteral("zzz-no-style")); style->setCurrentIndex(style->count() - 1); },
         named("zzz-no-style")},
    };
    for (const auto& s : setups) {
        tempo->setValue(tempoUnset);
        length->setValue(lengthUnset);
        style->setCurrentIndex(0);
        p->promptEdit()->setPlainText(s.prompt);
        if (s.settings) s.settings();
        const std::string hash = edit::canonicalEventHash(doc->comp());
        const QString token = doc->revisionToken();
        const int tempoBefore = tempo->value(), lengthBefore = length->value(), styleBefore = style->currentIndex();
        // Ctrl+Enter in the description (focus moves away first so the refusal's focus move is observed)
        p->promptEdit()->setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(focus() == p->promptEdit());
        QTest::keyClick(focus(), Qt::Key_Return, Qt::ControlModifier);
        settle();
        BriefCase c{QStringLiteral("compose_page"), s.code, state->text()};
        c.kept = p->promptEdit()->toPlainText() == s.prompt && tempo->value() == tempoBefore && length->value() == lengthBefore && style->currentIndex() == styleBefore;
        c.focused = focus() == p->promptEdit();
        c.songUnchanged = edit::canonicalEventHash(doc->comp()) == hash && doc->revisionToken() == token;
        const bool ok = c.message == catalogueText(s.code.toStdString(), s.facts) && state->toolTip().contains(s.code) &&
                        state->accessibleDescription().contains(s.code) && c.kept && c.focused && c.songUnchanged && p->flow().state() != FlowState::Creating;
        c.outcome = ok ? QStringLiteral("passed") : QStringLiteral("failed");
        g_brief << c;
        QVERIFY2(ok, qPrintable(QStringLiteral("%1: '%2' tooltip '%3'").arg(s.code, c.message, state->toolTip())));
        QVERIFY(!c.message.contains(s.code));  // no internal code in the visible text
    }
    for (const char* code : {"shell.simple.key", "shell.simple.plan"})
        g_brief << BriefCase{QStringLiteral("compose_page"), QString::fromLatin1(code), QString(), QStringLiteral("not_run"),
                             QStringLiteral("the page's controls cannot produce this refusal (its key list and planner accept every choice)")};
    // fixing the brief clears the refusal
    tempo->setValue(tempoUnset);
    length->setValue(lengthUnset);
    style->setCurrentIndex(0);
    p->promptEdit()->setPlainText(QStringLiteral("calm piano"));
    QVERIFY(state->toolTip().isEmpty());
}

void TestRecoveryMessages::wizardRefusals() {
    QTemporaryDir cfg, songs;
    QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
    StudioDocument doc;
    QuickStartWizard w(&doc, settings, ai::ProviderProfileRegistry{});
    QVERIFY(showActive(w));
    auto* title = w.findChild<QLineEdit*>(QStringLiteral("quickStartTitle"));
    QVERIFY(title);
    w.findChild<QLineEdit*>(QStringLiteral("quickStartParent"))->setText(songs.path());
    auto statusLabel = [&]() -> QLabel* {
        for (QLabel* l : w.findChildren<QLabel*>())
            if (l->text() == w.statusText() && !l->text().isEmpty()) return l;
        return nullptr;
    };
    auto* prompt = w.briefPanel()->findChild<QPlainTextEdit*>();
    QVERIFY(prompt);
    struct Setup {
        QString code, title;
        composer::SongBrief brief;
        QWidget* field;
    };
    composer::SongBrief filled;
    filled.prompt = "A bright acoustic morning song";
    const QList<Setup> setups{{"composer.quickstart.title", QStringLiteral("Morning") + QChar(0x07), filled, title},
                              {"composer.brief.empty", QStringLiteral("Morning"), composer::SongBrief{}, prompt}};
    for (const auto& s : setups) {
        title->setText(s.title);
        w.briefPanel()->setBrief(s.brief);
        w.findChild<QWidget*>(QStringLiteral("quickStartProviders"))->setFocus();
        QVERIFY(!w.next());
        settle();
        BriefCase c{QStringLiteral("quick_start_wizard"), s.code, w.statusText()};
        c.kept = title->text() == s.title && prompt->toPlainText().toStdString() == s.brief.prompt;
        c.focused = focus() == s.field;
        c.songUnchanged = !doc.workspaceService() && QDir(songs.path()).isEmpty();
        QLabel* l = statusLabel();
        const bool ok = c.message == catalogueText(s.code.toStdString()) && l && l->toolTip().contains(s.code) && c.kept && c.focused && c.songUnchanged;
        c.outcome = ok ? QStringLiteral("passed") : QStringLiteral("failed");
        g_brief << c;
        QVERIFY2(ok, qPrintable(QStringLiteral("%1: '%2' focus %3").arg(s.code, c.message, focus() ? focus()->objectName() : "none")));
    }
    for (const char* code : {"composer.brief.limit", "composer.brief.artist_reference", "composer.quickstart.limit"})
        g_brief << BriefCase{QStringLiteral("quick_start_wizard"), QString::fromLatin1(code), QString(), QStringLiteral("not_run"),
                             QStringLiteral("not raised on the brief step (checked later or by another field rule); the catalogue covers it (core.shell_recovery)")};
    w.cancelWizard();
}

void TestRecoveryMessages::exportFaults() {
    QTemporaryDir d, ws, root;
    MainWindow w(opts(d.path(), ws.path()));
    QVERIFY(showActive(w));
    SimpleComposePage* p = w.studioShell()->composePage();
    p->promptEdit()->setPlainText(QStringLiteral("calm piano in c, about one minute"));
    QVERIFY(p->create());
    QVERIFY(waitFor([&] { return p->flow().state() != FlowState::Creating; }));
    QCOMPARE(p->flow().state(), FlowState::Created);
    StudioDocument* doc = w.document();
    const QString safe = QString::fromStdString(exporter::safeFileName(doc->comp().title));
    QString folder;
    w.setExportFolderProvider([&] { return folder; });
    p->setExportFolderProvider([&] { return folder; });
    ExportAssistantDialog* dlg = w.exportAssistant();
    dlg->setConfirmReplace([](const std::vector<std::string>&) { return false; });  // the person keeps existing files
    QStringList routes{"compose_export", "file_production", "file_bundle", "assistant"};
    QStringList faults{"missing_folder", "existing_destination", "write_failure", "read_only_folder"};
    QHash<QString, QString> noParentText;
    int n = 0;
    for (const QString& route : routes) {
        for (const QString& fault : faults) {
            FaultCase c{route, fault};
            const QString parent = root.filePath(QStringLiteral("case-%1").arg(++n));
            folder = parent;
            const bool bundle = route == QStringLiteral("file_bundle");
            if (fault == QStringLiteral("missing_folder")) {
                c.code = bundle ? "bundle.no_parent" : "production.no_parent";  // parent never created
            } else {
                QVERIFY(QDir().mkpath(parent));
            }
            if (fault == QStringLiteral("existing_destination")) {
                QVERIFY(QDir().mkpath(QDir(parent).filePath(safe)));
                if (bundle) {  // MG-1041, MG-4876: only a bundle without other files leads to the question
                    QVERIFY(plantBundle(QDir(parent).filePath(safe)));
                } else {
                    QFile old(QDir(parent).filePath(safe + "/" + safe + ".mid"));
                    QVERIFY(old.open(QIODevice::WriteOnly) && old.write("old export") > 0);
                }
                c.code = bundle || route == QStringLiteral("assistant") ? "bundle.cancelled" : "production.exists";
            }
            if (fault == QStringLiteral("write_failure")) {
                w.setNextExportFailAfterFile(bundle ? QStringLiteral("full_composition.mid") : safe + ".mid");
                c.code = bundle ? "bundle.io" : "production.io";
            }
            if (fault == QStringLiteral("read_only_folder")) {
#ifdef Q_OS_WIN
                c.outcome = QStringLiteral("not_run");
                c.reason = QStringLiteral("platform cannot simulate a read-only folder without changing security settings");
                g_faults << c;
                continue;
#else
                QFile::setPermissions(parent, QFileDevice::ReadOwner | QFileDevice::ExeOwner | QFileDevice::ReadGroup | QFileDevice::ExeGroup |
                                                  QFileDevice::ReadOther | QFileDevice::ExeOther);  // 0555
                // the assistant fails first at its staging folder (export_assistant.cpp, export.io); the other routes write
                // into the folder and fail there (bundle.io / production.io); all three show the same io sentences
                c.code = route == QStringLiteral("assistant") ? "export.io" : bundle ? "bundle.io" : "production.io";
#endif
            }
            const std::string hash = edit::canonicalEventHash(doc->comp());
            const QString token = doc->revisionToken();
            const QStringList before = listing(parent);
            const int attempts = w.exportAttempts();
            // the MG-1041 question (bundle over an existing folder) is answered Cancel with Escape
            QTimer::singleShot(0, &w, [&] {
                if (!bundle || fault != QStringLiteral("existing_destination")) return;
                QTRY_VERIFY(QApplication::activeModalWidget() != nullptr);
                QTest::keyClick(QApplication::activeModalWidget(), Qt::Key_Escape);
            });
            if (route == QStringLiteral("compose_export")) {
                QVERIFY(!p->exportMidi());
                c.message = p->exportStateLabel()->text();
            } else if (route == QStringLiteral("assistant")) {
                dlg->setFolder(parent);
                dlg->prepare();
                (void)dlg->run();
                c.message = dlg->planText().section(QLatin1Char('\n'), 0, 0);
            } else {
                w.findChild<QAction*>(bundle ? QStringLiteral("actionExportBundle") : QStringLiteral("actionExportProductionMidi"))->trigger();
                settle();
                c.message = w.statusBar()->currentMessage();
            }
            const int afterOnce = w.exportAttempts() - attempts;
            QTest::qWait(2000);  // nothing is retried or resent by itself
            c.attempts = w.exportAttempts() - attempts;
#ifndef Q_OS_WIN
            if (fault == QStringLiteral("read_only_folder")) QFile::setPermissions(parent, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
#endif
            c.songUnchanged = edit::canonicalEventHash(doc->comp()) == hash && doc->revisionToken() == token;
            const QStringList after = listing(parent);
            c.listingUnchanged = after == before;
            c.stagingAbsent = std::none_of(after.begin(), after.end(), [](const QString& e) { return e.contains(".partial-") || e.contains(".assistant-") || e.contains(".staging"); });
            const shell::RecoveryFacts facts = fault == QStringLiteral("missing_folder") ? named(parent) : fault == QStringLiteral("existing_destination") ? named(safe) : shell::RecoveryFacts{};
            const QString expected = catalogueText(c.code.toStdString(), facts);
            const bool ok = c.message == expected && c.songUnchanged && c.listingUnchanged && c.stagingAbsent && c.attempts == 1 && afterOnce == 1;
            c.outcome = ok ? QStringLiteral("passed") : QStringLiteral("failed");
            g_faults << c;
            QVERIFY2(ok, qPrintable(QStringLiteral("%1/%2: '%3' expected '%4'; song %5 listing %6 staging-absent %7 attempts %8")
                                        .arg(route, fault, c.message, expected)
                                        .arg(c.songUnchanged).arg(c.listingUnchanged).arg(c.stagingAbsent).arg(c.attempts)));
            QVERIFY(!c.message.contains(root.path()) && !c.message.contains(QDir::toNativeSeparators(root.path())));  // names only
            if (c.code == QStringLiteral("production.no_parent")) noParentText.insert(route, c.message.replace(QStringLiteral("case-%1").arg(n), QStringLiteral("<name>")));
        }
    }
    // US3: one code, one text on every route that raises it
    QCOMPARE(noParentText.size(), 3);
    QCOMPARE(noParentText.value("compose_export"), noParentText.value("file_production"));
    QCOMPARE(noParentText.value("file_production"), noParentText.value("assistant"));
}

void TestRecoveryMessages::interruptedExport() {
    QTemporaryDir d, ws, root;
    MainWindow w(opts(d.path(), ws.path()));
    QVERIFY(showActive(w));
    const QString safe = QString::fromStdString(exporter::safeFileName(w.document()->comp().title));
    QString folder = root.filePath(QStringLiteral("one"));
    w.setExportFolderProvider([&] { return folder; });
    const QString first = safe + QStringLiteral(".previous-1a2b-123456789abc-1"), second = safe + QStringLiteral(".previous-1a2b-123456789abd-2");
    auto* action = w.findChild<QAction*>(QStringLiteral("actionExportBundle"));
    QVERIFY(action);

    QVERIFY(plantBundle(folder + "/" + first));
    QString question;
    QTimer::singleShot(0, &w, [&] {
        QTRY_VERIFY(QApplication::activeModalWidget() != nullptr);
        if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) question = box->text();
        QTest::keyClick(QApplication::activeModalWidget(), Qt::Key_Escape);
    });
    action->trigger();
    settle();
    QVERIFY2(question.contains(QStringLiteral("was put back")), qPrintable(question));
    shell::RecoveryFacts back = named(safe);
    back.putBack = true;
    QCOMPARE(w.statusBar()->currentMessage(), catalogueText("bundle.cancelled", back));
    QCOMPARE(QDir(folder).entryList(QDir::Dirs | QDir::NoDotAndDotDot), QStringList{safe});

    folder = root.filePath(QStringLiteral("two"));
    QVERIFY(plantBundle(folder + "/" + first) && plantBundle(folder + "/" + second));
    const QStringList before = listing(folder);
    action->trigger();  // refused without a question
    settle();
    const QString message = w.statusBar()->currentMessage();
    QVERIFY2(message.contains(first) && message.contains(second) && message.contains(QStringLiteral("move these folders away")), qPrintable(message));
    QCOMPARE(listing(folder), before);
}

void TestRecoveryMessages::notABundle() {
    QTemporaryDir d, ws, root;
    MainWindow w(opts(d.path(), ws.path()));
    QVERIFY(showActive(w));
    const QString safe = QString::fromStdString(exporter::safeFileName(w.document()->comp().title));
    QString folder = root.filePath(QStringLiteral("own"));
    w.setExportFolderProvider([&] { return folder; });
    auto* action = w.findChild<QAction*>(QStringLiteral("actionExportBundle"));
    QVERIFY(action);

    QVERIFY(QDir().mkpath(folder + "/" + safe));
    QFile mine(folder + "/" + safe + "/mine.txt");
    QVERIFY(mine.open(QIODevice::WriteOnly) && mine.write("my recordings") > 0);
    mine.close();
    const QStringList before = listing(folder);
    action->trigger();  // returns at once: no question is open
    settle();
    shell::RecoveryFacts foreign = named(safe);
    foreign.notABundle = true;
    QCOMPARE(w.statusBar()->currentMessage(), catalogueText("bundle.exists", foreign));
    QCOMPARE(listing(folder), before);

    folder = root.filePath(QStringLiteral("empty"));
    QVERIFY(QDir().mkpath(folder + "/" + safe));
    QString question;
    QTimer::singleShot(0, &w, [&] {
        QTRY_VERIFY(QApplication::activeModalWidget() != nullptr);
        if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) question = box->text();
        QTest::keyClick(QApplication::activeModalWidget(), Qt::Key_Escape);
    });
    action->trigger();
    settle();
    QVERIFY2(question.startsWith(QStringLiteral("An empty folder named")), qPrintable(question));
    QCOMPARE(w.statusBar()->currentMessage(), catalogueText("bundle.cancelled", named(safe)));
    QVERIFY(QDir(folder + "/" + safe).isEmpty());
}

void TestRecoveryMessages::otherFilesInBundle() {
    QTemporaryDir d, ws, root;
    MainWindow w(opts(d.path(), ws.path()));
    QVERIFY(showActive(w));
    const QString safe = QString::fromStdString(exporter::safeFileName(w.document()->comp().title));
    const QString folder = root.filePath(QStringLiteral("own"));
    w.setExportFolderProvider([&] { return folder; });
    auto* action = w.findChild<QAction*>(QStringLiteral("actionExportBundle"));
    QVERIFY(action);
    QVERIFY(plantBundle(folder + "/" + safe));
    QFile mine(folder + "/" + safe + "/vocal.wav");
    QVERIFY(mine.open(QIODevice::WriteOnly) && mine.write("my recordings") > 0);
    mine.close();
    const QStringList before = listing(folder);
    bool asked = false;
    QTimer watch;  // a question would block the export: close it and remember
    connect(&watch, &QTimer::timeout, &w, [&] {
        if (auto* box = QApplication::activeModalWidget()) { asked = true; QTest::keyClick(box, Qt::Key_Escape); }
    });
    watch.start(50);
    action->trigger();
    settle();
    watch.stop();
    QVERIFY(!asked);
    const QString message = w.statusBar()->currentMessage();
    QVERIFY2(message.contains(QStringLiteral("'vocal.wav'")) && message.contains(QStringLiteral("nothing was changed")), qPrintable(message));
    QCOMPARE(listing(folder), before);

    QVERIFY(QFile::remove(folder + "/" + safe + "/vocal.wav"));
    QString question;
    QTimer::singleShot(0, &w, [&] {
        QTRY_VERIFY(QApplication::activeModalWidget() != nullptr);
        if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) question = box->text();
        QTest::keyClick(QApplication::activeModalWidget(), Qt::Key_Escape);
    });
    action->trigger();
    settle();
    QVERIFY2(question.startsWith(QStringLiteral("A bundle named")) && !question.contains(QStringLiteral("yourself")), qPrintable(question));
}

void TestRecoveryMessages::report() {
    QJsonArray brief, faults;
    for (const auto& c : g_brief)
        brief.append(QJsonObject{{"surface", c.surface}, {"code", c.code}, {"message", c.message}, {"brief_kept", c.kept}, {"focus_on_field", c.focused},
                                 {"song_unchanged", c.songUnchanged}, {"outcome", c.outcome}, {"reason", c.reason}});
    for (const auto& c : g_faults)
        faults.append(QJsonObject{{"route", c.route}, {"fault", c.fault}, {"code", c.code}, {"message", c.message}, {"song_unchanged", c.songUnchanged},
                                  {"listing_unchanged", c.listingUnchanged}, {"staging_absent", c.stagingAbsent}, {"attempts", c.attempts},
                                  {"outcome", c.outcome}, {"reason", c.reason}});
    const QJsonObject log{{"schema", "midigenesis.recovery_report/1"},
                          {"evidence_kind", "automated software run on the offscreen platform; not a human observation"},
                          {"brief_cases", brief},
                          {"fault_cases", faults},
                          {"human_comprehension", "not evaluated"}};
    QJsonObject reread = log;
    if (const QByteArray path = qgetenv("MG_RECOVERY_REPORT"); !path.isEmpty()) {
        QSaveFile f(QString::fromLocal8Bit(path));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QJsonDocument(log).toJson(QJsonDocument::Indented));
        QVERIFY(f.commit());
        QFile in(QString::fromLocal8Bit(path));
        QVERIFY(in.open(QIODevice::ReadOnly));
        reread = QJsonDocument::fromJson(in.readAll()).object();
    }
    QCOMPARE(reread.value("schema").toString(), QStringLiteral("midigenesis.recovery_report/1"));
    QCOMPARE(reread.value("human_comprehension").toString(), QStringLiteral("not evaluated"));
    if (!g_faults.isEmpty()) QCOMPARE(reread.value("fault_cases").toArray().size(), 16);
    for (const auto& v : reread.value("fault_cases").toArray())
        for (const char* k : {"route", "fault", "code", "message", "song_unchanged", "listing_unchanged", "staging_absent", "attempts", "outcome", "reason"})
            QVERIFY2(v.toObject().contains(k), k);
    for (const auto& v : reread.value("brief_cases").toArray()) {
        const QString o = v.toObject().value("outcome").toString();
        QVERIFY(o == "passed" || (o == "not_run" && !v.toObject().value("reason").toString().isEmpty()));
    }
}

MG_QTEST_MAIN(test_recovery_messages, TestRecoveryMessages)
#include "test_recovery_messages.moc"
