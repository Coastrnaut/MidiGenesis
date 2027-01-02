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
#include "midigenesis/qt/usersettings.h"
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

    // MG-4932 AC-1: a text over its limit comes back whole, the status line asks to shorten it, and Next still refuses it.
    void overLimitTextsComeBack() {
        const QString words = QStringLiteral("A field is longer than its limit or is not valid text. Shorten that field and continue.");
        const QString kana(composer::kMaxTitleBytes, QChar(0x3042));  // fits the field, three bytes each when stored
        const auto prompt = [](QuickStartWizard& w) { return w.briefPanel()->findChild<QPlainTextEdit*>(QStringLiteral("briefPrompt")); };
        for (const int bytes : {int(composer::kMaxPromptBytes) + 1, 1024 * 1024}) {
            QTemporaryDir cfg, songs;
            QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
            const QString typed = QString(bytes - 4, QLatin1Char('a')) + QStringLiteral(" end");
            {
                StudioDocument doc;
                QuickStartWizard w(&doc, settings, registry());
                fill(w, songs.path());
                QVERIFY(prompt(w));
                prompt(w)->setPlainText(typed);
                QVERIFY(!w.next());
                QVERIFY(w.statusText().contains(QStringLiteral("16 KiB")));
                w.close();
            }
            StudioDocument doc;
            QuickStartWizard again(&doc, settings, registry());
            QVERIFY(prompt(again)->toPlainText() == typed);  // QCOMPARE would print the whole text
            QCOMPARE(QString::fromStdString(again.draft().title), QStringLiteral("Morning song"));
            QCOMPARE(again.draft().brief.tempo.value_or(0), 100.0);
            QCOMPARE(again.statusText(), words);
            const auto* status = child<QLabel>(again, "quickStartStatus");
            QVERIFY(status->toolTip().contains(QStringLiteral("composer.brief.limit")) && status->accessibleDescription().contains(QStringLiteral("composer.brief.limit")));
            QVERIFY(!again.next());
            QVERIFY(prompt(again)->toPlainText() == typed);
            prompt(again)->setPlainText(typed.right(100));
            QVERIFY2(again.next(), qPrintable(again.statusText()));
            QVERIFY(again.draft().brief.reading == QuickStartWizard(&doc, settings, registry()).draft().brief.reading);  // kept as read
            QVERIFY(!doc.workspaceService() && entries(songs.path()) == 0);
        }
        // the other texts, each alone
        const QString line(int(composer::kMaxConstraintBytes) + 1, QLatin1Char('c'));
        const QString folder = QDir::toNativeSeparators(QDir::tempPath()) + QDir::separator() + QString(int(composer::kMaxParentBytes), QLatin1Char('f'));
        const QList<std::pair<QByteArray, QString>> texts{{"title", kana}, {"mood", kana}, {"folder", folder}, {"instrument", line}, {"constraint", line}};
        for (const auto& [field, text] : texts) {
            QTemporaryDir cfg;
            QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
            composer::QuickStartDraft typed;
            {
                StudioDocument doc;
                QuickStartWizard w(&doc, settings, registry());
                fill(w, cfg.path());
                composer::SongBrief b = w.briefPanel()->brief();
                if (field == "title") child<QLineEdit>(w, "quickStartTitle")->setText(text);
                if (field == "folder") child<QLineEdit>(w, "quickStartParent")->setText(text);
                if (field == "mood") b.mood = text.toStdString();
                if (field == "instrument") b.instruments = {"Piano", text.toStdString()};
                if (field == "constraint") b.constraints = {text.toStdString(), "no drums"};
                w.briefPanel()->setBrief(b);
                typed = w.draft();
                w.cancelWizard();
            }
            QVERIFY2(!composer::parseQuickStart(composer::quickStartToText(typed)).ok(), field.constData());  // the case holds a text over its limit
            StudioDocument doc;
            QuickStartWizard again(&doc, settings, registry());
            QVERIFY2(again.draft() == typed, field.constData());
            QVERIFY2(again.statusText() == words, qPrintable(QString::fromLatin1(field) + ": " + again.statusText()));
        }
        // the provider of the draft is gone as well: both are said, the limit first
        QTemporaryDir cfg;
        QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
        composer::QuickStartDraft d;
        d.brief.prompt = std::string(composer::kMaxPromptBytes + 1, 'a');
        d.provider = ai::referenceTo(ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:9999", "gone-model", {}, "Gone").value());
        settings.setValue(QuickStartWizard::settingsKey(), QString::fromStdString(composer::quickStartToText(d)));
        StudioDocument doc;
        QuickStartWizard w(&doc, settings, registry());
        QVERIFY2(w.statusText().startsWith(words) && w.statusText().contains(QStringLiteral("not configured")), qPrintable(w.statusText()));
    }

    // MG-4932 FR-004: looking at a draft that can't be read doesn't replace it; typing does.
    void unreadDraftStays() {
        composer::QuickStartDraft later;
        later.title = "From a later version";
        QString newer = QString::fromStdString(composer::quickStartToText(later));
        newer.insert(1, QStringLiteral("\"added_later\":1,"));
        for (const QString& kept : {QStringLiteral("{not a draft"), newer}) {
            QTemporaryDir cfg;
            QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
            settings.setValue(QuickStartWizard::settingsKey(), kept);
            for (const bool cancel : {true, false}) {
                StudioDocument doc;
                QuickStartWizard w(&doc, settings, registry());
                w.show();
                QVERIFY(w.statusText().contains(QStringLiteral("could not be read")));
                QVERIFY(!w.next());  // an empty form is refused, and is no reason to replace the draft
                if (cancel) w.cancelWizard();
                else w.close();
                QCOMPARE(settings.value(QuickStartWizard::settingsKey()).toString(), kept);
            }
            {
                StudioDocument doc;
                QuickStartWizard w(&doc, settings, registry());
                child<QLineEdit>(w, "quickStartTitle")->setText(QStringLiteral("Typed now"));
                w.cancelWizard();
            }
            StudioDocument doc;
            QuickStartWizard again(&doc, settings, registry());
            QCOMPARE(QString::fromStdString(again.draft().title), QStringLiteral("Typed now"));
            QVERIFY(again.statusText().isEmpty());
        }
    }

    // MG-4498: the window's own draft in the settings. The key is made up; the settings are a temporary INI file.
    void pastedKeyNeverReachesTheSettings() {
        const QString key = QStringLiteral("sk-ant-fake0123456789");
        enum class Where { Title, Prompt, Mood, Instruments, Constraints, Location };
        for (const Where where : {Where::Title, Where::Prompt, Where::Mood, Where::Instruments, Where::Constraints, Where::Location}) {
            QTemporaryDir cfg, songs;
            const QString ini = cfg.filePath("s.ini");
            QSettings settings(ini, QSettings::IniFormat);
            auto onDisk = [&] {
                settings.sync();
                QFile f(ini);
                return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
            };
            StudioDocument doc;
            QuickStartWizard w(&doc, settings, registry());
            w.show();
            fill(w, songs.path());
            auto* note = child<QLabel>(w, "quickStartKeyNote");
            QVERIFY(!note->isVisible());
            QVERIFY(w.next());  // keeps a draft without a key
            w.back();
            const QString before = settings.value(QuickStartWizard::settingsKey()).toString();
            QVERIFY(before.contains(QStringLiteral("A bright acoustic morning song")));
            if (where == Where::Location) QVERIFY(w.next() && w.next());  // to the page with the field
            QObject* field = nullptr;
            switch (where) {
                case Where::Location: field = child<QLineEdit>(w, "quickStartParent"); break;
                case Where::Title: field = child<QLineEdit>(w, "quickStartTitle"); break;
                case Where::Prompt: field = child<QPlainTextEdit>(w, "briefPrompt"); break;
                case Where::Mood: field = child<QLineEdit>(w, "briefMood"); break;
                case Where::Instruments: field = child<QPlainTextEdit>(w, "briefInstruments"); break;
                case Where::Constraints: field = child<QPlainTextEdit>(w, "briefConstraints"); break;
            }
            const QString typed = where == Where::Prompt ? QStringLiteral("a slow song ") + key : where == Where::Location ? songs.path() + QLatin1Char('/') + key : key;
            if (auto* line = qobject_cast<QLineEdit*>(field)) line->setText(typed);
            else qobject_cast<QPlainTextEdit*>(field)->setPlainText(typed);
            auto clean = [&] { return settings.value(QuickStartWizard::settingsKey()).toString() == before && !onDisk().contains("sk-ant"); };
            QVERIFY2(note->isVisible() && note->text().contains(QStringLiteral("cannot be kept")) && !note->text().contains(key), "the window says it");
            QVERIFY(!w.next());  // Next refuses, and keeps nothing
            QVERIFY(!w.statusText().contains(key));
            QVERIFY2(clean(), "after Next");
            w.back();
            QVERIFY2(clean(), "after Back");
            QVERIFY(!w.createSong());
            QVERIFY2(clean(), "after Create");
            w.close();
            QVERIFY2(clean(), "after closing");
            w.cancelWizard();
            QVERIFY2(clean(), "after Cancel");
            QCOMPARE(entries(songs.path()), 0);  // no folder is named after the key
            // without the key the draft is kept again and the note goes
            if (auto* line = qobject_cast<QLineEdit*>(field)) line->setText(QStringLiteral("quiet"));
            else qobject_cast<QPlainTextEdit*>(field)->setPlainText(QStringLiteral("quiet"));
            QVERIFY(note->isHidden());
            w.cancelWizard();
            QVERIFY(settings.value(QuickStartWizard::settingsKey()).toString().contains(QStringLiteral("quiet")));
        }
    }

    // A key typed on the first page is still refused at the last step.
    void createRefusesAKeyThatCameLate() {
        QTemporaryDir cfg, songs;
        QSettings settings(cfg.filePath("s.ini"), QSettings::IniFormat);
        StudioDocument doc;
        QuickStartWizard w(&doc, settings, registry());
        fill(w, songs.path());
        QVERIFY(w.next() && w.next() && w.next());
        const QString before = settings.value(QuickStartWizard::settingsKey()).toString();
        child<QLineEdit>(w, "quickStartTitle")->setText(QStringLiteral("sk-ant-fake0123456789"));
        QVERIFY(!w.createSong());
        QVERIFY2(w.statusText().contains(QStringLiteral("access key")), qPrintable(w.statusText()));
        QCOMPARE(entries(songs.path()), 0);
        QCOMPARE(settings.value(QuickStartWizard::settingsKey()).toString(), before);
    }

    // Of what an earlier version kept only the key leaves the settings, at the first reading, readable or not.
    void aKeyKeptEarlierIsRemoved() {
        composer::QuickStartDraft d;
        d.title = "Kept";
        const QString key = QStringLiteral("sk-ant-fake0123456789");
        d.brief.prompt = "a slow song\n" + key.toStdString();
        d.provider = ai::referenceTo(ai::offlineProviderProfile());
        const QString old = QString::fromStdString(composer::quickStartToText(d));
        for (const bool readable : {true, false}) {
            QTemporaryDir cfg;
            const QString ini = cfg.filePath("s.ini");
            QSettings settings(ini, QSettings::IniFormat);
            settings.setValue(QuickStartWizard::settingsKey(), readable ? old : old.chopped(1));
            settings.setValue(QStringLiteral("other/setting"), 7);
            settings.sync();
            StudioDocument doc;
            QuickStartWizard w(&doc, settings, registry());
            const QString kept = settings.value(QuickStartWizard::settingsKey()).toString();
            QVERIFY2(kept.contains(QStringLiteral("a slow song\\n[secret]")) && kept.contains(QStringLiteral("\"Kept\"")), qPrintable(kept));
            QCOMPARE(kept.size(), (readable ? old : old.chopped(1)).size() - key.size() + 8);  // nothing else went
            QCOMPARE(settings.value(QStringLiteral("other/setting")).toInt(), 7);
            QFile f(ini);
            QVERIFY(f.open(QIODevice::ReadOnly));
            QVERIFY(!f.readAll().contains("sk-ant"));
            auto* note = child<QLabel>(w, "quickStartKeyNote");
            QVERIFY(note->isHidden());  // no key is left, so the draft can be kept
            if (!readable) QVERIFY2(w.statusText().contains(QStringLiteral("could not be read")), qPrintable(w.statusText()));
            QVERIFY(!w.statusText().contains(QStringLiteral("could not be removed")));
            QVERIFY(!w.statusText().contains(QStringLiteral("sk-ant")));
            QCOMPARE(w.draft().brief.prompt, readable ? std::string("a slow song\n[secret]") : std::string());
            w.cancelWizard();
            QVERIFY(!settings.value(QuickStartWizard::settingsKey()).toString().contains(QStringLiteral("sk-ant")));
            if (readable) QVERIFY(settings.value(QuickStartWizard::settingsKey()).toString().contains(QStringLiteral("a slow song")));
        }
    }

    // The settings can't be written: the old key is still in the file, and the window says that and nothing else about it.
    void aKeyThatCannotBeRemovedIsSaid() {
        composer::QuickStartDraft d;
        d.title = "Kept";
        d.brief.prompt = "a slow song sk-ant-fake0123456789";  // made up
        d.provider = ai::referenceTo(ai::offlineProviderProfile());
        const QString old = QString::fromStdString(composer::quickStartToText(d));
        for (const bool readable : {true, false}) {
            QTemporaryDir cfg;
            const QString ini = cfg.filePath("s.ini");
            {
                QSettings first(ini, QSettings::IniFormat);
                first.setValue(QuickStartWizard::settingsKey(), readable ? old : old.chopped(1));
            }
            QVERIFY(QFile::setPermissions(ini, QFile::ReadOwner | QFile::ReadUser));
            if (QFile probe(ini); probe.open(QIODevice::ReadWrite)) QSKIP("this account can write a read-only file");
            {
                QSettings settings(ini, QSettings::IniFormat);
                StudioDocument doc;
                QuickStartWizard w(&doc, settings, registry());
                QFile f(ini);
                QVERIFY(f.open(QIODevice::ReadOnly));
                QVERIFY(f.readAll().contains("sk-ant"));  // control: it is still there
                const QString said = w.statusText();
                QVERIFY2(said.contains(QStringLiteral("could not be removed")) && said.contains(QStringLiteral("s.ini")), qPrintable(said));
                QVERIFY2(!said.contains(QStringLiteral("was removed")) && !said.contains(QStringLiteral("sk-ant")), qPrintable(said));
                QCOMPARE(said.contains(QStringLiteral("could not be read")), !readable);
                QCOMPARE(w.draft().brief.prompt, readable ? std::string("a slow song [secret]") : std::string());
            }
            QVERIFY(QFile::setPermissions(ini, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser));  // for the clean-up
        }
    }

    // A damaged settings file that can't be written: the program works on a temporary copy. The key leaves the copy only, so the
    // window must name the damaged file, although no store reports an error.
    void aKeyBehindATemporaryCopyIsSaid() {
        composer::QuickStartDraft d;
        d.title = "Kept";
        d.brief.prompt = "a slow song sk-ant-fake0123456789";  // made up
        d.provider = ai::referenceTo(ai::offlineProviderProfile());
        QTemporaryDir cfg;
        const QString ini = cfg.filePath("s.ini");
        {
            QSettings first(ini, QSettings::IniFormat);
            first.setValue(QuickStartWizard::settingsKey(), QString::fromStdString(composer::quickStartToText(d)));
        }
        {
            QFile f(ini);
            QVERIFY(f.open(QIODevice::Append));
            f.write("a line that cannot be read\n");
        }
        QVERIFY(QFile::setPermissions(ini, QFile::ReadOwner | QFile::ReadUser));
        if (QFile probe(ini); probe.open(QIODevice::ReadWrite)) QSKIP("this account can write a read-only file");
        {
            const auto settings = mg::qt::openUserSettings(ini);
            QCOMPARE(QFileInfo(mg::qt::damagedFileBehind(*settings)), QFileInfo(ini));  // control: a temporary copy stands in
            StudioDocument doc;
            QuickStartWizard w(&doc, *settings, registry());
            QCOMPARE(settings->status(), QSettings::NoError);
            QFile f(ini);
            QVERIFY(f.open(QIODevice::ReadOnly) && f.readAll().contains("sk-ant"));  // control: the key is still there
            QVERIFY2(w.statusText().contains(QStringLiteral("could not be removed")) && w.statusText().contains(QStringLiteral("s.ini")), qPrintable(w.statusText()));
        }
        QVERIFY(QFile::setPermissions(ini, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser));
    }

    // MG-4498 with MG-4932: of a kept text over its limit the key goes first; the rest comes back whole. The key is made up.
    void anOverLongTextLosesItsKeyFirst() {
        const QString key = QStringLiteral("sk-ant-fake0123456789"), mark = QStringLiteral("[secret]");
        const QString words = QStringLiteral("A field is longer than its limit or is not valid text. Shorten that field and continue.");
        const auto prompt = [](QuickStartWizard& w) { return w.briefPanel()->findChild<QPlainTextEdit*>(QStringLiteral("briefPrompt")); };
        const int limit = int(composer::kMaxPromptBytes);
        struct Case { QString before, after; bool over; };
        const QList<Case> cases{
            {QString(limit, QLatin1Char('a')) + QLatin1Char(' '), QStringLiteral(" end"), true},      // the key stands behind the limit
            {QStringLiteral("slow "), QLatin1Char(' ') + QString(limit, QLatin1Char('b')), true},       // and in front of it
            {QString(limit - 12, QLatin1Char('c')) + QLatin1Char(' '), QString(), false}};             // over the limit only by the key
        for (const Case& c : cases) {
            QTemporaryDir cfg;
            const QString ini = cfg.filePath("s.ini");
            QSettings settings(ini, QSettings::IniFormat);
            composer::QuickStartDraft d;
            d.title = "Kept";
            d.brief.prompt = (c.before + key + c.after).toStdString();
            d.provider = ai::referenceTo(ai::offlineProviderProfile());
            settings.setValue(QuickStartWizard::settingsKey(), QString::fromStdString(composer::quickStartToText(d)));
            settings.sync();
            QVERIFY(!composer::parseQuickStart(composer::quickStartToText(d)).ok());  // control: over the limit
            const QString left = c.before + mark + c.after;
            const auto onDisk = [&] {
                settings.sync();
                QFile f(ini);
                return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("not readable: sk-ant");
            };
            {
                StudioDocument doc;
                QuickStartWizard w(&doc, settings, registry());
                QVERIFY(prompt(w)->toPlainText() == left);  // QCOMPARE would print it all
                QCOMPARE(QString::fromStdString(w.draft().title), QStringLiteral("Kept"));
                QCOMPARE(w.statusText(), c.over ? words : QString());
                QVERIFY(!onDisk().contains("sk-ant"));  // at the opening, before anything is typed
                // A key pasted into the over-long text is kept nowhere; the text kept before stays.
                prompt(w)->setPlainText(left + QLatin1Char(' ') + key);
                w.cancelWizard();
                QVERIFY(!onDisk().contains("sk-ant"));
            }
            StudioDocument doc;
            QuickStartWizard again(&doc, settings, registry());
            QVERIFY(prompt(again)->toPlainText() == left);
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
