// MG-448 quick-start wizard (offscreen; per-user settings in a temporary INI file; song parent folder in a temporary
// folder): spoken names on every page; offline selected and first by default, plan-now on; cancelling on each of the
// four steps creates nothing on disk and a new wizard shows the same values; Create song with defaults: when planning is
// requested the song folder, its database and both stored drafts exist and the ticket matches the stored brief; no
// transport activity; the kept draft is cleared after success; an occupied folder is refused with its file unchanged
// and nothing requested; with planning skipped by the host the song still exists with its brief after reopening.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "brief_panel.h"
#include "document.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "quick_start_wizard.h"

using namespace mg;
using namespace mg::gui;

namespace {
template <class T>
T* child(QWidget& w, const char* name) {
    T* c = w.findChild<T*>(QString::fromLatin1(name));
    if (!c) qFatal("missing child %s", name);
    return c;
}
ai::ProviderProfileRegistry registry() {
    ai::ProviderProfileRegistry reg;
    ai::ProfileCapabilities caps;
    caps.remote = true;
    (void)reg.add(ai::makeProviderProfile(ai::ProviderKind::Claude, "https://api.anthropic.com", "claude-test-model", caps, "Claude").value());
    (void)reg.add(ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234", "qwen-test-27b", {}, "Local Qwen").value());
    return reg;
}
void fill(QuickStartWizard& w, const QString& parent, const QString& title = QStringLiteral("Morning song")) {
    child<QLineEdit>(w, "quickStartTitle")->setText(title);
    composer::SongBrief b;
    b.prompt = "A bright acoustic morning song";
    b.tempo = 100;
    w.briefPanel()->setBrief(b);
    child<QLineEdit>(w, "quickStartParent")->setText(parent);
}
int entries(const QString& dir) { return int(QDir(dir).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size()); }
bool sameCounters(const mg::qt::TransportCounters& a, const mg::qt::TransportCounters& b) {
    return a.attempts == b.attempts && a.hostLookups == b.hostLookups && a.networkObjects == b.networkObjects;
}
}  // namespace

class TestQuickStartWizard : public QObject {
    Q_OBJECT
private slots:
    void defaultsAndNames() {
        QTemporaryDir cfg;
        QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
        StudioDocument doc;
        QuickStartWizard w(&doc, settings, registry());
        w.show();
        auto* list = child<QListWidget>(w, "quickStartProviders");
        QCOMPARE(list->count(), 3);
        QCOMPARE(list->currentRow(), 0);
        QCOMPARE(QString::fromStdString(w.draft().provider.id), QString::fromStdString(ai::offlineProviderProfile().id));
        QVERIFY(child<QCheckBox>(w, "quickStartPlanNow")->isChecked());
        QCOMPARE(w.step(), composer::QuickStartStep::Brief);
        const auto defects = namingDefects(&w);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
    }

    void cancelOnEachStepKeepsDraft() {
        for (int stop = 0; stop < 4; ++stop) {
            QTemporaryDir cfg, songs;
            QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
            {
                StudioDocument doc;
                QuickStartWizard w(&doc, settings, registry());
                fill(w, songs.path(), QStringLiteral("Cancel %1").arg(stop));
                child<QListWidget>(w, "quickStartProviders")->setCurrentRow(2);
                for (int i = 0; i < stop; ++i) QVERIFY2(w.next(), qPrintable(w.statusText()));
                QCOMPARE(int(w.step()), stop);
                w.cancelWizard();
                QVERIFY(w.createdDir().isEmpty());
            }
            QCOMPARE(entries(songs.path()), 0);  // nothing created on disk
            StudioDocument doc2;
            QVERIFY(!doc2.workspaceService());
            QuickStartWizard again(&doc2, settings, registry());
            const auto d = again.draft();
            QCOMPARE(QString::fromStdString(d.title), QStringLiteral("Cancel %1").arg(stop));
            QCOMPARE(QString::fromStdString(d.brief.prompt), QStringLiteral("A bright acoustic morning song"));
            QCOMPARE(QDir::cleanPath(QString::fromStdString(d.parent)), QDir::cleanPath(songs.path()));
            QCOMPARE(child<QListWidget>(again, "quickStartProviders")->currentRow(), 2);
        }
    }

    void createBeforeGeneration() {
        QTemporaryDir cfg, songs;
        QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
        StudioDocument doc;
        QuickStartWizard w(&doc, settings, registry());
        fill(w, songs.path());
        const auto counters = mg::qt::transportCounters();
        QString createdSignal;
        connect(&w, &QuickStartWizard::songCreated, this, [&](const QString& d) { createdSignal = d; });
        int planned = 0;
        bool persistedFirst = false;
        connect(&w, &QuickStartWizard::planRequested, this, [&](const composer::BriefTicket& t) {
            ++planned;
            const QString dir = QDir(songs.path()).filePath(QStringLiteral("Morning song"));
            const bool db = QFile::exists(QDir(dir).filePath(QStringLiteral("workspace.sqlite")));
            auto bundle = ws::latestDrafts(*doc.workspaceService(), doc.bridge()->branch());
            persistedFirst = db && !createdSignal.isEmpty() && bundle.ok() && bundle.value().get(composer::kBriefDraftKey) == t.text &&
                             sha256Hex(t.text) == t.hash && bundle.value().get(composer::kProviderDraftKey).has_value();
            // MG-450: the request is in the new song's prompt history before it is handed on
            auto history = composer::listPrompts(*doc.workspaceService());
            persistedFirst = persistedFirst && history.ok() && history.value().size() == 1 && history.value()[0].source == "quick_start";
        });
        QVERIFY(w.next());
        QVERIFY(w.next());
        QVERIFY(w.next());  // three Next presses, then Create song
        QCOMPARE(w.step(), composer::QuickStartStep::Review);
        QVERIFY2(w.createSong(), qPrintable(w.statusText()));
        QCOMPARE(planned, 1);
        QVERIFY(persistedFirst);
        QVERIFY(sameCounters(counters, mg::qt::transportCounters()));
        QVERIFY(!settings.contains(QuickStartWizard::settingsKey()));  // the draft now lives in the song
        auto choice = ws::latestDrafts(*doc.workspaceService(), doc.bridge()->branch());
        QVERIFY(choice.ok());
        auto ref = composer::parseProviderChoice(*choice.value().get(composer::kProviderDraftKey));
        QVERIFY(ref.ok() && ref.value().id == ai::offlineProviderProfile().id);
    }

    void occupiedFolderRefused() {
        QTemporaryDir cfg, songs;
        QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
        const QString dir = QDir(songs.path()).filePath(QStringLiteral("Morning song"));
        QVERIFY(QDir().mkpath(dir));
        QFile f(QDir(dir).filePath(QStringLiteral("notes.txt")));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("keep me");
        f.close();
        StudioDocument doc;
        QuickStartWizard w(&doc, settings, registry());
        fill(w, songs.path());
        int planned = 0;
        connect(&w, &QuickStartWizard::planRequested, this, [&](const composer::BriefTicket&) { ++planned; });
        QVERIFY(w.next());
        QVERIFY(w.next());
        QVERIFY(!w.next());  // the location page refuses the occupied folder
        QVERIFY(w.statusText().contains(QStringLiteral("not empty")));
        QVERIFY(!w.createSong());
        QCOMPARE(planned, 0);
        QCOMPARE(entries(dir), 1);
        QVERIFY(!doc.workspaceService());
    }

    void keptDraftRecovery() {
        QTemporaryDir cfg;
        QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
        // a malformed kept draft: the wizard starts empty and says so; the stored text is not used
        settings.setValue(QuickStartWizard::settingsKey(), QStringLiteral("{not a draft"));
        {
            StudioDocument doc;
            QuickStartWizard w(&doc, settings, registry());
            QVERIFY(w.statusText().contains(QStringLiteral("could not be read")));
            QVERIFY(w.draft().title.empty());
        }
        // a kept draft naming a provider that is no longer configured: reported, never replaced by another remote one
        composer::QuickStartDraft d;
        d.title = "Kept";
        d.brief.prompt = "kept idea";
        d.provider = ai::referenceTo(ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:9999", "gone-model", {}, "Gone").value());
        settings.setValue(QuickStartWizard::settingsKey(), QString::fromStdString(composer::quickStartToText(d)));
        StudioDocument doc;
        QuickStartWizard w(&doc, settings, registry());
        QVERIFY(w.statusText().contains(QStringLiteral("not configured")));
        QCOMPARE(QString::fromStdString(w.draft().provider.id), QString::fromStdString(ai::offlineProviderProfile().id));
        // every interactive control takes keyboard focus
        for (QWidget* c : w.findChildren<QWidget*>()) {
            if (!c->objectName().startsWith(QStringLiteral("quickStart"))) continue;
            if (qobject_cast<QLabel*>(c) || c->objectName() == QStringLiteral("quickStartWizard")) continue;
            QVERIFY2(c->focusPolicy() & Qt::TabFocus, qPrintable(c->objectName()));
        }
    }

    void planningSkippedKeepsSong() {
        QTemporaryDir cfg, songs;
        QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
        QString dir;
        {
            StudioDocument doc;
            QuickStartWizard w(&doc, settings, registry());
            fill(w, songs.path());
            w.setPlanGate([] { return false; });  // the host cancels planning after creation
            int planned = 0;
            connect(&w, &QuickStartWizard::planRequested, this, [&](const composer::BriefTicket&) { ++planned; });
            QVERIFY(w.next() && w.next() && w.next());
            QVERIFY(w.createSong());
            QCOMPARE(planned, 0);
            dir = w.createdDir();
            QVERIFY(!dir.isEmpty());
        }
        StudioDocument reopened;
        QVERIFY(reopened.attachWorkspace(dir, "Morning song").ok());
        auto b = composer::loadBriefDraft(*reopened.workspaceService(), reopened.bridge()->branch());
        QVERIFY(b.ok() && b.value().has_value());
        QCOMPARE(QString::fromStdString(b.value()->prompt), QStringLiteral("A bright acoustic morning song"));
    }
};

MG_QTEST_MAIN(test_quick_start_wizard, TestQuickStartWizard)
#include "test_quick_start_wizard.moc"
