// MG-4128: opening or importing a song in the studio names its recorded provider when it is not set up here
// (specs/4128-mg-4128-song-names-missing-provider). The real studio window (offscreen) opens a song folder whose
// New Song choice names a made-up local provider at a loopback address that is never contacted; the banner names kind,
// address, model and the action and the song is open; the provider settings are unchanged. Planted: a window that does
// not read the choice shows no notice, and these slots fail.
#include "mg_test_main.h"
#include "../support/mock_http_server.h"
#include <QDir>
#include <QMessageBox>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <map>
#include <optional>
#include <string>
#include <utility>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/qt/provider_profiles.h"
#include "midigenesis/workspace/service.h"
#include "notification_area.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

// `origin` defaults to a closed port; SC-002 tests pass a loopback stand-in that counts connections.
ai::ProfileReference madeUp(std::string origin = "http://127.0.0.1:1") {
    ai::ProfileReference r;
    r.kind = ai::ProviderKind::LocalCompatible;
    r.origin = std::move(origin);
    r.model = "made-up-model";
    r.id = ai::deriveProfileId(r.kind, r.origin, r.model);
    return r;
}

MainWindow::Options studio(QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.autosaveDebounceMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = song;
    return o;
}

// A song folder with one track and the New Song wizard's provider choice `stored` (or none).
bool makeSong(const QString& folder, const std::optional<std::string>& stored) {
    StudioDocument doc;
    if (!doc.attachWorkspace(folder).ok()) return false;
    Composition c;
    c.title = "Made elsewhere";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.notes.push_back({c.allocateId(), 0, 480, 60, 90});
    c.tracks.push_back(t);
    doc.setComposition(c, "seed");
    if (stored && !doc.saveDraft(QString::fromLatin1(composer::kProviderDraftKey), QString::fromStdString(*stored), true).ok()) return false;
    return doc.shutdown().ok();
}

std::map<QString, QString> providerSettings(const QString& file) {
    QSettings s(file, QSettings::IniFormat);
    std::map<QString, QString> out;
    s.beginGroup(QStringLiteral("providers"));
    for (const QString& k : s.allKeys()) out[k] = s.value(k).toString();
    s.endGroup();
    s.beginGroup(QStringLiteral("providerProfiles"));
    for (const QString& k : s.allKeys()) out[QStringLiteral("profiles/") + k] = s.value(k).toString();
    return out;
}

const shell::Notice* songNotice(MainWindow& w) {
    auto* hub = w.findChild<NotificationHub*>();
    if (!hub) return nullptr;
    const shell::Notice* n = hub->center().find("song.provider");
    return n && !n->resolved ? n : nullptr;
}

bool namesProvider(const QString& text, const ai::ProfileReference& r) {
    return text.contains(QStringLiteral("local-compatible")) && text.contains(QString::fromStdString(r.origin)) &&
           text.contains(QString::fromStdString(r.model)) && text.contains(QStringLiteral("Configure this provider"));
}

}  // namespace

class TestSongProviderNotice : public QObject {
    Q_OBJECT
private slots:
    // AC-1 and AC-3.
    // SC-002: the recorded provider is a loopback stand-in that counts connections; opening reaches it 0 times.
    // Planted (spec-handover planted-4128-contact.patch, mainwindow.cpp): the studio contacts the recorded provider while opening.
    void opensAndNamesProvider() {
        QTemporaryDir d;
        mgtest::MockHttpServer recorded;
        const ai::ProfileReference ref = madeUp("http://127.0.0.1:" + std::to_string(recorded.server.serverPort()));
        const QString song = d.filePath("song");
        QVERIFY(makeSong(song, composer::providerChoiceText(ref)));
        const auto before = providerSettings(d.filePath("settings.ini"));
        {
            MainWindow w(studio(d, song));
            w.show();
            QVERIFY(w.document()->workspaceService());
            QCOMPARE(w.document()->comp().tracks.size(), std::size_t(1));  // the song is open
            const shell::Notice* n = songNotice(w);
            QVERIFY2(n, "no notice names the song's provider");
            QCOMPARE(QString::fromStdString(n->title), QStringLiteral("The song's provider is not set up here"));
            QVERIFY2(namesProvider(QString::fromStdString(n->happened), ref), n->happened.c_str());
            QVERIFY(w.studioShell()->banner()->bodyLabel()->text().contains(QString::fromStdString(ref.model)) ||
                    w.studioShell()->banner()->titleLabel()->text().contains(QStringLiteral("not set up")));
            QVERIFY(!QApplication::activeModalWidget());  // nothing asks to connect
            QTest::qWait(500);  // a connection started while opening would have arrived by now
            QCOMPARE(recorded.connections, 0);  // SC-002: nothing contacted
        }
        QCOMPARE(providerSettings(d.filePath("settings.ini")), before);  // AC-3: no provider setting changed

        // The same provider set up here: no notice, and the earlier one is gone (FR-009).
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            auto reg = qt::loadProviderProfiles(s);
            auto p = ai::makeProviderProfile(ref.kind, ref.origin, ref.model, {});
            QVERIFY(p.ok() && reg.add(p.value()).ok());
            qt::saveProviderProfiles(s, reg);
        }
        MainWindow w(studio(d, song));
        w.show();
        QVERIFY(!songNotice(w));
    }

    // MG-4350 opens a song on the branch the window last showed. A draft has no choice of its own, so main's is named; a choice
    // recorded on the draft counts before main's.
    void namesProviderOnADraft() {
        QTemporaryDir d;
        const ai::ProfileReference ref = madeUp();
        const QString song = d.filePath("song");
        QVERIFY(makeSong(song, composer::providerChoiceText(ref)));
        for (const bool ownChoice : {false, true}) {
            {
                StudioDocument doc;
                QVERIFY(doc.attachWorkspace(song).ok());
                if (!ownChoice) QVERIFY(doc.workspaceService()->createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
                QVERIFY(doc.switchBranch(QStringLiteral("idea")));
                if (ownChoice) {
                    const auto offline = composer::providerChoiceText(ai::referenceTo(ai::offlineProviderProfile()));
                    QVERIFY(doc.saveDraft(QString::fromLatin1(composer::kProviderDraftKey), QString::fromStdString(offline), true).ok());
                }
                QVERIFY(doc.shutdown().ok());
            }
            MainWindow w(studio(d, song));
            w.show();
            const std::string shown = w.document()->activeBranch().toStdString();
            bool onDraft = false;
            for (const auto& b : w.document()->workspaceService()->branches().value()) onDraft = onDraft || (b.name == "idea" && (shown == b.name || shown == b.id.str()));
            QVERIFY2(onDraft, shown.c_str());
            const shell::Notice* n = songNotice(w);
            if (ownChoice) {
                QVERIFY2(!n, "the draft's own choice, offline, needs no notice");
            } else {
                QVERIFY2(n, "no notice names the provider of a song shown on a draft");
                QVERIFY2(namesProvider(QString::fromStdString(n->happened), ref), n->happened.c_str());
            }
        }
    }

    // AC-2 (studio): the import message names the provider.
    void importNamesProvider() {
        QTemporaryDir d;
        mgtest::MockHttpServer recorded;  // SC-002 for the import, as in opensAndNamesProvider
        const ai::ProfileReference ref = madeUp("http://127.0.0.1:" + std::to_string(recorded.server.serverPort()));
        const QString song = d.filePath("song"), archive = d.filePath("song.mgarchive");
        QVERIFY(makeSong(song, composer::providerChoiceText(ref)));
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            QVERIFY(doc.exportArchive(archive).ok());
            QVERIFY(doc.shutdown().ok());
        }
        QTemporaryDir other;
        MainWindow w(studio(other, QString()));
        const QString message = w.importArchive(archive, other.filePath("received"));
        QVERIFY2(message.startsWith(QStringLiteral("Imported")), qPrintable(message));
        QVERIFY2(namesProvider(message, ref), qPrintable(message));
        QTest::qWait(500);
        QCOMPARE(recorded.connections, 0);  // SC-002: importing contacts nothing
        // a song made offline says nothing more
        const QString offlineSong = d.filePath("offline"), offlineArchive = d.filePath("offline.mgarchive");
        QVERIFY(makeSong(offlineSong, std::nullopt));
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(offlineSong).ok());
            QVERIFY(doc.exportArchive(offlineArchive).ok());
            QVERIFY(doc.shutdown().ok());
        }
        const QString plain = w.importArchive(offlineArchive, other.filePath("received-offline"));
        QVERIFY(plain.startsWith(QStringLiteral("Imported")) && !plain.contains(QStringLiteral("provider")));
    }

    // AC-4: a damaged choice is named by its code, the song opens, the stored text is not shown.
    void damagedChoiceOpens() {
        QTemporaryDir d;
        const QString song = d.filePath("song");
        const std::string damaged = "{\"schema\":";
        QVERIFY(makeSong(song, damaged));
        MainWindow w(studio(d, song));
        w.show();
        QCOMPARE(w.document()->comp().tracks.size(), std::size_t(1));
        const shell::Notice* n = songNotice(w);
        QVERIFY2(n, "the damaged choice is not named");
        QCOMPARE(QString::fromStdString(n->title), QStringLiteral("The song's provider choice cannot be read"));
        QVERIFY(QString::fromStdString(n->happened).contains(QStringLiteral("composer.provider.json")));
        QVERIFY(!QString::fromStdString(n->happened).contains(QString::fromStdString(damaged)));
    }

    // SC-003 and US3/AC1 (converge T016): a damaged choice in an imported archive is named in the import message by its
    // code and the action, never by its stored text, and the song is imported.
    void damagedChoiceImported() {
        QTemporaryDir d;
        const QString song = d.filePath("song"), archive = d.filePath("song.mgarchive");
        const std::string damaged = "{\"schema\":";
        QVERIFY(makeSong(song, damaged));
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            QVERIFY(doc.exportArchive(archive).ok());
            QVERIFY(doc.shutdown().ok());
        }
        QTemporaryDir other;
        MainWindow w(studio(other, QString()));
        const QString message = w.importArchive(archive, other.filePath("received"));
        QVERIFY2(message.startsWith(QStringLiteral("Imported")), qPrintable(message));
        QVERIFY2(message.contains(QStringLiteral("composer.provider.json")), qPrintable(message));
        QVERIFY2(!message.contains(QString::fromStdString(damaged)), qPrintable(message));
    }

    // FR-009 in one window (recheck q-read-privacy 2026-12-22): a window's document holds one song folder; opening
    // another one there, as the start screen's recent list does, is refused (doc.ws.attached), so the first song and
    // its notice stay, which is right because that song is still the one shown. The case FR-009 names (another song
    // opened in the same window) cannot be reached today, so the planted planted-4128-keep.patch is not caught here; see
    // tasks.md T014.
    void oneSongPerWindow() {
        QTemporaryDir d;
        const ai::ProfileReference ref = madeUp();
        const QString first = d.filePath("first"), second = d.filePath("second");
        QVERIFY(makeSong(first, composer::providerChoiceText(ref)));
        QVERIFY(makeSong(second, std::nullopt));
        MainWindow w(studio(d, first));
        w.show();
        QVERIFY2(songNotice(w), "the first song's provider is not named");
        const Status st = w.document()->attachWorkspace(second, QStringLiteral("second"));
        QVERIFY2(!st.ok(), "a second song folder opened in the same window");
        QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("doc.ws.attached"));
        const shell::Notice* still = songNotice(w);
        QVERIFY2(still && namesProvider(QString::fromStdString(still->happened), ref), "the shown song's notice went away");
    }
};

MG_QTEST_MAIN(test_song_provider_notice, TestSongProviderNotice)
#include "test_song_provider_notice.moc"
