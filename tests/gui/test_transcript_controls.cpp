// MG-492: transcript controls dialog (offscreen). Default off; apply settings; the list shows metadata and never
// decrypts; delete selected / all / expired behind a confirmation (declining deletes nothing); keyboard reachability
// and accessible names; the explanation names encryption, portability limits, export exclusion and residual copies;
// read-only mode. On a real SQLite workspace with versions, a candidate, audit rows and DPAPI transcripts, deleting
// every transcript leaves the song, its history, the candidate, the audit rows and the stored music intact.
// MG-3533: after every transcript is deleted and the workspace is closed, no file of the workspace folder (database,
// journal or write-ahead log, temporary files) holds the planted text in stored or plain form; the search finds the stored
// form before the deletion, and the song is unchanged.
// Automated offscreen checks only: not a screen-reader walkthrough and not user research.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/qt/transcript_cipher.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "transcript_controls.h"

using namespace mg::ws;
using mg::gui::TranscriptControlsDialog;

namespace {

class CountingCipher : public TranscriptCipher {
public:
    std::string scheme() const override { return "test-only-v1"; }
    mg::Result<std::string> protect(std::string_view p) override { return "TEST" + std::string(p.rbegin(), p.rend()); }
    mg::Result<std::string> unprotect(std::string_view c) override {
        ++unprotects;
        return std::string(c.rbegin(), c.rend() - 4);
    }
    int unprotects = 0;
};

std::int64_t addAudit(WorkspaceStore& store) {
    ProviderAuditRecord e;
    e.sessionLabel = "song";
    e.role = "melody";
    e.providerProfile = "prof";
    e.providerName = "mock";
    e.providerKind = "offline";
    e.model = "m";
    e.schemaHash = e.requestHash = std::string(64, 'a');
    e.responseHash = std::string(64, 'b');
    e.outcome = AuditOutcome::Completed;
    e.createdAt = utcNow();
    auto s = ProviderAuditLog(store).append(e);
    return s.ok() ? s.value() : -1;
}

[[maybe_unused]] mg::Composition song(int pitch) {
    mg::Composition c;
    c.title = "Controls";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    mg::Note n;
    n.id = c.allocateId();
    n.start = 0;
    n.duration = 480;
    n.pitch = pitch;
    n.velocity = 90;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

// Every file under `dir` whose bytes contain any of `needles`, as "file name: needle index".
QStringList filesHolding(const QString& dir, const std::vector<QByteArray>& needles) {
    QStringList hits;
    QDirIterator it(dir, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) {
            hits << path + QStringLiteral(": unreadable");
            continue;
        }
        const QByteArray bytes = f.readAll();
        for (std::size_t i = 0; i < needles.size(); ++i)
            if (bytes.contains(needles[i])) hits << QFileInfo(path).fileName() + QStringLiteral(": ") + QString::number(i);
    }
    return hits;
}

}  // namespace

class TestTranscriptControls : public QObject {
    Q_OBJECT
private slots:
    void defaultsApplyAndAccessibility() {
        MemoryWorkspaceStore store;
        QVERIFY(WorkspaceService::create(store, "controls").ok());
        DirectTranscriptPort port(store);
        TranscriptControlsDialog dlg(port);
        auto* keep = dlg.findChild<QCheckBox*>(QStringLiteral("transcriptKeepCheck"));
        auto* spin = dlg.findChild<QSpinBox*>(QStringLiteral("transcriptRetentionSpin"));
        auto* apply = dlg.findChild<QPushButton*>(QStringLiteral("transcriptApplyButton"));
        QVERIFY(keep && spin && apply);
        QVERIFY(!keep->isChecked());  // default off
        QCOMPARE(spin->value(), 30);
        QCOMPARE(spin->minimum(), 1);
        QCOMPARE(spin->maximum(), 365);
        // The explanation names every limit.
        const QString info = dlg.findChild<QLabel*>(QStringLiteral("transcriptInfoLabel"))->text();
        for (const char* needle : {"off unless", "encrypted for your Windows account",
                                   "do not move", "exports never include transcripts", "made earlier can remain", "never changes the music"})
            QVERIFY2(info.contains(QString::fromLatin1(needle)), needle);
        // MG-4522: some AI text is kept as plain text in other places, and deleting transcripts doesn't reach it.
        QVERIFY(!info.contains(QStringLiteral("nothing is ever saved unencrypted")));
        for (const char* needle : {"Claude Code", "AI verbs", "Generate > Compose", "application data folder", "as readable text", "chart", "song plans", "refused",
                                   "findings", "summaries", "Your own briefs", "do not reach"})
            QVERIFY2(info.contains(QString::fromLatin1(needle)), needle);
        // Accessibility: every interactive control has an object name, accessible name and keyboard focus.
        for (const char* objectName : {"transcriptKeepCheck", "transcriptRetentionSpin", "transcriptApplyButton", "transcriptTable",
                                       "transcriptDeleteButton", "transcriptDeleteAllButton", "transcriptPurgeButton",
                                       "transcriptDeleteRecordsButton"}) {
            auto* w = dlg.findChild<QWidget*>(QString::fromLatin1(objectName));
            QVERIFY2(w, objectName);
            QVERIFY2(!w->accessibleName().isEmpty(), objectName);
            QVERIFY2(w->focusPolicy() & Qt::TabFocus, objectName);
        }
        // Keyboard: the tab chain from the checkbox reaches the retention, apply, table and the delete buttons in order.
        QWidget* w = keep;
        QStringList chain;
        for (int i = 0; i < 7; ++i) {
            w = w->nextInFocusChain();
            // Skip non-focusable widgets and internal children (e.g. the spin box's line edit).
            while (w && (!(w->focusPolicy() & Qt::TabFocus) || !w->objectName().startsWith(QStringLiteral("transcript"))))
                w = w->nextInFocusChain();
            chain << w->objectName();
        }
        QCOMPARE(chain.mid(0, 7), (QStringList{"transcriptRetentionSpin", "transcriptApplyButton", "transcriptTable", "transcriptDeleteButton",
                                               "transcriptDeleteAllButton", "transcriptPurgeButton", "transcriptDeleteRecordsButton"}));
        keep->setChecked(true);
        spin->setValue(14);
        apply->click();
        QVERIFY(dlg.statusText().contains(QStringLiteral("14 days")));
        auto s = port.settings();
        QVERIFY(s.ok() && s->enabled && s->retentionDays == 14);
        TranscriptControlsDialog again(port);
        QVERIFY(again.findChild<QCheckBox*>(QStringLiteral("transcriptKeepCheck"))->isChecked());
        QCOMPARE(again.findChild<QSpinBox*>(QStringLiteral("transcriptRetentionSpin"))->value(), 14);
        // Read-only: changes disabled with the reason.
        again.setReadOnly(true, QStringLiteral("another MidiGenesis window has this project open"));
        QVERIFY(!again.findChild<QPushButton*>(QStringLiteral("transcriptApplyButton"))->isEnabled());
        QVERIFY(again.statusText().contains(QStringLiteral("another MidiGenesis window")));
    }

    void listAndDeleteWithoutDecrypting() {
        MemoryWorkspaceStore store;
        QVERIFY(WorkspaceService::create(store, "controls").ok());
        UtcTime now{1'800'000'000'000};
        TranscriptVault vault(store, [&] { return now; });
        QVERIFY(vault.configure(true, 2).ok());
        CountingCipher cipher;
        for (int i = 0; i < 3; ++i) QVERIFY(vault.save(addAudit(store), TranscriptText{"q", "a"}, cipher).ok());
        DirectTranscriptPort port(store);
        TranscriptControlsDialog dlg(port);
        dlg.setClock([&] { return now; });
        QCOMPARE(dlg.rowCount(), 3);
        auto* table = dlg.findChild<QTableWidget*>(QStringLiteral("transcriptTable"));
        QVERIFY(table->item(0, 4)->text().contains(QStringLiteral("bytes")));
        // Declined confirmation deletes nothing.
        dlg.setConfirmer([](const QString&) { return false; });
        table->selectRow(1);
        dlg.deleteSelected();
        QCOMPARE(dlg.rowCount(), 3);
        QVERIFY(dlg.statusText().contains(QStringLiteral("Nothing was deleted")));
        // Accepted: delete the selected one.
        dlg.setConfirmer([](const QString&) { return true; });
        table->selectRow(1);
        dlg.deleteSelected();
        QCOMPARE(dlg.rowCount(), 2);
        // Expired: nothing yet, then everything after the retention.
        dlg.deleteExpired();
        QCOMPARE(dlg.rowCount(), 2);
        now.ms += 3LL * 86'400'000;
        dlg.deleteExpired();
        QCOMPARE(dlg.rowCount(), 0);
        QVERIFY(dlg.statusText().contains(QStringLiteral("2 expired")));
        QCOMPARE(cipher.unprotects, 0);  // the controls never decrypt
        QVERIFY(!dlg.findChild<QPushButton*>(QStringLiteral("transcriptDeleteAllButton"))->isEnabled());  // empty list
        QCOMPARE(ProviderAuditLog(store).entries(10)->size(), std::size_t(3));
    }

    // MG-5040. Planted faults: nothing is named (today's window); the folder goes with the records; an empty folder is named.
    void recordsOutsideTheSongAreNamed() {
        for (int c = 0; c < 6; ++c) {  // bit 0: Claude API records, bit 1: Claude Code records; 4: only traces; 5: another song's
            QTemporaryDir dir;
            QVERIFY(dir.isValid());
            const std::filesystem::path base(dir.path().toStdWString()), api = base / "claude-api", cli = base / "claude-cli";
            const std::string id = "song-1", key = mg::ai::apiroute::projectKey(id);
            const auto put = [&](const std::filesystem::path& file) {
                std::filesystem::create_directories(file.parent_path());
                QFile f(QString::fromStdWString(file.wstring()));
                if (f.open(QIODevice::WriteOnly)) f.write("SECRET-WORDS\n");
            };
            const bool hasApi = c < 4 && (c & 1), hasCli = c < 4 && (c & 2);
            if (hasApi) put(api / "projects" / key / "calls.jsonl");
            if (hasCli) put(cli / "projects" / id / "provider" / "claude-cli" / "replies" / "call-1.txt");
            if (c == 4) {
                put(api / "projects" / key / "song.json");
                put(api / "projects" / key / "replies" / "api-call-1.txt");  // the stored answers go with the records (MG-5231)
                std::filesystem::create_directories(cli / "projects" / id / "provider" / "claude-cli" / "replies");
            }
            if (c == 5) {
                put(api / "projects" / mg::ai::apiroute::projectKey("song-2") / "calls.jsonl");
                put(cli / "projects" / "song-2" / "provider" / "claude-cli" / "calls.jsonl");
            }
            const auto files = [&] {
                QStringList all;
                for (QDirIterator it(dir.path(), QDir::Files, QDirIterator::Subdirectories); it.hasNext();) {
                    QFile f(it.next());
                    all << f.fileName() + (f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString());
                }
                all.sort();
                return all;
            };
            const QStringList before = files();

            MemoryWorkspaceStore store;
            QVERIFY(WorkspaceService::create(store, "controls").ok());
            QVERIFY(addAudit(store) > 0);
            DirectTranscriptPort port(store);
            TranscriptControlsDialog dlg(port);
            dlg.setRecordsOutside([&] { return mg::gui::recordsOutsideSong(api, cli, id); });
            auto* label = dlg.findChild<QLabel*>(QStringLiteral("transcriptOutsideLabel"));
            QVERIFY(label);
            const QString text = label->text(), at = QStringLiteral("case %1: ").arg(c);
            const auto shown = [](const std::filesystem::path& p) { return QDir::toNativeSeparators(QString::fromStdWString(p.wstring())); };
            const bool any = hasApi || hasCli;
            QVERIFY2(label->isHidden() == !any && text.isEmpty() == !any, qPrintable(at + text));
            QVERIFY2(text.contains(QStringLiteral("does not delete them")) == any, qPrintable(at + text));
            QVERIFY2(text.contains(shown(api / "projects" / key)) == hasApi && text.contains(QStringLiteral("none of the words")) == hasApi, qPrintable(at + text));
            QVERIFY2(text.contains(shown(cli / "projects" / id)) == hasCli && text.contains(QStringLiteral("plain text")) == hasCli, qPrintable(at + text));
            QVERIFY(!text.contains(QStringLiteral("SECRET-WORDS")));
            QVERIFY(label->textFormat() == Qt::PlainText && !label->accessibleName().isEmpty() && (label->textInteractionFlags() & Qt::TextSelectableByKeyboard));

            QString asked;
            dlg.setConfirmer([&](const QString& q) {
                asked = q;
                return true;
            });
            dlg.deleteRecords();
            QCOMPARE(asked, QStringLiteral("Delete all 1 records of AI exchanges and all 0 transcripts? The music, its history, candidates and what was "
                                           "spent are kept. The song then no longer tells which AI exchange an accepted score came from. The stored answers of the "
                                           "Claude API for this song are deleted too, also those you didn't use.") +
                                (any ? QStringLiteral(" The records outside the song stay; this window names their folders.") : QString()));
            QCOMPARE(dlg.statusText(), QStringLiteral("1 records and 0 transcripts were deleted.") +
                                           (any ? QStringLiteral(" The records outside the song are still there.") : QString()));
            QCOMPARE(label->text(), text);  // still named afterwards
            QCOMPARE(files(), before);
        }
        // Without kept answers the sentence about them goes.
        QTemporaryDir dir;
        const std::filesystem::path base(dir.path().toStdWString());
        std::filesystem::create_directories(base / "projects" / "s" / "provider" / "claude-cli");
        QFile f(dir.filePath(QStringLiteral("projects/s/provider/claude-cli/calls.jsonl")));
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("{}\n") == 3);
        f.close();
        const auto o = mg::gui::recordsOutsideSong(base / "none", base, "s");
        QVERIFY(o.apiFolder.isEmpty() && !o.cliFolder.isEmpty() && !o.cliAnswers);
    }

    void deletionKeepsSongCandidateHistoryAndAudit() {
#ifndef _WIN32
        QSKIP("Windows DPAPI only");
#else
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("workspace.sqlite"));
        const std::string path = file.toUtf8().toStdString();
        std::string scoreHash, revision, branch;
        std::size_t historyBefore = 0;
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "keep");
            QVERIFY(svc.ok());
            for (int i = 0; i < 2; ++i) {
                auto snap = svc->snapshot("main").value();
                ChangeRequest r;
                r.branch = "main";
                r.baseToken = snap.token.str();
                r.proposed = envelopeFromScore(song(60 + i)).value();
                r.reason = "edit";
                QVERIFY(svc->commit(r, Actor::user()).ok());
            }
            auto snap = svc->snapshot("main").value();
            scoreHash = snap.revision.scoreHash;
            revision = snap.revision.id.str();
            branch = snap.branch.id.str();
            historyBefore = svc->history("main", 100).value().size();
        }
        const CandidateId cnd = processIdGenerator().next<IdKind::Candidate>().value();
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("seed492"));
            db.setDatabaseName(file);
            QVERIFY(db.open());
            QSqlQuery q(db);
            const QString ts = QStringLiteral("2026-11-30T00:00:00.000Z");
            const QString ses = QString::fromStdString(processIdGenerator().next<IdKind::Session>().value().str());
            const QString tsk = QString::fromStdString(processIdGenerator().next<IdKind::Task>().value().str());
            QVERIFY(q.prepare(QStringLiteral("INSERT INTO sessions VALUES (?, ?, 'guided', NULL, '', 'active', ?, ?)")));
            for (const QString& v : {ses, QString::fromStdString(branch), ts, ts}) q.addBindValue(v);
            QVERIFY(q.exec());
            QVERIFY(q.prepare(QStringLiteral("INSERT INTO tasks VALUES (?, ?, 'melody', '', ?, '', '', 'prof', 0, 1, 'waiting_review', '', ?, ?)")));
            for (const QString& v : {tsk, ses, QString::fromStdString(revision), ts, ts}) q.addBindValue(v);
            QVERIFY(q.exec());
            QVERIFY(q.prepare(QStringLiteral("INSERT INTO candidates VALUES (?, ?, NULL, ?, ?, NULL, 'valid', '{}', '', ?)")));
            for (const QString& v : {QString::fromStdString(cnd.str()), tsk, QString::fromStdString(revision), QString::fromStdString(scoreHash), ts})
                q.addBindValue(v);
            QVERIFY(q.exec());
            q = QSqlQuery();
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("seed492"));
        auto store = SqliteWorkspaceStore::open(path);
        QVERIFY(store.ok());
        std::vector<std::int64_t> audits;
        {
            TranscriptVault vault(*store.value());
            QVERIFY(vault.configure(true, 30).ok());
            mg::qt::DpapiTranscriptCipher cipher;
            for (int i = 0; i < 2; ++i) {
                audits.push_back(addAudit(*store.value()));
                QVERIFY(vault.save(audits.back(), TranscriptText{"redacted request", "redacted answer"}, cipher).ok());
            }
            QVERIFY(ProviderAuditLog(*store.value()).link(audits.front(), ResultLink{scoreHash, cnd, RevisionId::parse(revision).value()}).ok());
        }
        DirectTranscriptPort port(*store.value());
        TranscriptControlsDialog dlg(port);
        dlg.setConfirmer([](const QString&) { return true; });
        QCOMPARE(dlg.rowCount(), 2);
        dlg.findChild<QTableWidget*>(QStringLiteral("transcriptTable"))->selectRow(0);
        dlg.deleteSelected();
        QCOMPARE(dlg.rowCount(), 1);
        dlg.deleteAll();
        QCOMPARE(dlg.rowCount(), 0);
        // Everything else is intact.
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        QCOMPARE(svc->history("main", 100).value().size(), historyBefore);
        auto head = svc->snapshot("main");
        QVERIFY(head.ok() && head->revision.scoreHash == scoreHash && head->revision.id.str() == revision);
        auto rd = store.value()->read();
        QVERIFY(rd.value()->candidateExists(cnd).value());
        QVERIFY(rd.value()->blobs().get(scoreHash, BlobKind::Score).ok());
        auto entries = rd.value()->providerAuditEntries(10).value();
        QCOMPARE(entries.size(), std::size_t(2));
        QVERIFY(entries.front().resultHash && *entries.front().resultHash == scoreHash && entries.front().candidate == cnd);
        QVERIFY(rd.value()->transcriptList().value().empty());
        rd = mg::Result<std::unique_ptr<StoreReader>>::fail("x", "release");
        auto problems = store.value()->integrityProblems();
        QVERIFY(problems.ok() && problems.value().empty());
#endif
    }

    void deletedTextIsInNoWorkspaceFile() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        const std::string request = "planted transcript phrase zebra quartz harbour request";
        const std::string response = "planted transcript phrase zebra quartz harbour answer";
        // CountingCipher stores "TEST" followed by the text reversed: search for that stored form and the plain text.
        auto reversed = [](const std::string& s) { return QByteArray::fromStdString(std::string(s.rbegin(), s.rend())); };
        const std::vector<QByteArray> needles{reversed("zebra quartz harbour"), QByteArray("zebra quartz harbour")};
        std::string scoreHash, revision;
        std::size_t historyBefore = 0;
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            {
                auto svc = WorkspaceService::create(*store.value(), "erase");
                QVERIFY(svc.ok());
                for (int i = 0; i < 2; ++i) {
                    auto snap = svc->snapshot("main").value();
                    ChangeRequest r;
                    r.branch = "main";
                    r.baseToken = snap.token.str();
                    r.proposed = envelopeFromScore(song(60 + i)).value();
                    r.reason = "edit";
                    QVERIFY(svc->commit(r, Actor::user()).ok());
                }
                auto snap = svc->snapshot("main").value();
                scoreHash = snap.revision.scoreHash;
                revision = snap.revision.id.str();
                historyBefore = svc->history("main", 100).value().size();
            }
            TranscriptVault vault(*store.value());
            QVERIFY(vault.configure(true, 30).ok());
            CountingCipher cipher;
            for (int i = 0; i < 2; ++i)
                QVERIFY(vault.save(addAudit(*store.value()), TranscriptText{request, response}, cipher).ok());
            // The search reaches the stored text before the deletion (it is in the database or its write-ahead log).
            const QStringList before = filesHolding(dir.path(), needles);
            QVERIFY2(!before.filter(QStringLiteral(": 0")).isEmpty(), qPrintable(before.join(QStringLiteral(", "))));
            DirectTranscriptPort port(*store.value());
            TranscriptControlsDialog dlg(port);
            dlg.setConfirmer([](const QString&) { return true; });
            QCOMPARE(dlg.rowCount(), 2);
            dlg.deleteAll();
            QCOMPARE(dlg.rowCount(), 0);
        }  // the workspace is closed here
        const QStringList after = filesHolding(dir.path(), needles);
        QVERIFY2(after.isEmpty(), qPrintable(QStringLiteral("deleted transcript text found in: ") + after.join(QStringLiteral(", "))));
        // The song is unchanged.
        auto store = SqliteWorkspaceStore::open(path);
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        QCOMPARE(svc->history("main", 100).value().size(), historyBefore);
        auto head = svc->snapshot("main");
        QVERIFY(head.ok() && head->revision.scoreHash == scoreHash && head->revision.id.str() == revision);
        auto rd = store.value()->read();
        QVERIFY(rd.value()->blobs().get(scoreHash, BlobKind::Score).ok());
        QVERIFY(rd.value()->transcriptList().value().empty());
    }

    void exportExclusionRule() {
        const auto& excluded = workspaceExportExclusions();
        QVERIFY(std::find(excluded.begin(), excluded.end(), std::string_view("provider_transcripts")) != excluded.end());
        QVERIFY(std::find(excluded.begin(), excluded.end(), std::string_view("transcript_settings")) != excluded.end());
        QVERIFY(!exportExclusionReason().empty());
    }
};

MG_QTEST_MAIN(test_transcript_controls, TestTranscriptControls)
#include "test_transcript_controls.moc"
