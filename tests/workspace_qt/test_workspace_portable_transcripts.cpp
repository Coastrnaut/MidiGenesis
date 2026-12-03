// MG-355: portable transcript option on real SQLite files. A song with a stored transcript (test-only keyed cipher
// standing in for the Windows-account-bound protection; key A = the original account) is exported with the default
// policy and with the explicit "keep protected" policy and imported into new folders. Checks: the default archive holds
// no transcript rows or settings and neither the ciphertext marker nor the plaintext anywhere in its bytes; both imported
// songs open through the workspace service and read every version without any cipher; the protected archive keeps the
// ciphertext byte for byte, never the plaintext; on the import side a different key (another machine or account) is
// refused while key A still opens it (the ciphertext is intact). Real DPAPI across machines is not exercised.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <string>

#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

// Test-only keyed transform (clearly not a cipher): "TKEY" + key byte + bytes XOR key. Unprotect refuses another key.
class KeyedTestCipher : public TranscriptCipher {
public:
    explicit KeyedTestCipher(unsigned char key) : key_(key) {}
    std::string scheme() const override { return "test-only-v1"; }
    mg::Result<std::string> protect(std::string_view p) override {
        std::string out = "TKEY";
        out.push_back(static_cast<char>(key_));
        for (char c : p) out.push_back(static_cast<char>(static_cast<unsigned char>(c) ^ key_));
        return out;
    }
    mg::Result<std::string> unprotect(std::string_view c) override {
        if (c.size() < 5 || c.substr(0, 4) != "TKEY" || static_cast<unsigned char>(c[4]) != key_)
            return mg::Result<std::string>::fail("test.key", "protected for another account");
        std::string out;
        for (char ch : c.substr(5)) out.push_back(static_cast<char>(static_cast<unsigned char>(ch) ^ key_));
        return out;
    }

private:
    unsigned char key_;
};

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Transcripts";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 6; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 55 + (i + offset) % 20;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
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

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }
QByteArray bytesOf(const QString& p) {
    QFile f(p);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

const char* kPlainRequest = "PLAINTEXT-REQUEST-7f3a please write a bassline";
const char* kPlainResponse = "PLAINTEXT-RESPONSE-7f3a here is the bassline";

}  // namespace

class TestWorkspacePortableTranscripts : public QObject {
    Q_OBJECT

    QTemporaryDir dir_;
    std::vector<std::string> versions_;
    std::string ciphertext_;
    std::int64_t seq_ = 0;

    // Opens the imported song without any cipher and reads every version.
    void opensWithoutKeys(const QString& db) {
        auto store = SqliteWorkspaceStore::open(u8(db));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        auto g = svc->graph();
        QVERIFY(g.ok());
        std::size_t read = 0;
        for (const auto& id : versions_) {
            auto s = svc->snapshotAt(id);
            QVERIFY2(s.ok(), s.ok() ? "" : s.error().message.c_str());
            ++read;
        }
        QCOMPARE(read, versions_.size());
        QVERIFY(svc->snapshot("main").ok());
    }

private slots:
    void initTestCase() {
        QVERIFY(dir_.isValid());
        QVERIFY(QDir(dir_.path()).mkpath(QStringLiteral("song")));
        auto store = SqliteWorkspaceStore::open(u8(dir_.filePath(QStringLiteral("song/song.db"))));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::create(*store.value(), "Transcript song");
        QVERIFY(svc.ok());
        for (int i = 0; i < 8; ++i) {
            auto head = svc->snapshot("main");
            QVERIFY(head.ok());
            ChangeRequest r;
            r.branch = "main";
            r.baseToken = head->token.str();
            r.proposed = envelopeFromScore(scoreWith(i)).value();
            r.reason = "edit";
            QVERIFY(svc->commit(r, Actor::user()).ok());
        }
        auto rd = store.value()->read();
        QVERIFY(rd.ok());
        auto inv = rd.value()->inventory();
        QVERIFY(inv.ok());
        for (const auto& id : inv->revisions) versions_.push_back(id.str());
        rd.value().reset();
        TranscriptVault vault(*store.value());
        QVERIFY(vault.configure(true, 30).ok());
        KeyedTestCipher keyA(0x5a);
        const auto audit = addAudit(*store.value());
        QVERIFY(audit > 0);
        auto saved = vault.save(audit, TranscriptText{kPlainRequest, kPlainResponse}, keyA);
        QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
        seq_ = saved.value();
        auto rd2 = store.value()->read();
        QVERIFY(rd2.ok());
        auto rec = rd2.value()->transcript(seq_);
        QVERIFY(rec.ok() && rec.value());
        ciphertext_ = rec.value()->ciphertext;
        rd2.value().reset();
        // Default export and explicit protected export.
        ArchiveRequest def;
        def.target = u8(dir_.filePath(QStringLiteral("default.mgarchive")));
        auto a = exportArchive(*store.value(), def, sqliteStoreOpener());
        QVERIFY2(a.ok(), a.ok() ? "" : a.error().message.c_str());
        QCOMPARE(a.value().manifest.transcripts, ArchiveTranscripts::Excluded);
        ArchiveRequest prot;
        prot.target = u8(dir_.filePath(QStringLiteral("protected.mgarchive")));
        prot.transcripts = ArchiveTranscripts::KeepProtected;
        auto b = exportArchive(*store.value(), prot, sqliteStoreOpener());
        QVERIFY2(b.ok(), b.ok() ? "" : b.error().message.c_str());
        QCOMPARE(b.value().manifest.transcripts, ArchiveTranscripts::KeepProtected);
        // The live song keeps its transcript in both cases.
        auto list = vault.list();
        QVERIFY(list.ok());
        QCOMPARE(list.value().size(), std::size_t(1));
    }

    void defaultArchiveCarriesNoTranscript() {
        const QByteArray bytes = bytesOf(dir_.filePath(QStringLiteral("default.mgarchive")));
        QVERIFY(!bytes.isEmpty());
        QVERIFY(!bytes.contains("TKEY"));
        QVERIFY(!bytes.contains(QByteArray::fromStdString(ciphertext_)));
        QVERIFY(!bytes.contains("PLAINTEXT-REQUEST-7f3a"));
        QVERIFY(!bytes.contains("PLAINTEXT-RESPONSE-7f3a"));
        QVERIFY(bytes.contains("\"transcripts\": \"excluded\""));
        const QString target = dir_.filePath(QStringLiteral("elsewhere-default"));
        auto r = importArchiveAsNewWorkspace(u8(dir_.filePath(QStringLiteral("default.mgarchive"))), u8(target), "song.db", sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        opensWithoutKeys(target + QStringLiteral("/song.db"));
        auto store = SqliteWorkspaceStore::open(u8(target + QStringLiteral("/song.db")));
        QVERIFY(store.ok());
        auto rd = store.value()->read();
        QVERIFY(rd.ok());
        auto tl = rd.value()->transcriptList();
        QVERIFY(tl.ok());
        QCOMPARE(tl.value().size(), std::size_t(0));
        auto ts = rd.value()->transcriptSettings();
        QVERIFY(ts.ok());
        QVERIFY(!ts.value().has_value());
    }

    void protectedArchiveKeepsCiphertextOnly() {
        const QByteArray bytes = bytesOf(dir_.filePath(QStringLiteral("protected.mgarchive")));
        QVERIFY(bytes.contains(QByteArray::fromStdString(ciphertext_)));
        QVERIFY(!bytes.contains("PLAINTEXT-REQUEST-7f3a"));
        QVERIFY(!bytes.contains("PLAINTEXT-RESPONSE-7f3a"));
        QVERIFY(bytes.contains("\"transcripts\": \"protected\""));
        const QString target = dir_.filePath(QStringLiteral("elsewhere-protected"));
        auto r = importArchiveAsNewWorkspace(u8(dir_.filePath(QStringLiteral("protected.mgarchive"))), u8(target), "song.db", sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        QCOMPARE(r.value().manifest.transcripts, ArchiveTranscripts::KeepProtected);
        opensWithoutKeys(target + QStringLiteral("/song.db"));
        auto store = SqliteWorkspaceStore::open(u8(target + QStringLiteral("/song.db")));
        QVERIFY(store.ok());
        {
            auto rd = store.value()->read();
            QVERIFY(rd.ok());
            auto rec = rd.value()->transcript(seq_);
            QVERIFY(rec.ok() && rec.value());
            QVERIFY(rec.value()->ciphertext == ciphertext_);  // byte for byte
        }
        TranscriptVault vault(*store.value());
        KeyedTestCipher otherAccount(0x33);
        auto refused = vault.open(seq_, otherAccount);
        QVERIFY(!refused.ok());
        QCOMPARE(QString::fromStdString(refused.error().code), QStringLiteral("ws.transcript.decrypt"));
        // The song is untouched by the refusal; with the original account's key the ciphertext is intact.
        opensWithoutKeys(target + QStringLiteral("/song.db"));
        KeyedTestCipher originalAccount(0x5a);
        auto opened = vault.open(seq_, originalAccount);
        QVERIFY2(opened.ok(), opened.ok() ? "" : opened.error().message.c_str());
        QCOMPARE(QString::fromStdString(opened.value().request), QString::fromLatin1(kPlainRequest));
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_portable_transcripts, TestWorkspacePortableTranscripts)
#include "test_workspace_portable_transcripts.moc"
