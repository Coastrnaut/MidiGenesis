// MG-567: archive portability. A song with a full life - versions on main, an alternative with its own versions, a named
// version, a guided session with a task, a stored role candidate, a stored proposal (request journal receipt), a
// provider audit row and a transcript protected with the real Windows DPAPI cipher - is exported as a portable archive
// (default: transcripts excluded). A separate process (tests/tools/fault_portable_import.cpp, whose source uses no cipher,
// no credential store and no provider code) imports it into a NEW folder whose path has spaces and non-ASCII characters,
// with a different working directory and a different user profile, application data and temp folders, and prints the
// canonical state (tests/support/portable_canonical.h). It must equal the source's canonical state byte for byte. The
// archive bytes contain no key text, no transcript plaintext or ciphertext and no absolute paths of the source machine;
// the imported song has no transcript rows and opens and reads every version without any key. A real second machine
// or Windows account is not used (owner-only real validation).
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>
#include <string>

#include "../support/portable_canonical.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/qt/transcript_cipher.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::ws;

namespace {

constexpr const char* kFakeKey = "sk-ant-fake-portability-0123456789abcdefghijklmnop";
constexpr const char* kPlainRequest = "PORTABLE-PLAINTEXT-REQUEST-91c2 write a bass line";
constexpr const char* kPlainResponse = "PORTABLE-PLAINTEXT-RESPONSE-91c2 here it is";

Composition song(int offset) {
    Composition c;
    c.title = "Portable";
    for (const char* name : {"Lead", "Bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        for (int b = 0; b < 8; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * 1920;
            n.duration = 960;
            n.pitch = (std::string(name) == "Lead" ? 70 : 40) + (b + offset) % 7;
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

QByteArray bytesOf(const QString& p) {
    QFile f(p);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

// docs/lab/macos.md MAC-TEST-029: the real DPAPI cipher exists only on Windows; elsewhere the platform cipher refuses
// (ws.transcript.encrypt), so the transcript is protected with a test-only reversible transform there (clearly not a
// cipher, marked output). The archive checks below are the same either way.
class TestOnlyCipher : public TranscriptCipher {
public:
    std::string scheme() const override { return "test-only-v1"; }
    Result<std::string> protect(std::string_view p) override {
        std::string out = "TESTCIPHERTEXT";
        for (char c : p) out.push_back(static_cast<char>(static_cast<unsigned char>(c) ^ 0x5a));
        return out;
    }
    Result<std::string> unprotect(std::string_view c) override { return std::string(c.substr(14)); }
};

std::unique_ptr<TranscriptCipher> transcriptCipherForTest() {
    if constexpr (platform::kWindows) return std::make_unique<qt::DpapiTranscriptCipher>();
    else return std::make_unique<TestOnlyCipher>();
}

}  // namespace

class TestFaultArchivePortability : public QObject {
    Q_OBJECT
private slots:
    void moveToCleanPathAndProfile();
};

void TestFaultArchivePortability::moveToCleanPathAndProfile() {
    QTemporaryDir machineA;
    QVERIFY(QDir(machineA.path()).mkpath(QStringLiteral("song")));
    const QString sourceDb = machineA.filePath(QStringLiteral("song/workspace.sqlite"));
    std::string ciphertext;
    {
        auto store = SqliteWorkspaceStore::open(u8(sourceDb));
        QVERIFY(store.ok());
        IdGenerator ids;
        auto svc = WorkspaceService::create(*store.value(), "Portable song", ids);
        QVERIFY(svc.ok());
        auto person = DocumentBridge::attach(svc.value());
        QVERIFY(person.ok());
        for (int v = 0; v < 5; ++v) QVERIFY(person->edit(song(v), "edit").ok());
        QVERIFY(person->undo().ok());
        auto head = svc->snapshot("main").value();
        QVERIFY(svc->nameVersion(head.revision.id.str(), "Verse idea", Actor::user()).ok());
        QVERIFY(svc->createBranch("alternative", BranchKind::Alternative, "main", Actor::user()).ok());
        auto alt = DocumentBridge::attach(svc.value(), "alternative");
        QVERIFY(alt.ok());
        QVERIFY(alt->edit(song(20), "alt edit").ok());
        QVERIFY(alt->edit(song(21), "alt edit 2").ok());
        // Session, task, stored candidate.
        auto tx = std::move(store.value()->write()).take();
        const UtcTime t = utcNow();
        WorkspaceSessionRecord s{ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt, "{\"brief\":\"pop\"}",
                                 SessionStatus::Active, t, t};
        TaskRecord tr;
        tr.id = ids.next<IdKind::Task>().value();
        tr.session = s.id;
        tr.role = "bass_specialist";
        tr.baseRevision = head.revision.id;
        tr.providerProfile = "pp_0a3e000000000027";
        tr.createdAt = tr.updatedAt = t;
        QVERIFY(tx->insertSession(s).ok() && tx->insertTask(tr).ok() && tx->commit().ok());
        tx.reset();
        orch::NotePatch p;
        p.modify = {orch::NoteModify{head.envelope.score.tracks[1].notes[2].id, 33, std::nullopt, std::nullopt, std::nullopt}};
        auto cand = orch::storeIngestedCandidate(svc.value(), ids, tr.id, orch::CandidateProvenance{"bass_specialist", "offline", "native", false},
                                                 head, orch::checkNotePatch(head.envelope.score, orch::IngestScope::bars("bass_specialist", 1, 8, {"Bass"}), p), t);
        QVERIFY2(cand.ok(), cand.ok() ? "" : cand.error().code.c_str());
        // A stored proposal through the request journal.
        RequestJournal journal(*store.value(), ids);
        IntentInput in;
        in.task = tr.id;
        in.requestDigest = std::string(64, 'c');
        auto intent = journal.recordIntent(in);
        QVERIFY(intent.ok());
        QVERIFY(journal.dispatch(intent.value().attempt, [](DispatchPermit permit) { return permit.consume(); }).ok());
        Composition changed = head.envelope.score;
        changed.tracks[0].notes[0].pitch = 60;
        ReceiptInput receipt;
        receipt.attempt = intent.value().attempt;
        receipt.proposed = envelopeWithScore(head.envelope, changed, "proposal").value();
        receipt.provenance = R"({"role":"bass_specialist","profile":"pp_0a3e000000000027","model":"scripted"})";
        QVERIFY(journal.recordReceipt(receipt).ok());
        // An audit row and a DPAPI-protected transcript holding key-like text.
        ProviderAuditRecord e;
        e.sessionLabel = "song";
        e.role = "bass_specialist";
        e.providerProfile = "pp_0a3e000000000027";
        e.providerName = "scripted";
        e.providerKind = "local_compatible";
        e.model = "m";
        e.schemaHash = e.requestHash = std::string(64, 'a');
        e.responseHash = std::string(64, 'b');
        e.outcome = AuditOutcome::Completed;
        e.createdAt = utcNow();
        auto auditSeq = ProviderAuditLog(*store.value()).append(e);
        QVERIFY(auditSeq.ok());
        TranscriptVault vault(*store.value());
        QVERIFY(vault.configure(true, 30).ok());
        const auto cipher = transcriptCipherForTest();
        TranscriptCipher& dpapi = *cipher;
        // The vault refuses transcript text that still holds key-like secrets (only redacted text is ever stored).
        auto refused = vault.save(auditSeq.value(), TranscriptText{std::string(kPlainRequest) + " " + kFakeKey, kPlainResponse}, dpapi);
        QVERIFY(!refused.ok());
        QCOMPARE(QString::fromStdString(refused.error().code), QStringLiteral("ws.transcript.unredacted"));
        auto saved = vault.save(auditSeq.value(), TranscriptText{kPlainRequest, kPlainResponse}, dpapi);
        QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().code.c_str());
        auto rec = std::move(store.value()->read()).take()->transcript(saved.value()).value();
        QVERIFY(rec.has_value());
        ciphertext = rec->ciphertext;
    }
    // Source canonical state and the export.
    std::string sourceCanonical;
    const QString archive = machineA.filePath(QStringLiteral("Portable song.mgarchive"));
    {
        auto store = SqliteWorkspaceStore::open(u8(sourceDb));
        QVERIFY(store.ok());
        auto c = mg::test::portableCanonical(*store.value());
        QVERIFY2(c.ok(), c.ok() ? "" : c.error().code.c_str());
        sourceCanonical = c.value();
        ArchiveRequest req;
        req.target = u8(archive);
        auto ex = exportArchive(*store.value(), req, sqliteStoreOpener());
        QVERIFY2(ex.ok(), ex.ok() ? "" : ex.error().code.c_str());
        QCOMPARE(ex.value().manifest.transcripts, ArchiveTranscripts::Excluded);
    }
    // No secret, transcript or source path inside the archive bytes.
    const QByteArray bytes = bytesOf(archive);
    QVERIFY(!bytes.isEmpty());
    QVERIFY(!bytes.contains(kFakeKey));
    QVERIFY(!bytes.contains("sk-ant"));
    QVERIFY(!bytes.contains(kPlainRequest));
    QVERIFY(!bytes.contains(kPlainResponse));
    QVERIFY(ciphertext.size() > 32);
    QVERIFY(!bytes.contains(QByteArray::fromStdString(ciphertext.substr(0, 32))));
    QVERIFY(!bytes.contains(QDir::toNativeSeparators(machineA.path()).toUtf8()));
    QVERIFY(!bytes.contains(machineA.path().toUtf8()));
    QVERIFY(!bytes.contains(QDir::homePath().toUtf8()));
    QVERIFY(!bytes.contains(QDir::toNativeSeparators(QDir::homePath()).toUtf8()));

    // "Machine B": another process, another folder (spaces and non-ASCII), another working directory and user profile.
    QTemporaryDir machineB;
    const QString profileB = machineB.filePath(QStringLiteral("profile"));
    for (const char* sub : {"profile/AppData/Roaming", "profile/AppData/Local/Temp", "work", "Songs"}) QVERIFY(QDir(machineB.path()).mkpath(sub));
    const QString moved = machineB.filePath(QStringLiteral("Songs/Moved archive.mgarchive"));
    QVERIFY(QFile::copy(archive, moved));
    const QString target = machineB.filePath(QString::fromUtf8("Songs/Imported s\xC3\xB6ng folder"));
    QProcess child;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("USERPROFILE"), QDir::toNativeSeparators(profileB));
    env.insert(QStringLiteral("HOMEPATH"), QDir::toNativeSeparators(profileB).mid(2));
    env.insert(QStringLiteral("APPDATA"), QDir::toNativeSeparators(profileB + "/AppData/Roaming"));
    env.insert(QStringLiteral("LOCALAPPDATA"), QDir::toNativeSeparators(profileB + "/AppData/Local"));
    env.insert(QStringLiteral("TEMP"), QDir::toNativeSeparators(profileB + "/AppData/Local/Temp"));
    env.insert(QStringLiteral("TMP"), QDir::toNativeSeparators(profileB + "/AppData/Local/Temp"));
    child.setProcessEnvironment(env);
    child.setWorkingDirectory(machineB.filePath(QStringLiteral("work")));
    child.start(QStringLiteral(MG_PORTABLE_IMPORT), {QStringLiteral(MG_PORTABLE_IMPORT_PROGRAM), moved, target});
    QVERIFY(child.waitForFinished(120000));
    const QByteArray out = child.readAllStandardOutput();
    QVERIFY2(child.exitCode() == 0, out.constData());
    QString profileSeen, canonicalSeen;
    int transcripts = -1;
    for (const QByteArray& line : out.split('\n')) {
        const QByteArray l = line.trimmed();
        if (l.startsWith("profile ")) profileSeen = QString::fromLocal8Bit(l.mid(8));
        if (l.startsWith("transcripts ")) transcripts = l.mid(12).toInt();
        if (l.startsWith("canonical ")) canonicalSeen = QString::fromUtf8(l.mid(10));
    }
    QCOMPARE(QDir::fromNativeSeparators(profileSeen), QDir::fromNativeSeparators(QDir::toNativeSeparators(profileB)));
    QCOMPARE(transcripts, 0);
    QVERIFY(!canonicalSeen.isEmpty());
    QCOMPARE(canonicalSeen.toStdString(), sourceCanonical);  // byte-identical canonical state

    // The moved song opens and reads every version without any key, and nothing in it names machine A.
    const QString importedDb = target + "/workspace.sqlite";
    QVERIFY(!bytesOf(importedDb).contains(machineA.path().toUtf8()));
    {
        SqliteOptions o;
        o.readOnly = true;
        auto store = SqliteWorkspaceStore::open(u8(importedDb), o);
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        auto inv = std::move(store.value()->read()).take()->inventory();
        QVERIFY(inv.ok());
        for (const auto& id : inv.value().revisions) QVERIFY(svc->snapshotAt(id.str()).ok());
        QCOMPARE(std::move(store.value()->read()).take()->transcriptList().value().size(), std::size_t{0});
    }
    // The source song is unchanged by the export and keeps its own transcript.
    {
        auto store = SqliteWorkspaceStore::open(u8(sourceDb));
        QVERIFY(store.ok());
        QCOMPARE(mg::test::portableCanonical(*store.value()).value(), sourceCanonical);
        QCOMPARE(std::move(store.value()->read()).take()->transcriptList().value().size(), std::size_t{1});
    }
    qInfo("MG-567 portability: archive %lld bytes moved to another folder (spaces, non-ASCII), working directory and user "
          "profile; imported by a separate process with no cipher or credential code; canonical state byte-identical (%zu "
          "bytes); 0 transcripts travelled; no key text, transcript plaintext or ciphertext, or source path in the archive",
          static_cast<long long>(bytes.size()), sourceCanonical.size());
}

MG_QTEST_GUILESS_MAIN(test_fault_archive_portability, TestFaultArchivePortability)
#include "test_fault_archive_portability.moc"
