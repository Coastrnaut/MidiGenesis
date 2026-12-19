// MG-1308 (backlog CAP-0022 AC-1): a song exported as a portable archive with its transcript kept protected is imported
// as a new song workspace on real files. The music plays without any secret (every version reads; the current version
// exports to a MIDI file holding all of its notes); three opens of the transcript with the wrong secret are refused and
// change nothing (protected bytes, transcript list and MIDI bytes equal before and after); no plain transcript text
// appears in the archive, the imported folder or a refusal message; the original secret still opens it. A planted import
// that skips the locked-transcript step (transcript left out of the new song) fails the same verification.
// "Passphrase" is the transcript's protection secret: a test-only keyed transform (clearly not a cipher) stands in for the
// account-bound protection, and a different key is the wrong passphrase. No provider, no network.
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

// Test-only keyed transform: "TKEY" + key byte + bytes XOR key. Unprotect refuses another key.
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
            return mg::Result<std::string>::fail("test.key", "protected with another passphrase");
        std::string out;
        for (char ch : c.substr(5)) out.push_back(static_cast<char>(static_cast<unsigned char>(ch) ^ key_));
        return out;
    }

private:
    unsigned char key_;
};

const char* kPlainRequest = "LOCKED-REQUEST-91c4 write a chorus hook";
const char* kPlainResponse = "LOCKED-RESPONSE-91c4 here is the chorus hook";
constexpr unsigned char kRightKey = 0x5a;
constexpr unsigned char kWrongKey = 0x21;
constexpr int kNotesPerVersion = 6;

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Locked transcript";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < kNotesPerVersion; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 60 + (i + offset) % 12;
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

bool fileTreeContains(const QString& root, const QByteArray& needle) {
    QDirIterator it(root, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (f.open(QIODevice::ReadOnly) && f.readAll().contains(needle)) return true;
    }
    return false;
}
bool fileContains(const QString& path, const QByteArray& needle) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) && f.readAll().contains(needle);
}

// What must stay identical across refused opens.
struct Sealed {
    std::string ciphertext;
    std::vector<std::string> list;  // one line per transcript row
    std::vector<std::uint8_t> midi;
    bool operator==(const Sealed&) const = default;
};

// The verification of one imported song. Returns the failures (empty = pass).
QStringList verifyImported(const QString& folder, const QString& archive, std::int64_t seq, std::size_t versions) {
    QStringList fails;
    const QString db = folder + QStringLiteral("/song.db");
    auto store = SqliteWorkspaceStore::open(u8(db));
    if (!store.ok()) return {QStringLiteral("imported song does not open")};

    // Music plays without any secret: every version reads; main exports to MIDI with all its notes.
    auto playMain = [&](std::vector<std::uint8_t>& bytes) -> bool {
        auto svc = WorkspaceService::open(*store.value());
        if (!svc.ok()) return false;
        auto head = svc->snapshot("main");
        if (!head.ok()) return false;
        std::size_t notes = 0;
        for (const auto& t : head->envelope.score.tracks) notes += t.notes.size();
        bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(head->envelope.score));
        auto back = mg::midi::readSmf(bytes);
        if (!back.ok()) return false;
        std::size_t ons = 0;
        for (const auto& tr : back.value().tracks)
            for (const auto& e : tr.events)
                if (e.kind() == 0x90 && e.data.size() >= 2 && e.data[1] > 0) ++ons;
        return notes == kNotesPerVersion && ons == notes;
    };
    {
        auto svc = WorkspaceService::open(*store.value());
        if (!svc.ok()) return {QStringLiteral("workspace service does not open")};
        auto rd = store.value()->read();
        if (!rd.ok()) return {QStringLiteral("no reader")};
        auto inv = rd.value()->inventory();
        rd.value().reset();
        if (!inv.ok() || inv->revisions.size() != versions) fails << QStringLiteral("not every version was imported");
        else
            for (const auto& id : inv->revisions)
                if (!svc->snapshotAt(id.str()).ok()) fails << QStringLiteral("a version does not read");
    }
    auto snapshot = [&](Sealed& s) -> bool {
        auto rd = store.value()->read();
        if (!rd.ok()) return false;
        auto rec = rd.value()->transcript(seq);
        auto tl = rd.value()->transcriptList();
        rd.value().reset();
        if (!rec.ok() || !rec.value() || !tl.ok()) return false;
        s.ciphertext = rec.value()->ciphertext;
        s.list.clear();
        for (const auto& i : tl.value())
            s.list.push_back(std::to_string(i.seq) + "|" + std::to_string(i.auditSeq) + "|" + i.scheme + "|" + i.cipherSha256 + "|" +
                             std::to_string(i.cipherBytes) + "|" + std::to_string(i.createdAt.ms) + "|" + std::to_string(i.expiresAt.ms));
        return playMain(s.midi);
    };
    Sealed before;
    if (!snapshot(before)) return fails << QStringLiteral("the archive's transcript is missing from the imported song (or music does not play)");

    // The archive carried exactly these protected bytes, never the plain text.
    if (!fileContains(archive, QByteArray::fromStdString(before.ciphertext))) fails << QStringLiteral("protected bytes differ from the archive");
    for (const char* plain : {kPlainRequest, kPlainResponse}) {
        if (fileContains(archive, plain)) fails << QStringLiteral("plain text in the archive");
        if (fileTreeContains(folder, plain)) fails << QStringLiteral("plain text in the imported folder");
    }

    // Wrong passphrase, three times: refused, sealed, nothing changed.
    TranscriptVault vault(*store.value());
    for (int attempt = 0; attempt < 3; ++attempt) {
        KeyedTestCipher wrong(kWrongKey);
        auto r = vault.open(seq, wrong);
        if (r.ok()) {
            fails << QStringLiteral("a wrong passphrase opened the transcript");
            continue;
        }
        if (r.error().code != "ws.transcript.decrypt") fails << QStringLiteral("wrong refusal code: %1").arg(QString::fromStdString(r.error().code));
        if (r.error().message.find("LOCKED-") != std::string::npos) fails << QStringLiteral("refusal message holds plain text");
    }
    Sealed after;
    if (!snapshot(after)) fails << QStringLiteral("transcript or music gone after refused opens");
    else if (!(after == before)) fails << QStringLiteral("sealed state changed after refused opens");
    for (const char* plain : {kPlainRequest, kPlainResponse})
        if (fileTreeContains(folder, plain)) fails << QStringLiteral("plain text in the imported folder after refusals");

    // The right passphrase still opens the original text.
    KeyedTestCipher right(kRightKey);
    auto opened = vault.open(seq, right);
    if (!opened.ok() || opened.value().request != kPlainRequest || opened.value().response != kPlainResponse)
        fails << QStringLiteral("the right passphrase does not open the original transcript");
    return fails;
}

}  // namespace

class TestImportLockedTranscript : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QString archive_;
    std::int64_t seq_ = 0;
    std::size_t versions_ = 0;

private slots:
    void initTestCase() {
        QVERIFY(dir_.isValid());
        QVERIFY(QDir(dir_.path()).mkpath(QStringLiteral("song")));
        auto store = SqliteWorkspaceStore::open(u8(dir_.filePath(QStringLiteral("song/song.db"))));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::create(*store.value(), "Locked transcript song");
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
        {
            auto rd = store.value()->read();
            QVERIFY(rd.ok());
            auto inv = rd.value()->inventory();
            QVERIFY(inv.ok());
            versions_ = inv->revisions.size();
        }
        TranscriptVault vault(*store.value());
        QVERIFY(vault.configure(true, 30).ok());
        KeyedTestCipher right(kRightKey);
        const auto audit = addAudit(*store.value());
        QVERIFY(audit > 0);
        auto saved = vault.save(audit, TranscriptText{kPlainRequest, kPlainResponse}, right);
        QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
        seq_ = saved.value();
        ArchiveRequest prot;
        archive_ = dir_.filePath(QStringLiteral("locked.mgarchive"));
        prot.target = u8(archive_);
        prot.transcripts = ArchiveTranscripts::KeepProtected;
        auto b = exportArchive(*store.value(), prot, sqliteStoreOpener());
        QVERIFY2(b.ok(), b.ok() ? "" : b.error().message.c_str());
        QCOMPARE(b.value().manifest.transcripts, ArchiveTranscripts::KeepProtected);
    }

    void importedSongPlaysAndTranscriptStaysSealed() {
        const QString target = dir_.filePath(QStringLiteral("imported"));
        auto r = importArchiveAsNewWorkspace(u8(archive_), u8(target), "song.db", sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        QCOMPARE(r.value().manifest.transcripts, ArchiveTranscripts::KeepProtected);
        const auto fails = verifyImported(target, archive_, seq_, versions_);
        QVERIFY2(fails.isEmpty(), qPrintable(fails.join("; ")));
    }

    // PLANT: the import runs, then the locked-transcript step is skipped (the transcript is left out of the new song).
    void plantSkippingTheLockedTranscriptIsDetected() {
        const QString target = dir_.filePath(QStringLiteral("planted"));
        auto r = importArchiveAsNewWorkspace(u8(archive_), u8(target), "song.db", sqliteStoreOpener());
        QVERIFY(r.ok());
        {
            auto store = SqliteWorkspaceStore::open(u8(target + QStringLiteral("/song.db")));
            QVERIFY(store.ok());
            QVERIFY(TranscriptVault(*store.value()).remove(seq_).ok());
        }
        const auto fails = verifyImported(target, archive_, seq_, versions_);
        QVERIFY2(!fails.isEmpty(), "the plant was not detected");
        QVERIFY(fails.join(" ").contains(QStringLiteral("missing")));
    }
};

MG_QTEST_GUILESS_MAIN(import_locked_transcript_check, TestImportLockedTranscript)
#include "import_locked_transcript_check.moc"
