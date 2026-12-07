// MG-989 qt.r7_transcript_cipher_linux: the transcript-cipher seam and the audit refusal. The refusing cipher used on
// platforms without Windows data protection is exercised on every platform: protect/unprotect fail and return no
// bytes, and a transcript vault save on a real SQLite workspace fails with no plaintext in the files. The platform
// factory gives the unchanged DPAPI cipher on Windows. Encrypted audits keep the Windows format there and refuse with
// the Linux message elsewhere; plain audits work everywhere.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/qt/auditstore.h"
#include "midigenesis/qt/transcript_cipher.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;
using mg::qt::UnavailableTranscriptCipher;

namespace {
const std::string kMarker = "R7-LINUX-TRANSCRIPT-MARKER-3b1f";

QByteArray allBytes(const QString& dir) {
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

mg::ai::SessionAudit sampleAudit() {
    mg::ai::SessionAudit a;
    a.sessionId = "r7linux";
    a.appVersion = "test";
    a.createdUtc = "2026-12-07T00:00:00Z";
    return a;
}
}  // namespace

class TestR7TranscriptCipherLinux : public QObject {
    Q_OBJECT
private slots:
    void refusingCipherNeverYieldsBytes() {
        UnavailableTranscriptCipher c;
        QCOMPARE(QString::fromStdString(c.scheme()), QStringLiteral("unavailable"));
        auto p = c.protect(kMarker);
        QVERIFY(!p.ok());
        QCOMPARE(QString::fromStdString(p.error().code), QStringLiteral("transcript.encrypt_failed"));
        QVERIFY(QString::fromStdString(p.error().message).contains("Windows data protection"));
        QVERIFY(QString::fromStdString(p.error().message).contains("nothing was saved"));
        QVERIFY(p.error().message.find(kMarker) == std::string::npos);
        auto u = c.unprotect("anything");
        QVERIFY(!u.ok());
        QCOMPARE(QString::fromStdString(u.error().code), QStringLiteral("transcript.decrypt_failed"));
        QVERIFY(!c.unprotect(std::string()).ok());
    }

    void platformFactory() {
        auto c = mg::qt::makePlatformTranscriptCipher();
        QVERIFY(c);
#ifdef _WIN32
        QCOMPARE(QString::fromStdString(c->scheme()), QStringLiteral("dpapi-user-v1"));
        QVERIFY(dynamic_cast<mg::qt::DpapiTranscriptCipher*>(c.get()) != nullptr);
#else
        QCOMPARE(QString::fromStdString(c->scheme()), QStringLiteral("unavailable"));
        QVERIFY(!c->protect(kMarker).ok());
#endif
    }

    void vaultSaveWithRefusingCipherStoresNothing() {
        QTemporaryDir dir;
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            QVERIFY(WorkspaceService::create(*store.value(), "r7linux").ok());
            const auto auditSeq = addAudit(*store.value());
            QVERIFY(auditSeq > 0);
            TranscriptVault vault(*store.value());
            QVERIFY(vault.configure(true, 7).ok());
            UnavailableTranscriptCipher cipher;
            auto saved = vault.save(auditSeq, TranscriptText{"request " + kMarker, "response " + kMarker}, cipher);
            QVERIFY(!saved.ok());
            QVERIFY(vault.list()->empty());
        }
        QVERIFY(!allBytes(dir.path()).contains(QByteArray::fromStdString(kMarker)));
    }

    void auditEncryptionPerPlatform() {
        const auto audit = sampleAudit();
        const auto plain = mg::qt::encodeAuditFile(audit, false);
        QVERIFY(plain.ok());
        QVERIFY(plain.value().startsWith("MGAUDIT1 plain "));
        auto back = mg::qt::decodeAuditFile(plain.value());
        QVERIFY(back.ok());
        QCOMPARE(QString::fromStdString(back.value().sessionId), QStringLiteral("r7linux"));

        const auto enc = mg::qt::encodeAuditFile(audit, true);
#ifdef _WIN32
        QVERIFY(enc.ok());
        QVERIFY(enc.value().startsWith("MGAUDIT1 dpapi\n"));
#else
        QVERIFY(!enc.ok());
        QCOMPARE(QString::fromStdString(enc.error().code), QStringLiteral("audit.encrypt_failed"));
        QCOMPARE(QString::fromStdString(enc.error().message),
                 QStringLiteral("encrypted audits need Windows data protection, which this platform does not have; save the audit "
                                "without encryption"));
        QTemporaryDir dir;
        mg::qt::AuditStore store(dir.path(), 7);
        QVERIFY(!store.save(audit, true).ok());
        QVERIFY(QDir(dir.path()).entryList(QDir::Files).isEmpty());
#endif
    }
};

MG_QTEST_GUILESS_MAIN(test_r7_transcript_cipher_linux, TestR7TranscriptCipherLinux)
#include "test_r7_transcript_cipher_linux.moc"
