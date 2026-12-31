// MG-179: what leaves the machine. Seeded private strings never reach a 127.0.0.1 mock; the payload preview is
// byte-identical to what is sent; local-only mode refuses remote providers with zero connections; local transcript
// retention is off by default, purges and deletes; and no component other than the guarded transport contains
// network client code (no telemetry). Fake keys and synthetic strings only.
// MG-4173: expiry keeps recent, cut-off, future and undated entries, previews without deleting, names what it cannot
// delete, and never touches files that are not studio transcripts or anything outside the folder.
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTimeZone>
#include <QtTest>
#include <map>
#ifndef Q_OS_WIN
#include <unistd.h>
#endif

#include "../support/mock_http_server.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/sent_names.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/claude_batch.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/transcripts.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const char* kKey = "sk-ant-api03-test-key-not-real-000000";
const QByteArray kClaudeOk = R"({"type":"message","role":"assistant","model":"claude-test-model","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn"})";
const QByteArray kLocalOk = R"({"id":"c1","model":"test-model","choices":[{"index":0,"message":{"role":"assistant","content":"ok"},"finish_reason":"stop"}]})";

PrivacyPolicy testPolicy() {
    PrivacyPolicy p;
    p.personalTerms = {"Alexandra", "STUDIO-PC-7"};
    return p;
}
ClaudeConfig claudeFor(const MockHttpServer& s, int* credentialReads = nullptr) {
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
    c.model = "claude-test-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [credentialReads] {
        if (credentialReads) ++*credentialReads;
        return std::optional<QString>(QString(kKey));
    };
    c.consent = [] { return true; };
    return c;
}
LlmEndpointConfig localFor(const MockHttpServer& s) {
    LlmEndpointConfig c;
    c.baseUrl = s.url();
    c.model = "test-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    return c;
}
Composition privateScore() {
    Composition c;
    c.title = "Alexandra private demo";
    c.metadata["source"] = R"(C:\)" R"(Users\alexandra\Music\demo.mid)";
    c.metadata["owner"] = "alexandra@example.com";
    Section s;
    s.label = "intro";
    s.type = "intro";
    s.bars = 4;
    c.sections.push_back(s);
    Track t;
    t.name = "Alexandra lead";
    t.role = TrackRole::Lead;
    t.notes = {Note{0, 480, 62, 90}};
    c.tracks.push_back(t);
    return c;
}
StructuredRequest seededRequest() {
    StructuredRequest r;
    r.system = "You help with music.";
    r.turns = {{"user", "Context:\n" + minimalScoreContext(privateScore(), testPolicy()) +
                            "\nRequest from Alexandra on STUDIO-PC-7: see \\\\server\\share\\notes.txt and C:\\Users\\alexandra\\Music\\demo.mid, "
                            "mail alexandra@example.com, key " + std::string(kKey)}};
    r.maxTokens = 64;
    return r;
}
const char* kSeeded[] = {"Alexandra", "alexandra", "STUDIO-PC-7", "server\\share", "Users", "example.com", "sk-ant", "demo.mid", "private demo"};
}  // namespace

class TestPrivacyPayload : public QObject {
    Q_OBJECT
private slots:
    void noSeededStringReachesTheServer();
    void claudePreviewEqualsSentBody();
    void compatiblePreviewEqualsSentBody();
    void previewsTakeTheSongsTracks();  // MG-4717 FR-011
    void previewDestinations();
    void localOnlyRefusesRemoteWithZeroConnections();
    void defaultPolicyAddsUserAndComputer();
    void defaultPolicyReadsPosixUserNames();
    void transcriptRetentionOffByDefault();
    void transcriptPurgeAndDelete();
    void transcriptRejectsUnsafeIdsAndUnwritableDirs();
    void transcriptExpiryKeepsRecentAndPreviewsExactly();     // MG-4173 US1
    void transcriptExpiryLeavesWhatIsNotATranscript();        // MG-4173 US3
    void transcriptExpiryHoldsEveryEntryAfterANoUnderOff();   // MG-4173 a44: a No under "off"
    void transcriptExpiryNamesAFileItCannotDelete();          // MG-4173 US3
    void noTelemetrySurface();
};

void TestPrivacyPayload::noSeededStringReachesTheServer() {
    MockHttpServer srv;
    srv.body = kClaudeOk;
    ClaudeMessagesProvider claude(claudeFor(srv));
    PrivacyFilteredProvider filtered(claude, testPolicy());
    QVERIFY(filtered.send(seededRequest()).ok);
    const QByteArray body = srv.lastBody();
    for (const char* s : kSeeded) QVERIFY2(!body.contains(s), (QByteArray(s) + " reached the server").constData());
    QVERIFY(body.contains("[path]") && body.contains("[email]") && body.contains("[personal]") && body.contains("[secret]"));
    QVERIFY(body.contains("intro"));  // the music still arrives
    QVERIFY(filtered.lastReport().total() >= 6);
}

void TestPrivacyPayload::claudePreviewEqualsSentBody() {
    MockHttpServer srv;
    srv.body = kClaudeOk;
    int reads = 0;
    const auto cfg = claudeFor(srv, &reads);
    const auto preview = previewClaudePayload(cfg, seededRequest(), testPolicy());
    QCOMPARE(reads, 0);  // a preview never reads the credential
    ClaudeMessagesProvider claude(cfg);
    PrivacyFilteredProvider filtered(claude, testPolicy());
    QVERIFY(filtered.send(seededRequest()).ok);
    QCOMPARE(preview.body, srv.lastBody());
    bool sawAuth = false;
    for (const auto& [n, v] : preview.headers) {
        QVERIFY(!v.contains(kKey));
        if (n == "authorization") {
            sawAuth = true;
            QCOMPARE(v, QByteArray("Bearer [REDACTED]"));
        }
    }
    QVERIFY(sawAuth);
    QVERIFY(!preview.body.contains("sk-ant"));
    QVERIFY(preview.decision.allowed);
    QCOMPARE(preview.report.total(), filtered.lastReport().total());
}

void TestPrivacyPayload::compatiblePreviewEqualsSentBody() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    auto cfg = localFor(srv);
    cfg.apiToken = [] { return std::optional<QString>(QStringLiteral("local-token-test-123456")); };
    auto req = seededRequest();
    req.outputSchema = Json::parse(R"({"type":"object"})").value();
    const auto preview = previewCompatiblePayload(cfg, req, testPolicy());
    OpenAiCompatibleProvider p(cfg);
    PrivacyFilteredProvider filtered(p, testPolicy());
    QVERIFY(filtered.send(req).ok);
    QCOMPARE(preview.body, srv.lastBody());
    for (const auto& [n, v] : preview.headers) QVERIFY(!v.contains("local-token-test"));
}

// MG-4717 FR-011: a request that carries its song's tracks shows, in each of the three previews, the names that are sent: the safe
// form of a cut name when names are shared, "<role> <n>" when they are withheld. Without the tracks the same request keeps the
// fragment, so the assertion notices tracks that a preview drops.
void TestPrivacyPayload::previewsTakeTheSongsTracks() {
    Composition song;
    Track lead;
    lead.id = 7;
    lead.role = TrackRole::Lead;
    lead.name = std::string(55, 'a') + " Alexandra zzzzz";  // the cut keeps "Alexa" of the personal term
    song.tracks.push_back(lead);
    const std::string sentName = SentTrackNames(song).at(0);
    QVERIFY2(sentName.find("Alexa") != std::string::npos && sentName.find("Alexandra") == std::string::npos, sentName.c_str());
    StructuredRequest bare;
    bare.model = "test-model";
    bare.system = "You help with music.";
    bare.turns = {{"user", "Make the track " + sentName + " softer.", {}, {}}};
    bare.maxTokens = 64;
    StructuredRequest withTracks = bare;
    withTracks.songTracks = songTrackAliases(song);

    for (const bool shared : {true, false}) {
        PrivacyPolicy policy = testPolicy();
        policy.shareTrackNames = shared;
        MockHttpServer claudeSrv, localSrv;
        claudeSrv.body = kClaudeOk;
        localSrv.body = kLocalOk;
        const auto claudeCfg = claudeFor(claudeSrv);
        const auto localCfg = localFor(localSrv);
        const auto bodies = [&](const StructuredRequest& r) {
            return std::vector<QByteArray>{previewClaudePayload(claudeCfg, r, policy).body, previewClaudeBatchPayload(claudeCfg, {{"one", r}}, policy).body,
                                           previewCompatiblePayload(localCfg, r, policy).body};
        };
        for (const QByteArray& body : bodies(bare)) QVERIFY2(body.contains("Alexa"), body.constData());
        const auto shown = bodies(withTracks);
        for (const QByteArray& body : shown) {
            QVERIFY2(!body.contains("Alexa"), body.constData());
            QVERIFY2(shared ? body.contains(std::string(55, 'a').c_str()) && body.contains(" #7 softer.") : body.contains("lead 1 softer."), body.constData());
        }
        // ... and they are the bytes that the window route's own chain sends: the tracks come from SongScopedProvider there.
        const auto none = [] { return PrivateMarks{}; };
        ClaudeMessagesProvider claude(claudeCfg);
        PrivacyFilteredProvider claudeFiltered(claude, policy);
        QVERIFY(SongScopedProvider(claudeFiltered, song, none).send(bare).ok);
        QCOMPARE(shown[0], claudeSrv.lastBody());
        OpenAiCompatibleProvider local(localCfg);
        PrivacyFilteredProvider localFiltered(local, policy);
        QVERIFY(SongScopedProvider(localFiltered, song, none).send(bare).ok);
        QCOMPARE(shown[2], localSrv.lastBody());
        QCOMPARE(shown[1], buildBatchBody({{"one", sanitizeRequest(withTracks, policy)}}, claudeCfg));
    }
}

void TestPrivacyPayload::previewDestinations() {
    MockHttpServer srv;
    const auto local = previewCompatiblePayload(localFor(srv), seededRequest(), testPolicy());
    QVERIFY(!local.leavesComputer);
    QVERIFY(local.destination.contains("this computer"));
    QVERIFY(!local.retention.leavesComputer);
    ClaudeConfig remote;
    remote.model = "claude-test-model";
    remote.network.mode = NetworkMode::ApprovedRemote;
    remote.network.allowlist = {knownProviderEntries().front()};
    const auto r = previewClaudePayload(remote, seededRequest(), testPolicy());
    QVERIFY(r.leavesComputer);
    QVERIFY(r.destination.contains("api.anthropic.com"));
    QCOMPARE(QString::fromStdString(r.retention.checkedOn), QString("2026-11-30"));
}

void TestPrivacyPayload::localOnlyRefusesRemoteWithZeroConnections() {
    ClaudeConfig remote;  // the official endpoint, never contacted in tests
    remote.model = "claude-test-model";
    remote.network.mode = NetworkMode::LocalOnly;
    remote.credential = [] { return std::optional<QString>(QString(kKey)); };
    remote.consent = [] { return true; };
    const auto preview = previewClaudePayload(remote, seededRequest(), testPolicy());
    QVERIFY(!preview.decision.allowed);
    QCOMPARE(preview.decision.code, QString("net.local_only"));
    ClaudeMessagesProvider claude(remote);
    const auto r = claude.send(seededRequest());
    QCOMPARE(r.failure.kind, FailureKind::PolicyRefused);
    QCOMPARE(r.failure.code, std::string("net.local_only"));  // refused before any network object exists
    MockHttpServer srv;  // the loopback server works in the same mode
    srv.body = kLocalOk;
    QVERIFY(OpenAiCompatibleProvider(localFor(srv)).send(seededRequest()).ok);
    QCOMPARE(srv.connections, 1);
}

void TestPrivacyPayload::defaultPolicyAddsUserAndComputer() {
    const auto p = defaultPrivacyPolicy();
    const QString user = qEnvironmentVariable("USERNAME");
    const QString host = qEnvironmentVariable("COMPUTERNAME");
    auto has = [&](const QString& v) {
        for (const auto& t : p.personalTerms) if (QString::fromStdString(t).compare(v, Qt::CaseInsensitive) == 0) return true;
        return false;
    };
    if (user.size() >= 3) QVERIFY(has(user));
    if (host.size() >= 3) QVERIFY(has(host));
    QVERIFY(!p.shareTitle);
    QVERIFY(!p.shareTrackNames);
}

// MG-1196: the account name is in USER or LOGNAME on macOS and Linux. Planted names are replaced; a general account name is
// not added, so music text such as "root note" stays as written.
void TestPrivacyPayload::defaultPolicyReadsPosixUserNames() {
    struct EnvGuard {
        const char* name;
        bool set;
        QByteArray before;
        explicit EnvGuard(const char* n) : name(n), set(qEnvironmentVariableIsSet(n)), before(qgetenv(n)) {}
        ~EnvGuard() {
            if (set) qputenv(name, before);
            else qunsetenv(name);
        }
    } windowsUser("USERNAME"), user("USER"), logname("LOGNAME");
    const std::string text = "by Plantedlogin and Plantedalias: the root note moves for the user";
    qunsetenv("USERNAME");
    qputenv("USER", "plantedlogin");
    qputenv("LOGNAME", "plantedalias");
    const std::string redacted = mg::ai::redactText(text, defaultPrivacyPolicy());
    QCOMPARE(redacted, std::string("by [personal] and [personal]: the root note moves for the user"));
    qputenv("USER", "root");
    qputenv("LOGNAME", "User");
    QCOMPARE(mg::ai::redactText(text, defaultPrivacyPolicy()), text);
}

void TestPrivacyPayload::transcriptRetentionOffByDefault() {
    QTemporaryDir d;
    TranscriptStore store(d.path(), 0, testPolicy());
    const auto r = store.append({"s1", QDateTime::currentDateTimeUtc(), "claude@x", "m", "request", "response"});
    QVERIFY(r.ok());
    QVERIFY(!r.value());  // nothing stored
    QVERIFY(QDir(d.path()).entryList(QDir::Files).isEmpty());
}

void TestPrivacyPayload::transcriptPurgeAndDelete() {
    QTemporaryDir d;
    TranscriptStore store(d.path(), 7, testPolicy());
    const QDateTime now = QDateTime(QDate(2026, 11, 30), QTime(12, 0), QTimeZone::utc());
    QVERIFY(store.append({"old", now.addDays(-8), "claude@x", "m", "from C:\\Users\\alexandra\\a.mid", "ok"}).value());
    QVERIFY(store.append({"new", now.addDays(-1), "claude@x", "m", "Alexandra asked; key " + QString(kKey), "ok"}).value());
    QCOMPARE(store.sessions().size(), 2);
    for (const auto& f : QDir(d.path()).entryList(QDir::Files)) {
        QFile file(d.filePath(f));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray text = file.readAll();
        QVERIFY2(!text.contains("Users") && !text.contains("Alexandra") && !text.contains("sk-ant"), text.constData());
    }
    QCOMPARE(store.purgeExpired(now), 1);
    QCOMPARE(store.sessions(), QStringList{"new"});
    QCOMPARE(store.load("new").size(), size_t(1));
    QVERIFY(store.append({"other", now, "local@x", "m", "q", "a"}).value());
    QVERIFY(store.deleteSession("other"));
    QCOMPARE(store.deleteAll(), 1);
    QVERIFY(QDir(d.path()).entryList(QDir::Files).isEmpty());
}

void TestPrivacyPayload::transcriptRejectsUnsafeIdsAndUnwritableDirs() {
    QTemporaryDir d;
    TranscriptStore store(d.path(), 7, testPolicy());
    const auto bad = store.append({"..\\escape", QDateTime::currentDateTimeUtc(), "p", "m", "q", "a"});
    QVERIFY(!bad.ok());
    QCOMPARE(bad.error().code, std::string("transcript.bad_session"));
    QFile blocker(d.filePath("not-a-dir"));
    QVERIFY(blocker.open(QIODevice::WriteOnly));
    blocker.close();
    TranscriptStore blocked(d.filePath("not-a-dir/sub"), 7, testPolicy());
    const auto io = blocked.append({"s1", QDateTime::currentDateTimeUtc(), "p", "m", "q", "a"});
    QVERIFY(!io.ok());
    QCOMPARE(io.error().code, std::string("transcript.io"));
    QVERIFY(retentionDaysValid(365) && retentionDaysValid(0) && !retentionDaysValid(366) && !retentionDaysValid(-1));
}

namespace {
const QDateTime kNow = QDateTime(QDate(2026, 11, 30), QTime(12, 0), QTimeZone::utc());
QByteArray readBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
}
void writeRaw(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(bytes);
}
// A file in the studio's own shape (version 1, session, entries) with the given "at" texts.
QByteArray transcriptBytes(const QString& session, const QStringList& ats) {
    QByteArray entries;
    for (const auto& at : ats)
        entries += (entries.isEmpty() ? "" : ",") + QByteArray(R"({"at":")") + at.toUtf8() + R"(","provider":"p","model":"m","request":"q","response":"a"})";
    return R"({"version":1,"session":")" + session.toUtf8() + R"(","entries":[)" + entries + "]}";
}
QString iso(const QDateTime& t) { return t.toUTC().toString(Qt::ISODate); }
}  // namespace

// a44: under "off" the question names every entry, so a No holds every entry: dated, undated and dated in the future
// (the planted fault: the date comparison let the future entry go at the next check).
void TestPrivacyPayload::transcriptExpiryHoldsEveryEntryAfterANoUnderOff() {
    QTemporaryDir d;
    writeRaw(d.filePath("dated.json"), transcriptBytes("dated", {iso(kNow.addDays(-3))}));
    writeRaw(d.filePath("undated.json"), transcriptBytes("undated", {"not a date"}));
    writeRaw(d.filePath("future.json"), transcriptBytes("future", {iso(kNow.addDays(2))}));
    TranscriptStore store(d.path(), 0, testPolicy());
    QCOMPARE(store.planExpiry(kNow).entriesRemoved, 3);  // the question under "off" names all three
    const TranscriptExpiry held = store.expire(kNow.addDays(5), kNow);  // the next check, after a No at kNow
    QCOMPARE(held.entriesHeld, 3);
    QCOMPARE(held.entriesRemoved, 0);
    QCOMPARE(held.filesDeleted, 0);
    QCOMPARE(store.sessions(), (QStringList{"dated", "future", "undated"}));
}

void TestPrivacyPayload::transcriptExpiryKeepsRecentAndPreviewsExactly() {
    QTemporaryDir d;
    TranscriptStore store(d.path(), 7, testPolicy());
    QVERIFY(store.append({"old", kNow.addDays(-8), "p", "m", "q", "a"}).value());
    QVERIFY(store.append({"mixed", kNow.addDays(-8), "p", "m", "q", "a"}).value());
    QVERIFY(store.append({"mixed", kNow.addDays(-1), "p", "m", "q", "a"}).value());
    QVERIFY(store.append({"edge", kNow.addDays(-7), "p", "m", "q", "a"}).value());     // exactly at the cut-off: stays
    QVERIFY(store.append({"future", kNow.addDays(2), "p", "m", "q", "a"}).value());   // end date not reached: stays
    writeRaw(d.filePath("emptyfile.json"), transcriptBytes("emptyfile", {}));         // a studio transcript with no entries
    QCOMPARE(store.sessions().size(), 5);

    const TranscriptExpiry plan = store.planExpiry(kNow);  // the preview deletes nothing
    QCOMPARE(plan.entriesRemoved, 2);
    QCOMPARE(plan.filesDeleted, 2);
    QCOMPARE(plan.filesShortened, 1);
    QCOMPARE(plan.oldestRemoved, kNow.addDays(-8));  // MG-4173 ruling 3: the question names the oldest and newest date
    QCOMPARE(plan.newestRemoved, kNow.addDays(-8));
    // Lead ruling 4: entries dated at or before keepUpTo are held back and counted, newer expired ones still go.
    const TranscriptExpiry held = store.planExpiry(kNow, kNow.addDays(-9));
    QCOMPARE(held.entriesHeld, 0);
    QCOMPARE(held.entriesRemoved, 2);
    // a44: an entry exactly at keepUpTo was not named by the question (only entries before the cut-off are): not held.
    QCOMPARE(store.planExpiry(kNow, kNow.addDays(-8)).entriesHeld, 0);
    const TranscriptExpiry heldAll = store.planExpiry(kNow, kNow.addDays(-8).addSecs(1));
    QCOMPARE(heldAll.entriesHeld, 2);
    QCOMPARE(heldAll.entriesRemoved, 0);
    QCOMPARE(heldAll.held, (QStringList{"mixed.json", "old.json"}));
    QCOMPARE(store.sessions().size(), 5);
    QCOMPARE(store.load("mixed").size(), size_t(2));

    const TranscriptExpiry done = store.expire(kNow);
    QCOMPARE(done.entriesRemoved, plan.entriesRemoved);
    QCOMPARE(done.filesDeleted, plan.filesDeleted);
    QCOMPARE(done.filesShortened, plan.filesShortened);
    QVERIFY(done.failed.isEmpty() && done.undated.isEmpty() && done.foreign.isEmpty());
    QCOMPARE(store.sessions(), (QStringList{"edge", "future", "mixed"}));
    QCOMPARE(store.load("mixed").size(), size_t(1));
    QCOMPARE(store.load("mixed").front().at, kNow.addDays(-1));
    QVERIFY2(done.text().contains("2 expired transcript entries removed (2 files deleted, 1 shortened)"), qPrintable(done.text()));
    QVERIFY(store.expire(kNow).changedNothing());
    QVERIFY(store.expire(kNow).text().isEmpty());

    TranscriptStore off(d.path(), 0, testPolicy());  // retention off: nothing the studio wrote may stay
    QCOMPARE(off.planExpiry(kNow).filesDeleted, 3);
    QCOMPARE(off.purgeExpired(kNow), 3);
    QVERIFY(off.sessions().isEmpty());
    QVERIFY(QDir(d.path()).entryList(QDir::Files).isEmpty());
}

void TestPrivacyPayload::transcriptExpiryLeavesWhatIsNotATranscript() {
    QTemporaryDir d;
    QVERIFY(QDir(d.path()).mkpath("t/folder.json"));
    const QString t = d.filePath("t");
    TranscriptStore store(t, 7, testPolicy());
    QVERIFY(store.append({"old", kNow.addDays(-8), "p", "m", "q", "a"}).value());
    writeRaw(QDir(t).filePath("undated.json"), transcriptBytes("undated", {"not a date", iso(kNow.addDays(-8))}));
    // Not studio transcripts, inside the folder: another shape, broken JSON, a session that differs from the name, a
    // name the studio never writes; plus another extension, a sub-folder's file and a file outside the folder.
    const std::map<QString, QByteArray> keep = {
        {QDir(t).filePath("notes.json"), R"({"title":"mine"})"},
        {QDir(t).filePath("broken.json"), "{not json"},
        {QDir(t).filePath("wrongsession.json"), transcriptBytes("other", {iso(kNow.addDays(-30))})},
        {QDir(t).filePath("bad name.json"), transcriptBytes("bad name", {iso(kNow.addDays(-30))})},
        {QDir(t).filePath("song.mid"), QByteArray("MThd\0\0\0\6", 8)},
        {QDir(t).filePath("folder.json/inner.json"), transcriptBytes("inner", {iso(kNow.addDays(-30))})},
        {d.filePath("outside.json"), transcriptBytes("outside", {iso(kNow.addDays(-30))})},
    };
    for (const auto& [path, bytes] : keep) writeRaw(path, bytes);
    auto unchanged = [&] {
        for (const auto& [path, bytes] : keep) QVERIFY2(readBytes(path) == bytes, qPrintable(path));
    };

    QCOMPARE(store.sessions(), (QStringList{"old", "undated"}));
    const TranscriptExpiry r = store.expire(kNow);
    unchanged();
    QCOMPARE(r.entriesRemoved, 2);  // old's entry and undated's dated entry
    QCOMPARE(r.filesDeleted, 1);
    QCOMPARE(r.filesShortened, 1);
    QCOMPARE(r.undated, QStringList{"undated.json"});
    QStringList foreign = r.foreign;
    foreign.sort();
    QCOMPARE(foreign, (QStringList{"bad name.json", "broken.json", "notes.json", "wrongsession.json"}));
    QVERIFY(r.failed.isEmpty());
    QCOMPARE(store.load("undated").size(), size_t(1));
    QVERIFY(!store.load("undated").front().at.isValid());
    QVERIFY2(r.text().contains("Kept, date not readable: undated.json."), qPrintable(r.text()));
    QVERIFY2(r.text().contains("Not studio transcripts, left in place: ") && r.text().contains("notes.json"), qPrintable(r.text()));
    QVERIFY(!r.text().contains("mine"));  // names and counts only, never content

    // A write never replaces a file of the same name that is not a studio transcript (FR-010).
    const auto refused = store.append({"notes", kNow, "p", "m", "q", "a"});
    QVERIFY(!refused.ok());
    QCOMPARE(refused.error().code, std::string("transcript.io"));
    QVERIFY(!store.deleteSession("notes"));
    unchanged();

    // Retention 0 removes the undated transcript too, and still nothing else.
    TranscriptStore off(t, 0, testPolicy());
    const TranscriptExpiry o = off.expire(kNow);
    QCOMPARE(o.filesDeleted, 1);
    QVERIFY(o.undated.isEmpty());
    unchanged();
    QVERIFY(store.append({"fresh", kNow, "p", "m", "q", "a"}).value());
    QCOMPARE(store.deleteAll(), 1);  // only the studio transcript
    QVERIFY(store.sessions().isEmpty());
    unchanged();
}

void TestPrivacyPayload::transcriptExpiryNamesAFileItCannotDelete() {
    QTemporaryDir d;
    TranscriptStore store(d.path(), 7, testPolicy());
    QVERIFY(store.append({"stuck", kNow.addDays(-8), "p", "m", "q", "a"}).value());
    const QString path = d.filePath("stuck.json");
#ifdef Q_OS_WIN
    const QString locked = path;  // the read-only attribute stops DeleteFile
#else
    if (::geteuid() == 0) QSKIP("root may delete from a read-only folder");
    const QString locked = d.path();  // a read-only folder stops unlink
#endif
    const auto before = QFile::permissions(locked);
    QVERIFY(QFile::setPermissions(locked, QFileDevice::ReadOwner | QFileDevice::ReadUser | QFileDevice::ExeOwner | QFileDevice::ExeUser));
    const TranscriptExpiry r = store.expire(kNow);
    QVERIFY(QFile::setPermissions(locked, before));
    QCOMPARE(r.failed, QStringList{"stuck.json"});
    QCOMPARE(r.entriesRemoved, 0);  // not counted: it is still there
    QCOMPARE(r.filesDeleted, 0);
    QVERIFY(QFile::exists(path));
    QVERIFY2(r.text().contains("Could not be read, deleted or shortened: stuck.json."), qPrintable(r.text()));
    QCOMPARE(store.expire(kNow).filesDeleted, 1);  // once it can be deleted, it goes
}

void TestPrivacyPayload::noTelemetrySurface() {
    // FR-008: network client code exists only in the guarded provider transport (src/qt/llm.cpp).
    const QDir src(QStringLiteral(MG_FIXTURE_DIR "/../../src"));
    QVERIFY2(src.exists(), qPrintable(src.absolutePath()));
    const QStringList needles = {"QNetworkAccessManager", "QTcpSocket", "QUdpSocket", "QSslSocket", "QWebSocket", "QNetworkRequest",
                                 "WinHttpOpen", "InternetOpen", "URLDownloadToFile", "WSAStartup", "curl_easy"};
    QStringList offenders;
    QDirIterator it(src.absolutePath(), {"*.cpp", "*.h"}, QDir::Files, QDirIterator::Subdirectories);
    int scanned = 0;
    while (it.hasNext()) {
        const QString path = it.next();
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QString text = QString::fromUtf8(f.readAll());
        ++scanned;
        for (const auto& n : needles)
            if (text.contains(n) && !path.endsWith("src/qt/llm.cpp")) offenders << src.relativeFilePath(path) + ": " + n;
    }
    QVERIFY(scanned > 50);
    QVERIFY2(offenders.isEmpty(), qPrintable(offenders.join("; ")));
}

MG_QTEST_GUILESS_MAIN(test_privacy_payload, TestPrivacyPayload)
#include "test_privacy_payload.moc"
