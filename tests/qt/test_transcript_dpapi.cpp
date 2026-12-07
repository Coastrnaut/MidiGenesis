// MG-491: real Windows DPAPI transcript protection for the current user, and the transcript vault on a real SQLite
// workspace file. Round trip; another entropy (a different protection context), a blob protected under another
// context and a corrupted blob all fail to decrypt; the plaintext marker never reaches the workspace files; reopen
// decrypts; after delete and close the ciphertext bytes are gone from the files (secure_delete + overwrite); audit
// rows survive deletion. A second Windows account is not available to automated tests: that check is owner-only.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/qt/transcript_cipher.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;
using mg::qt::DpapiTranscriptCipher;

namespace {
const std::string kMarker = "DPAPI-TRANSCRIPT-MARKER-6c0e";

[[maybe_unused]] QByteArray allBytes(const QString& dir) {
    QByteArray out;
    for (const auto& name : QDir(dir).entryList(QDir::Files)) {
        QFile f(QDir(dir).filePath(name));
        if (f.open(QIODevice::ReadOnly)) out += f.readAll();
    }
    return out;
}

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
}  // namespace

class TestTranscriptDpapi : public QObject {
    Q_OBJECT
private slots:
    void dpapiRoundTripAndForeignContexts() {
#ifndef _WIN32
        QSKIP("Windows DPAPI only");
#else
        DpapiTranscriptCipher mine;
        auto c = mine.protect(kMarker);
        QVERIFY2(c.ok(), c.ok() ? "" : c.error().message.c_str());
        QVERIFY(c.value().find(kMarker) == std::string::npos);
        auto p = mine.unprotect(c.value());
        QVERIFY(p.ok());
        QCOMPARE(QString::fromStdString(p.value()), QString::fromStdString(kMarker));
        // Another protection context (different entropy) cannot decrypt it.
        DpapiTranscriptCipher other("another protection context");
        auto wrong = other.unprotect(c.value());
        QVERIFY(!wrong.ok());
        QCOMPARE(QString::fromStdString(wrong.error().code), QStringLiteral("transcript.decrypt_failed"));
        // A blob protected under another context is foreign to this one.
        auto foreign = other.protect(kMarker);
        QVERIFY(foreign.ok());
        QVERIFY(!mine.unprotect(foreign.value()).ok());
        // Corrupted ciphertext and arbitrary bytes fail.
        std::string corrupted = c.value();
        corrupted[corrupted.size() / 2] = static_cast<char>(corrupted[corrupted.size() / 2] ^ 0x40);
        QVERIFY(!mine.unprotect(corrupted).ok());
        QVERIFY(!mine.unprotect(std::string(64, '\x11')).ok());
        QVERIFY(!mine.unprotect(std::string()).ok());
#endif
    }

    void vaultOnWorkspaceFile() {
#ifndef _WIN32
        QSKIP("Windows DPAPI only");
#else
        QTemporaryDir dir;
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        const TranscriptText text{"request " + kMarker, "response " + kMarker};
        std::int64_t seq = 0, auditSeq = 0;
        std::string cipherSlice;
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            QVERIFY(store.value()->diagnostics()->secureDelete);
            QVERIFY(WorkspaceService::create(*store.value(), "dpapi").ok());
            auditSeq = addAudit(*store.value());
            QVERIFY(auditSeq > 0);
            TranscriptVault vault(*store.value());
            DpapiTranscriptCipher cipher;
            QCOMPARE(QString::fromStdString(vault.save(auditSeq, text, cipher).error().code), QStringLiteral("ws.transcript.disabled"));
            QVERIFY(vault.configure(true, 7).ok());
            auto saved = vault.save(auditSeq, text, cipher);
            QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
            seq = saved.value();
            auto rd = store.value()->read();
            auto rec = rd.value()->transcript(seq).value();
            QVERIFY(rec && rec->info.scheme == "dpapi-user-v1");
            cipherSlice = rec->ciphertext.substr(rec->ciphertext.size() / 2, 32);
        }
        QByteArray files = allBytes(dir.path());
        QVERIFY(!files.contains(QByteArray::fromStdString(kMarker)));
        QVERIFY(files.contains(QByteArray::fromStdString(cipherSlice)));  // ciphertext at rest
        {
            auto store = SqliteWorkspaceStore::open(path);
            TranscriptVault vault(*store.value());
            DpapiTranscriptCipher cipher;
            auto back = vault.open(seq, cipher);
            QVERIFY(back.ok());
            QCOMPARE(QString::fromStdString(back->request), QString::fromStdString(text.request));
            QCOMPARE(QString::fromStdString(back->response), QString::fromStdString(text.response));
            DpapiTranscriptCipher other("another protection context");
            QCOMPARE(QString::fromStdString(vault.open(seq, other).error().code), QStringLiteral("ws.transcript.decrypt"));
            QVERIFY(vault.remove(seq).ok());
            QVERIFY(vault.list()->empty());
            auto audits = ProviderAuditLog(*store.value()).entries(10);
            QVERIFY(audits.ok() && audits->size() == 1);
        }
        files = allBytes(dir.path());
        QVERIFY(!files.contains(QByteArray::fromStdString(cipherSlice)));  // deleted ciphertext is gone from the files
#endif
    }

    void failingCipherStoresNothing() {
        QTemporaryDir dir;
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        auto store = SqliteWorkspaceStore::open(path);
        QVERIFY(WorkspaceService::create(*store.value(), "fail").ok());
        const auto auditSeq = addAudit(*store.value());
        TranscriptVault vault(*store.value());
        QVERIFY(vault.configure(true, 3).ok());
        class Refusing : public TranscriptCipher {
        public:
            std::string scheme() const override { return "dpapi-user-v1"; }
            mg::Result<std::string> protect(std::string_view) override {
                return mg::Result<std::string>::fail("transcript.encrypt_failed", "refused");
            }
            mg::Result<std::string> unprotect(std::string_view) override {
                return mg::Result<std::string>::fail("transcript.decrypt_failed", "refused");
            }
        } refusing;
        QCOMPARE(QString::fromStdString(vault.save(auditSeq, TranscriptText{kMarker, kMarker}, refusing).error().code),
                 QStringLiteral("ws.transcript.encrypt"));
        QVERIFY(vault.list()->empty());
    }
};

MG_QTEST_GUILESS_MAIN(test_transcript_dpapi, TestTranscriptDpapi)
#include "test_transcript_dpapi.moc"
