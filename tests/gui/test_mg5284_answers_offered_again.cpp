// MG-5284: a stored paid answer of an AI verb on the Claude API is offered again until the person uses or discards it. At the
// opening a brought-back answer is only checked and shown; a whole Create or Section edit answer is then applied with one press of
// Apply, with no send. Offscreen, a scripted stand-in only: no network, no real model.
// A stop of the program is played by the transport's own send with no panel to take the answer: the record and the answer file on
// disk are then as after a kill once the answer was stored, because every line and the file are written before send() returns.
#include "mg_test_main.h"
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#ifdef _WIN32
#include <share.h>
#endif
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "ai_answer_box.h"
#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "ai_verb_transport.h"
#include "api_verb_transport.h"
#include "document.h"
#include "mainwindow.h"
#include "simple_compose_page.h"
#include "studio_shell.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;
namespace v = mg::ai::verbs;
namespace ar = mg::ai::apiroute;
namespace cp = mg::ws::chartproj;

namespace {
std::string fixture(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t i = 0; (i = s.find(from, i)) != std::string::npos; i += to.size()) s.replace(i, from.size(), to);
    return s;
}
std::string readFile(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
void writeFile(const std::filesystem::path& p, const std::string& text) { std::ofstream(p, std::ios::binary | std::ios::trunc) << text; }
std::filesystem::path pathOf(const QString& p) { return std::filesystem::path(p.toStdWString()); }

// The scripted provider reported as a real one, so that its answers count as paid. Nothing real is called.
class Paid : public ai::ScriptedModelProvider {
public:
    using ai::ScriptedModelProvider::ScriptedModelProvider;
    bool isMock() const override { return false; }
};
std::shared_ptr<Paid> paid(std::vector<std::string> texts) {
    std::vector<ai::StructuredResponse> script;
    for (std::string& t : texts) {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = std::move(t);
        r.stopReason = ai::StopReason::EndTurn;
        r.requestId = "req-stand-in";
        r.usage.reported = true;
        r.usage.inputTokens = 1000;
        r.usage.outputTokens = 2000;
        script.push_back(std::move(r));
    }
    return std::make_shared<Paid>("api-stand-in", ai::localCompatibleCapabilities(false), std::move(script));
}

std::shared_ptr<ar::ApiVerbRoute> route(std::shared_ptr<ai::ModelProvider> p, const QString& folder, const std::string& model = "claude-test-model") {
    ar::Options o;
    o.model = model;
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = pathOf(folder);
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    return ar::ApiVerbRoute::create(std::move(p), std::move(o)).value();
}
std::shared_ptr<ApiRouteVerbTransport> apiTransport(std::shared_ptr<ai::ModelProvider> p, const QString& folder,
                                                    const std::string& model = "claude-test-model") {
    return std::make_shared<ApiRouteVerbTransport>(route(std::move(p), folder, model), [](const ar::Preview&, const QString&) { return true; });
}

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    explicit Song(bool withChart = true) {
        svc.emplace(ws::WorkspaceService::create(store, "answers-offered-again").take());
        if (!withChart) return;
        ws::Actor person = ws::Actor::user();
        person.fileImport = true;
        (void)cp::importChart(*svc, "main", fixture("industrial-small.mgchart"), chart::Dialect::Industrial, "claude-test", person);
    }
    std::string id() const { return svc->info().id.str(); }
    Composition score() { return svc->snapshot("main").value().envelope.score; }
    std::string token() { return svc->snapshot("main").value().token.str(); }
    std::string hash() { return edit::canonicalEventHash(score()); }
    Tick bar(int b) { return score().timeMap.barToTick(b - 1); }
};

v::VerbScope drums(Song& s) {
    v::VerbScope sc;
    sc.occurrenceId = "s2";
    sc.lanes = {"KICK", "SNARE", "HATS"};
    sc.begin = s.bar(5);
    sc.end = s.bar(9);
    return sc;
}
const std::string kEditSentence = "make the drums half-time here";
const std::string kCreateSentence = "an industrial metal song at 140 BPM with a half-time bridge";
const std::string kGlobalSentence = "raise the chorus bass by a whole step";

// The request a panel makes for these inputs (the same inputs give the same bytes).
v::VerbRequest requestFor(Song& s, v::Verb verb, const Composition& base) {
    auto head = s.svc->snapshot("main").value();
    v::VerbInput in;
    in.privateMarks = [] { return mg::PrivateMarks{}; };
    in.verb = verb;
    in.sentence = verb == v::Verb::Create ? kCreateSentence : verb == v::Verb::GlobalChange ? kGlobalSentence : kEditSentence;
    if (verb != v::Verb::Create) {
        in.baseRevision = head.revision.id.str();
        in.baseToken = head.token.str();
        in.song = &base;
        if (verb == v::Verb::GlobalChange) in.scope.permittedFields = {v::Field::Pitch};
        else in.scope = drums(s);
    }
    v::VerbRequest req = *v::buildVerbRequest(in).value().request;
    req.branch = head.branch.id.str();
    return req;
}
// A Section edit reply with its echoed blocks filled for that request.
std::string sectionReply(const v::VerbRequest& r, const Composition& base, const std::string& name = "section_valid.txt") {
    const auto fill = [&](const std::string& removed) {
        std::string ctx = "BEGIN CONTEXT BEFORE\n";
        for (const auto& l : r.contextBefore) ctx += l + "\n";
        ctx += "END CONTEXT\nBEGIN CONTEXT AFTER\n";
        for (const auto& l : r.contextAfter) ctx += l + "\n";
        ctx += "END CONTEXT";
        std::string t = replaceAll(fixture("replies/" + name), "{{CONTEXT}}", ctx);
        t = replaceAll(t, "{{PLACEMENT}}", r.placements.front().substr(0, r.placements.front().find(' ')));
        return replaceAll(t, "{{REMOVED}}", removed);
    };
    auto probe = v::checkVerbReply(r, &base, fill("none"));
    std::string removed = "none";
    if (probe.ok() && !probe.value().removedEvents.empty()) {
        removed.clear();
        for (const auto& e : probe.value().removedEvents) removed += (removed.empty() ? "" : " ") + e;
    }
    return fill(removed);
}

// The answer arrives through the transport's own send and the studio stops before any panel has it. Returns the call record id.
std::string sendThenStop(Song& s, const QString& api, const v::VerbRequest& req, const std::string& reply, std::shared_ptr<Paid>* provider = nullptr) {
    auto p = paid({reply});
    if (provider) *provider = p;
    auto t = apiTransport(p, api);
    t->setProject(s.id());
    t->setSongStored(true);
    const VerbSendResult r = t->send(req);
    return r.ok && r.replyFileComplete ? r.callRecordId : std::string();
}

std::filesystem::path recordDir(const QString& api, Song& s) { return pathOf(api) / "projects" / ar::projectKey(s.id()); }
std::vector<std::string> namesIn(const std::filesystem::path& dir) {
    std::vector<std::string> out;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) out.push_back(it->path().filename().string());
    std::sort(out.begin(), out.end());
    return out;
}
bool anyTaken(const std::filesystem::path& replies) {
    for (const std::string& n : namesIn(replies))
        if (n.find(".taken.txt") != std::string::npos) return true;
    return false;
}
std::vector<orch::FlowCandidate> candidates(Song& s) {
    auto f = orch::CandidateFlow::open(*s.svc, "main");
    return f.ok() ? f.value().list() : std::vector<orch::FlowCandidate>{};
}
// The opening line of a call, as it stands in the record.
std::string openLineOf(const QString& api, Song& s, const std::string& call) {
    std::istringstream in(readFile(recordDir(api, s) / "calls.jsonl"));
    for (std::string line; std::getline(in, line);) {
        const auto j = Json::parse(line);
        if (j.ok() && j.value()["event"].asString() == "open" && j.value()["id"].asString() == call) return line;
    }
    return {};
}
void replaceInRecord(const QString& api, Song& s, const std::string& from, const std::string& to) {
    const auto file = recordDir(api, s) / "calls.jsonl";
    writeFile(file, replaceAll(readFile(file), from, to));
}

// T019: what the panel's store leaves when the program stops right after it (N5). An edit: its candidate, naming the call and the
// request's sha256 as the panel names them. Returns the candidate id, empty when it couldn't be kept.
std::string keepAsPanel(Song& s, const v::VerbRequest& req, const Composition& base, const std::string& reply, const std::string& call,
                        const std::string& requestSha256) {
    auto flow = orch::CandidateFlow::open(*s.svc, "main");
    auto c = v::checkVerbReply(req, &base, reply);
    if (!flow.ok() || !c.ok() || !c.value().canApply()) return {};
    edit::CandidateDetails d;
    d.tool = std::string("ai.verb.") + v::verbName(req.verb);
    d.parameters["provider"] = "Claude API";
    d.parameters["call_record"] = call;
    d.parameters["request_sha256"] = requestSha256;
    d.parameters["base_revision"] = req.baseRevision;
    auto kept = flow.value().keep(c.value().proposal(req, base), d, orch::CandidateSource::AiVerb, kEditSentence);
    return kept.ok() ? kept.value() : std::string();
}
// A Create: the version that holds the answer's chart, as Apply writes it.
bool applyAsPanel(Song& s, const v::VerbRequest& req, const std::string& reply) {
    auto c = v::checkVerbReply(req, nullptr, reply);
    if (!c.ok() || !c.value().canApply()) return false;
    const ws::ProviderRef model{"ai_verb.create", "claude-test-model"};
    return cp::importChart(*s.svc, "main", c.value().resultChart, c.value().dialect, "claude-code", ws::Actor::user(), {}, model).ok();
}
// The take as a stop between the take and the store leaves it: taken under this studio's mark, and the program gone. -1: not taken.
std::int64_t takeAsAStop(const QString& api, Song& s, const std::string& answer = "api-call-1") {
    std::int64_t at = -1;
    return ar::takeAnswer(pathOf(api), ar::projectKey(s.id()), answer, &at) == ar::TakeResult::Taken ? at : -1;
}
// The kept lines (`answer` lines with a way) of one call, in the record's order.
std::vector<std::string> waysOf(const QString& api, Song& s, const std::string& call) {
    std::vector<std::string> out;
    std::istringstream in(readFile(recordDir(api, s) / "calls.jsonl"));
    for (std::string line; std::getline(in, line);) {
        const auto j = Json::parse(line);
        if (j.ok() && j.value()["event"].asString() == "answer" && j.value()["id"].asString() == call && j.value()["way"].isString())
            out.push_back(j.value()["way"].asString());
    }
    return out;
}
// A change of the person's own after the answer: another version on main. The tempo changes, since the workspace refuses a change
// that alters nothing (ws.service.noop), as the same chart imported again would be.
bool personEdits(Song& s) {
    ws::Actor person = ws::Actor::user();
    person.fileImport = true;
    const std::string edited = replaceAll(fixture("industrial-small.mgchart"), "TEMPO 120", "TEMPO 126");
    return cp::importChart(*s.svc, "main", edited, chart::Dialect::Industrial, "claude-test", person).ok();
}
const char* const kInSongAlready = "This answer is in the song already. Nothing was changed.";

// A new opening of the song: claims released, a panel with a transport on the same folder (the offer runs when it is set).
std::unique_ptr<AiVerbPanel> reopen(Song& s, const QString& api, std::shared_ptr<Paid> provider, const std::string& model = "claude-test-model",
                                    const std::string& branch = "main") {
    releaseKeptAnswerClaims();
    auto panel = std::make_unique<AiVerbPanel>(*s.svc, branch);
    panel->setTransport(apiTransport(std::move(provider), api, model));
    return panel;
}
// T023: the studio window and the New song window, with the Claude API route installed as the studio's connection.
MainWindow::Options windowOptions(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
struct Installed {  // the connection the New song window finds when it is made; its provider must never be called at an opening
    std::shared_ptr<Paid> p = paid({});
    explicit Installed(const QString& api) {
        installApiVerbTransport([] { return true; }, [q = p, api] { return route(q, api); }, [] {});
    }
    ~Installed() { installApiVerbTransport([] { return false; }, []() -> std::shared_ptr<ar::ApiVerbRoute> { return nullptr; }, [] {}); }
};
// A Create sent from a panel through the route (a stand-in answers it).
bool askCreate(AiVerbPanel& panel, const std::string& reply, const QString& api) {
    panel.setTransport(apiTransport(paid({reply}), api));
    panel.setVerb(v::Verb::Create);
    panel.setSentence(QString::fromStdString(kCreateSentence));
    return panel.prepare() && panel.confirmSend() && QTest::qWaitFor([&] { return !panel.busy(); }, 10000);
}
// The record key of a stored answer file (`<api>/projects/<key>/replies/<name>`).
std::string keyOfFile(const QString& file) { return pathOf(file).parent_path().parent_path().filename().string(); }
std::filesystem::path repliesOf(const QString& api, const std::string& key) { return pathOf(api) / "projects" / key / "replies"; }
// A new song's answer that nobody used: a New song window got it and was closed without applying it.
std::string newSongAnswerLeft(QTemporaryDir& d, const QString& api, const std::string& reply = fixture("replies/create_valid.txt")) {
    MainWindow w(windowOptions(d));
    AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
    if (!askCreate(*win.panel(), reply, api)) return {};
    const std::string key = keyOfFile(win.panel()->answerBox()->routeFile());
    win.reject();
    w.close();
    return key;
}
const char* const kNewSongBack = "An earlier answer from the Claude API for a new song you didn't save is back.";
// T026: a question to the song, as the panel makes it.
v::VerbRequest askFor(Song& s, const Composition& base) {
    auto head = s.svc->snapshot("main").value();
    v::VerbInput in;
    in.privateMarks = [] { return mg::PrivateMarks{}; };
    in.verb = v::Verb::Ask;
    in.sentence = "which key is the song in";  // the fixture has two choruses: "the chorus" would be asked about first
    in.song = &base;
    in.baseRevision = head.revision.id.str();
    in.baseToken = head.token.str();
    auto built = v::buildVerbRequest(in);
    v::VerbRequest req = built.ok() && built.value().request ? *built.value().request : v::VerbRequest{};
    req.branch = head.branch.id.str();
    return req;
}
// A stand-in that lets a step run while the request is on its way (the person's Cancel, F4).
class PaidWithStep : public Paid {
public:
    using Paid::Paid;
    std::function<void()> during;
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredResponse r = Paid::send(req);  // the answer has come; a scripted provider answers nothing once cancelled
        if (during) during();
        return r;
    }
};
QPushButton* putAsideButton(AiVerbPanel& panel) { return panel.answerBox()->findChild<QPushButton*>(QStringLiteral("aiAnswerPutAside")); }
const char* const kPutAside = "The answer was put aside and won't be offered again. It stays as plain text in ";
// Reader's finding 1: the studio as the person meets it, with the simple page's Create.
MainWindow::Options studioOptions(QTemporaryDir& d) {
    MainWindow::Options o = windowOptions(d);
    o.extensionDir = d.filePath("extensions");
    o.workspaceRecoveryPrompt = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
bool createOnSimplePage(MainWindow& w, const QString& sentence) {
    w.studioShell()->composePage()->promptEdit()->setPlainText(sentence);
    return w.studioShell()->composePage()->create();
}
std::vector<std::string> waysOfKey(const QString& api, const std::string& key, const std::string& call) {
    std::vector<std::string> out;
    std::istringstream in(readFile(pathOf(api) / "projects" / key / "calls.jsonl"));
    for (std::string line; std::getline(in, line);) {
        const auto j = Json::parse(line);
        if (j.ok() && j.value()["event"].asString() == "answer" && j.value()["id"].asString() == call && j.value()["way"].isString())
            out.push_back(j.value()["way"].asString());
    }
    return out;
}
const QString kOtherSentence = QStringLiteral("a slow industrial song with a long quiet intro");
// Reader's findings 2 and 3: a song folder of the person's that holds damage, an older song, and the words of rows 20a and 20b.
QString songFileOf(const QString& song) { return QDir(song).filePath(QStringLiteral("workspace.sqlite")); }
bool plantOlderSong(const QString& song) {  // the committed cross-version archive (file version 10), as MG-4049's test does
    QTemporaryDir unpack;
    auto a = ws::inspectArchive(MG_FIXTURE_DIR "/r6/archive/v1-main-01.mgarchive", unpack.filePath("a").toStdString(), ws::sqliteStoreOpener());
    if (!a.ok()) return false;
    return QDir().mkpath(song) && QFile::copy(QString::fromStdString(a->backupDirectory) + "/backup.sqlite", songFileOf(song)) &&
           QFile::setPermissions(songFileOf(song), QFile::ReadOwner | QFile::WriteOwner);
}
QString row20a(const QString& folder) {  // with the reader's advice for an older or newer song (words-5284.md, for the owner's yes)
    return QStringLiteral("This answer may already be in a song that the studio can't read right now (%1), so it can't be applied. You can show, copy, "
                          "save or delete it. Nothing was changed. Close other programs that may be using the song, or connect its drive, and open "
                          "this window again. If the song was made by an older or newer MidiGenesis, open it once in the studio.")
        .arg(QDir::toNativeSeparators(folder));
}
QString row20b(const QString& folder) {
    return QStringLiteral("This answer may already be in a song, but the studio can't read your songs folder right now (%1), so it can't be applied.")
        .arg(QDir::toNativeSeparators(folder));
}
const char* const kGhostSong = "ws_5284_not_found";
}  // namespace

class TestMg5284AnswersOfferedAgain : public QObject {
    Q_OBJECT
private slots:
    // FR-003, S1: the opening only checks and shows; the song, its candidates and the answer file stay byte for byte; nothing is
    // taken; the same in a read-only window, where Apply is off with the reason.
    void openingWritesNothing() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        const std::string call = sendThenStop(s, api, req, sectionReply(req, base));
        QCOMPARE(call, std::string("api-call-1"));
        const auto replies = recordDir(api, s) / "replies";
        const std::string token = s.token(), answer = readFile(replies / "api-call-1.txt"), record = readFile(recordDir(api, s) / "calls.jsonl");
        const auto files = namesIn(replies);
        const std::size_t kept = candidates(s).size();
        for (const bool readOnly : {false, true}) {
            s.store.setReadOnly(readOnly);
            auto q = paid({});
            auto panel = reopen(s, api, q);
            QVERIFY2(panel->answerBox()->hasAnswer(), qPrintable(panel->statusText()));
            QCOMPARE(panel->answerBox()->bytes(), answer);
            QCOMPARE(s.token(), token);
            QCOMPARE(candidates(s).size(), kept);
            QCOMPARE(namesIn(replies), files);
            QVERIFY(!anyTaken(replies));
            QCOMPARE(readFile(replies / "api-call-1.txt"), answer);
            QCOMPARE(readFile(recordDir(api, s) / "calls.jsonl"), record);
            QCOMPARE(q->calls(), 0);
            if (readOnly) {
                QVERIFY(!panel->preview()->applyEnabled());
                QVERIFY2(panel->statusText().contains(QStringLiteral("This song is open read-only, so the answer can't be applied here.")),
                         qPrintable(panel->statusText()));
                QVERIFY(!panel->applyResult());
                QCOMPARE(s.token(), token);
            } else {
                QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
            }
            panel.reset();  // closed without Apply: still nothing written
            QCOMPARE(namesIn(replies), files);
            QCOMPARE(readFile(recordDir(api, s) / "calls.jsonl"), record);
        }
        s.store.setReadOnly(false);
    }

    // FR-003, SC-003: a brought-back whole Create answer gets the preview and Apply as a fresh one: one press of Apply makes the song;
    // the stand-in counts one send in all.
    void createBroughtBackApplied() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s(false);
        std::shared_ptr<Paid> first;
        const std::string call = sendThenStop(s, api, requestFor(s, v::Verb::Create, Composition{}), fixture("replies/create_valid.txt"), &first);
        QCOMPARE(call, std::string("api-call-1"));
        const std::string before = s.token();
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY2(panel->statusText().contains(QStringLiteral("An earlier answer from the Claude API (api-call-1) that you didn't use is back. You can review and apply it. Nothing was sent.")),
                 qPrintable(panel->statusText()));
        QVERIFY(panel->applyResult());  // one press
        QVERIFY(s.token() != before);
        QVERIFY(!s.score().tracks.empty());
        QVERIFY(!panel->outcomes().empty() && panel->outcomes().back().kind == "applied");
        QCOMPARE(first->calls() + q->calls(), 1);
    }

    // "Prepare again" (reader's last look, section 5): a brought-back Create whose song changed after the opening is refused with
    // words that don't send the person to pay again; the answer stays, unused, and the next opening offers it again.
    void createBroughtBackStaleNoPrepareAgain() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s(false);
        QCOMPARE(sendThenStop(s, api, requestFor(s, v::Verb::Create, Composition{}), fixture("replies/create_valid.txt")), std::string("api-call-1"));
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY(personEdits(s));
        QVERIFY(!panel->applyResult());
        QVERIFY2(panel->statusText().contains(QStringLiteral("The song changed after the preview, so nothing was written. Open the song again to get this answer back.")) &&
                     !panel->statusText().contains(QStringLiteral("prepare again")),
                 qPrintable(panel->statusText()));
        const auto replies = recordDir(api, s) / "replies";
        QVERIFY(std::filesystem::exists(replies / "api-call-1.txt") && !anyTaken(replies));
        QVERIFY(reopen(s, api, q)->answerBox()->hasAnswer());
        QCOMPARE(q->calls(), 0);
    }

    // The same in the New song window (reader, after the three conditions, point 5): there is no song to open again, so the words
    // name the window; the answer stays, unused, and the next opening offers it again.
    void createBroughtBackStaleNewSongWindow() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s(false);
        QCOMPARE(sendThenStop(s, api, requestFor(s, v::Verb::Create, Composition{}), fixture("replies/create_valid.txt")), std::string("api-call-1"));
        auto q = paid({});
        auto panel = reopen(s, api, q);
        panel->setSongInMemory(true);  // as the New song window's panel
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY(personEdits(s));
        QVERIFY(!panel->applyResult());
        QVERIFY2(panel->statusText().contains(QStringLiteral("The song changed after the preview, so nothing was written. Open this window again to get this answer back.")) &&
                     !panel->statusText().contains(QStringLiteral("Open the song again")) && !panel->statusText().contains(QStringLiteral("prepare again")),
                 qPrintable(panel->statusText()));
        const auto replies = recordDir(api, s) / "replies";
        QVERIFY(std::filesystem::exists(replies / "api-call-1.txt") && !anyTaken(replies));
        QVERIFY(reopen(s, api, q)->answerBox()->hasAnswer());
        QCOMPARE(q->calls(), 0);
    }

    // A brought-back Section edit is applied to the same occurrence, lanes and ticks, under the same locks, as the same answer that
    // came now (a twin song applies it fresh).
    void editBroughtBackApplied() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s, twin;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        const std::string reply = sectionReply(req, base);
        QCOMPARE(sendThenStop(s, api, req, reply), std::string("api-call-1"));
        {  // the twin: the same answer, fresh
            AiVerbPanel fresh(*twin.svc, "main");
            ai::StructuredResponse r;
            r.ok = true;
            r.text = reply;
            r.stopReason = ai::StopReason::EndTurn;
            auto p = std::make_shared<ai::ScriptedModelProvider>("verbs-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
            fresh.setTransport(std::make_shared<ModelProviderVerbTransport>(p, QStringLiteral("Mock"), 1024));
            fresh.setVerb(v::Verb::SectionEdit);
            fresh.setSelection(drums(twin));
            fresh.setSentence(QString::fromStdString(kEditSentence));
            QVERIFY(fresh.prepare() && fresh.confirmSend());
            QTRY_VERIFY_WITH_TIMEOUT(!fresh.busy() && fresh.preview()->applyEnabled(), 10000);
            QVERIFY(fresh.applyResult());
        }
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY(panel->applyResult());
        QCOMPARE(s.hash(), twin.hash());
        const auto kept = candidates(s);
        QCOMPARE(kept.size(), std::size_t(1));
        QCOMPARE(kept[0].record.scope.begin, drums(s).begin);
        QCOMPARE(kept[0].record.scope.end, drums(s).end);
        QCOMPARE(q->calls(), 0);
    }

    // The song changed since the answer's base revision: said at the opening beside the answer, Apply off, nothing written, the answer
    // still there and unused.
    void editBroughtBackStale() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        {  // the person changes the song afterwards
            auto b = ws::DocumentBridge::attach(*s.svc);
            QVERIFY(b.ok());
            Composition c = b.value().score();
            c.tracks.front().notes.front().velocity = c.tracks.front().notes.front().velocity == 90 ? 91 : 90;
            QVERIFY(b.value().edit(c, "a change by hand").ok());
        }
        const std::string token = s.token();
        auto panel = reopen(s, api, paid({}));
        QVERIFY(panel->answerBox()->hasAnswer());
        QVERIFY(!panel->preview()->applyEnabled());
        QVERIFY2(panel->statusText().contains(QStringLiteral("The song changed since this answer, so it can't be applied. You can show, copy, save or delete it.")),
                 qPrintable(panel->statusText()));
        QVERIFY(!panel->applyResult());
        QCOMPARE(s.token(), token);
        QVERIFY(std::filesystem::exists(recordDir(api, s) / "replies" / "api-call-1.txt"));
        QVERIFY(!anyTaken(recordDir(api, s) / "replies"));
    }

    // Made on another branch, or on a branch the song no longer has: said at the opening, Apply off.
    void wrongBranch() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        QVERIFY(s.svc->createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        {
            auto panel = reopen(s, api, paid({}), "claude-test-model", "draft-1");
            QVERIFY(panel->answerBox()->hasAnswer());
            QVERIFY(!panel->preview()->applyEnabled());
            QVERIFY2(panel->statusText().contains(QStringLiteral("This answer was made for another branch of the song (main), so it can't be applied here.")),
                     qPrintable(panel->statusText()));
        }
        Song other;  // a branch id that this song doesn't have
        const std::string gone = other.svc->snapshot("main").value().branch.id.str();
        replaceInRecord(api, s, "\"branch\":\"" + req.branch + "\"", "\"branch\":\"" + gone + "\"");
        QVERIFY(openLineOf(api, s, "api-call-1").find(gone) != std::string::npos);
        auto panel = reopen(s, api, paid({}));
        QVERIFY(panel->answerBox()->hasAnswer());
        QVERIFY(!panel->preview()->applyEnabled());
        QVERIFY2(panel->statusText().contains(QStringLiteral("This answer was made for a branch that this song no longer has, so it can't be applied.")),
                 qPrintable(panel->statusText()));
    }

    // The candidate names the model on the request's opening line, not the one connected now; "not recorded" when that can't be read.
    void modelNamedFromRecord() {
        for (const bool recorded : {true, false}) {
            QTemporaryDir d;
            const QString api = d.filePath("claude-api");
            Song s;
            const Composition base = s.score();
            const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
            QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
            if (!recorded) replaceInRecord(api, s, "\"model\":\"claude-test-model\",", "");
            auto panel = reopen(s, api, paid({}), "claude-other-model");
            QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
            QVERIFY(panel->applyResult());
            const auto kept = candidates(s);
            QCOMPARE(kept.size(), std::size_t(1));
            const auto& p = kept[0].record.details.parameters;
            QVERIFY(p.count("model_served") == 1);
            QCOMPARE(p.at("model_served"), std::string(recorded ? "claude-test-model" : "not recorded"));
            for (const auto& [name, value] : p) QVERIFY2(value.find("claude-other-model") == std::string::npos, name.c_str());
        }
    }

    // N7: the candidate's label is "Answer <call> brought back", never the sentence now in the box; it names the opening line's call and
    // request sha256, never the rebuilt request's.
    void labelNotTheBoxText() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        const auto open = Json::parse(openLineOf(api, s, "api-call-1"));
        QVERIFY(open.ok());
        const std::string sha = open.value()["request_sha256"].asString();
        QCOMPARE(sha, sha256Hex(req.text));
        auto panel = reopen(s, api, paid({}));
        panel->setSentence(QStringLiteral("something else entirely, typed after the opening"));
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY(panel->applyResult());
        const auto kept = candidates(s);
        QCOMPARE(kept.size(), std::size_t(1));
        QCOMPARE(kept[0].note, std::string("Answer api-call-1 brought back"));
        QCOMPARE(kept[0].record.details.parameters.at("call_record"), std::string("api-call-1"));
        QCOMPARE(kept[0].record.details.parameters.at("request_sha256"), sha);
        for (const auto& [name, value] : kept[0].record.details.parameters) QVERIFY2(value.find("something else") == std::string::npos, name.c_str());
    }

    // FR-004: an answer whose opening line has no facts (an older studio) can be shown, copied, saved or deleted; the reason is in the
    // status line; Apply stays off.
    void factsUnknownNotApplicable() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s(false);
        {
            auto r = route(paid({fixture("replies/create_valid.txt")}), api);
            QVERIFY(r->grantConsent(s.id()).ok());
            const auto o = r->send(s.id(), requestFor(s, v::Verb::Create, Composition{}).text, ai::SongContent::noSong());  // no facts
            QVERIFY(o.ok && o.answerStored);
        }
        QVERIFY(openLineOf(api, s, "api-call-1").find("\"verb\"") == std::string::npos);
        const std::string before = s.token();
        auto panel = reopen(s, api, paid({}));
        QVERIFY(panel->answerBox()->hasAnswer());
        QVERIFY(!panel->preview()->applyEnabled());
        QVERIFY2(panel->statusText().contains(QStringLiteral("The studio didn't record what it was asked for, so it can't be applied. You can show, copy, save or delete it.")),
                 qPrintable(panel->statusText()));
        QVERIFY(!panel->applyResult());
        QCOMPARE(s.token(), before);
    }

    // FR-007: an answer the check refuses is shown with the reason only when no usable answer waits; a usable older one comes first.
    void refusedByCheckBehindUsable() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s(false);
        const v::VerbRequest req = requestFor(s, v::Verb::Create, Composition{});
        QCOMPARE(sendThenStop(s, api, req, fixture("replies/create_valid.txt")), std::string("api-call-1"));
        QCOMPARE(sendThenStop(s, api, req, fixture("replies/create_unreadable.txt")), std::string("api-call-2"));  // newer, refused
        {
            auto panel = reopen(s, api, paid({}));
            QCOMPARE(panel->answerBox()->bytes(), fixture("replies/create_valid.txt"));
            QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        }
        std::error_code ec;  // the usable one is gone (deleted by the person): the refused one is shown, with the reason
        std::filesystem::remove(recordDir(api, s) / "replies" / "api-call-1.txt", ec);
        QVERIFY(!ec);
        auto panel = reopen(s, api, paid({}));
        QCOMPARE(panel->answerBox()->bytes(), fixture("replies/create_unreadable.txt"));
        QVERIFY(!panel->preview()->applyEnabled());
        QVERIFY2(panel->statusText().contains(QStringLiteral("An earlier answer from the Claude API (api-call-2) is back, but it can't be applied: ")),
                 qPrintable(panel->statusText()));
        QVERIFY(!panel->statusText().contains(QStringLiteral("ai.verb.")));  // a plain reason, never a code
    }

    // T019 (FR-001, FR-002, N2, N5): the program stopped after the take and before the store, for each verb that writes. The next
    // opening of the song gives the file back and offers the answer, ready to apply; nothing is sent.
    void stopBeforeStoreOffered() {
        for (const v::Verb verb : {v::Verb::Create, v::Verb::SectionEdit, v::Verb::GlobalChange}) {
            QTemporaryDir d;
            const QString api = d.filePath("claude-api");
            Song s(verb != v::Verb::Create);
            const Composition base = s.score();
            const v::VerbRequest req = requestFor(s, verb, base);
            const std::string reply = verb == v::Verb::Create ? fixture("replies/create_valid.txt")
                                      : verb == v::Verb::GlobalChange ? fixture("replies/global_pitch.txt") : sectionReply(req, base);
            QCOMPARE(sendThenStop(s, api, req, reply), std::string("api-call-1"));
            const auto replies = recordDir(api, s) / "replies";
            QVERIFY(takeAsAStop(api, s) > 0);
            QVERIFY(anyTaken(replies) && !std::filesystem::exists(replies / "api-call-1.txt"));
            const std::string token = s.token();
            auto q = paid({});
            auto panel = reopen(s, api, q);
            QVERIFY2(!anyTaken(replies) && std::filesystem::exists(replies / "api-call-1.txt"), v::verbName(verb));
            QVERIFY2(panel->answerBox()->hasAnswer() && panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
            QVERIFY2(panel->statusText().contains(QStringLiteral("(api-call-1) that you didn't use is back. You can review and apply it.")),
                     qPrintable(panel->statusText()));
            QCOMPARE(s.token(), token);
            QCOMPARE(q->calls(), 0);
        }
    }

    // T019 (FR-002, N5): the program stopped after the store and before the mark: a Create's version holds the answer's chart. The next
    // opening marks it used and writes `in_song`; nothing is offered; the change is in the song once (no second version).
    void stopAfterStoreHeldOnce() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s(false);
        const v::VerbRequest req = requestFor(s, v::Verb::Create, Composition{});
        const std::string reply = fixture("replies/create_valid.txt");
        QCOMPARE(sendThenStop(s, api, req, reply), std::string("api-call-1"));
        QVERIFY(takeAsAStop(api, s) > 0);
        QVERIFY(applyAsPanel(s, req, reply));
        const std::string token = s.token();
        const auto replies = recordDir(api, s) / "replies";
        auto q = paid({});
        for (int opening = 0; opening < 2; ++opening) {
            auto panel = reopen(s, api, q);
            QVERIFY2(!panel->answerBox()->hasAnswer(), qPrintable(panel->statusText()));
            QVERIFY(std::filesystem::exists(replies / "api-call-1.used.txt") && !anyTaken(replies));
            QCOMPARE(waysOf(api, s, "api-call-1"), std::vector<std::string>{"in_song"});  // once, also after the second opening
            QCOMPARE(s.token(), token);
        }
        QCOMPARE(q->calls(), 0);
    }

    // T019: the same two stops for an edit kept as a candidate (N5: a fresh edit answer is taken before its candidate is stored).
    void keptCandidateBothStops() {
        for (const bool stored : {false, true}) {
            QTemporaryDir d;
            const QString api = d.filePath("claude-api");
            Song s;
            const Composition base = s.score();
            const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
            const std::string reply = sectionReply(req, base);
            QCOMPARE(sendThenStop(s, api, req, reply), std::string("api-call-1"));
            QVERIFY(takeAsAStop(api, s) > 0);
            if (stored) QVERIFY(!keepAsPanel(s, req, base, reply, "api-call-1", req.textSha256).empty());
            const auto replies = recordDir(api, s) / "replies";
            const std::size_t kept = candidates(s).size();
            auto q = paid({});
            auto panel = reopen(s, api, q);
            QVERIFY(!anyTaken(replies));
            if (stored) {
                QVERIFY2(!panel->answerBox()->hasAnswer(), qPrintable(panel->statusText()));
                QVERIFY(std::filesystem::exists(replies / "api-call-1.used.txt"));
                QCOMPARE(waysOf(api, s, "api-call-1"), std::vector<std::string>{"in_song"});
            } else {
                QVERIFY2(panel->answerBox()->hasAnswer() && panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
                QVERIFY(std::filesystem::exists(replies / "api-call-1.txt"));
                QVERIFY(waysOf(api, s, "api-call-1").empty());
            }
            QCOMPARE(candidates(s).size(), kept);  // the opening keeps nothing
            QCOMPARE(q->calls(), 0);
        }
    }

    // T019 (FR-002): Apply stored the Create but the mark failed (the file is still unused), and the person edited the song after it:
    // an earlier version on that branch holds the chart, so it is held, marked used and not offered.
    void markFailedThenEdited() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s(false);
        const v::VerbRequest req = requestFor(s, v::Verb::Create, Composition{});
        const std::string reply = fixture("replies/create_valid.txt");
        QCOMPARE(sendThenStop(s, api, req, reply), std::string("api-call-1"));
        QVERIFY(applyAsPanel(s, req, reply));
        QVERIFY(personEdits(s));
        const auto replies = recordDir(api, s) / "replies";
        QVERIFY(std::filesystem::exists(replies / "api-call-1.txt"));
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(!panel->answerBox()->hasAnswer(), qPrintable(panel->statusText()));
        QVERIFY(std::filesystem::exists(replies / "api-call-1.used.txt"));
        QCOMPARE(waysOf(api, s, "api-call-1"), std::vector<std::string>{"in_song"});
        QCOMPARE(q->calls(), 0);
    }

    // T019 (V2): a call number came again after a lost record: a candidate of the old call with another request sha256 doesn't hold
    // the new answer of that number, which is offered.
    void repeatedCallNumber() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        const std::string reply = sectionReply(req, base);
        QVERIFY(!keepAsPanel(s, req, base, reply, "api-call-1", std::string(64, '0')).empty());  // the old call 1, another request
        QCOMPARE(sendThenStop(s, api, req, reply), std::string("api-call-1"));
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(panel->answerBox()->hasAnswer(), qPrintable(panel->statusText()));
        QVERIFY(std::filesystem::exists(recordDir(api, s) / "replies" / "api-call-1.txt"));
        QVERIFY(waysOf(api, s, "api-call-1").empty());
        QCOMPARE(q->calls(), 0);
    }

    // T019 (FR-002): a candidate the person discarded still holds its answer: not offered again.
    void discardedCandidateHolds() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        const std::string reply = sectionReply(req, base);
        QCOMPARE(sendThenStop(s, api, req, reply), std::string("api-call-1"));
        const std::string id = keepAsPanel(s, req, base, reply, "api-call-1", req.textSha256);
        QVERIFY(!id.empty());
        {
            auto flow = orch::CandidateFlow::open(*s.svc, "main");
            QVERIFY(flow.ok() && flow.value().discard(id).ok());
        }
        QVERIFY(candidates(s).empty());
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(!panel->answerBox()->hasAnswer(), qPrintable(panel->statusText()));
        QVERIFY(std::filesystem::exists(recordDir(api, s) / "replies" / "api-call-1.used.txt"));
        QCOMPARE(q->calls(), 0);
    }

    // T019 (FR-002): applying or keeping again what the song holds is refused with the owner's words; nothing changes. Another window
    // stored it while this one showed it.
    void alreadyHeldRefused() {
        for (const v::Verb verb : {v::Verb::Create, v::Verb::SectionEdit}) {
            QTemporaryDir d;
            const QString api = d.filePath("claude-api");
            Song s(verb != v::Verb::Create);
            const Composition base = s.score();
            const v::VerbRequest req = requestFor(s, verb, base);
            const std::string reply = verb == v::Verb::Create ? fixture("replies/create_valid.txt") : sectionReply(req, base);
            QCOMPARE(sendThenStop(s, api, req, reply), std::string("api-call-1"));
            auto q = paid({});
            auto panel = reopen(s, api, q);
            QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
            if (verb == v::Verb::Create) QVERIFY(applyAsPanel(s, req, reply));  // the other window
            else QVERIFY(!keepAsPanel(s, req, base, reply, "api-call-1", req.textSha256).empty());
            const std::string token = s.token();
            const std::size_t kept = candidates(s).size();
            QVERIFY(!panel->applyResult());
            QVERIFY2(panel->statusText().contains(QString::fromLatin1(kInSongAlready)), qPrintable(panel->statusText()));
            QCOMPARE(s.token(), token);
            QCOMPARE(candidates(s).size(), kept);
            QVERIFY(!anyTaken(recordDir(api, s) / "replies"));
            QCOMPARE(q->calls(), 0);
        }
    }

    // T019, T020 (N2, N5): Apply of a brought-back answer takes it, and the store fails (the song's store refuses writes now): the take
    // is given back at once, so the file is unused again and offered at the next opening; nothing was marked used.
    void storeFailsGivesBack() {
        for (const v::Verb verb : {v::Verb::Create, v::Verb::SectionEdit}) {
            QTemporaryDir d;
            const QString api = d.filePath("claude-api");
            Song s(verb != v::Verb::Create);
            const Composition base = s.score();
            const v::VerbRequest req = requestFor(s, verb, base);
            const std::string reply = verb == v::Verb::Create ? fixture("replies/create_valid.txt") : sectionReply(req, base);
            QCOMPARE(sendThenStop(s, api, req, reply), std::string("api-call-1"));
            auto q = paid({});
            auto panel = reopen(s, api, q);
            QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
            const std::string token = s.token();
            s.store.setReadOnly(true);
            QVERIFY(!panel->applyResult());
            s.store.setReadOnly(false);
            const auto replies = recordDir(api, s) / "replies";
            QVERIFY2(std::filesystem::exists(replies / "api-call-1.txt") && !anyTaken(replies) && !std::filesystem::exists(replies / "api-call-1.used.txt"),
                     v::verbName(verb));
            QCOMPARE(s.token(), token);
            QVERIFY(waysOf(api, s, "api-call-1").empty());
            auto again = reopen(s, api, q);
            QVERIFY2(again->answerBox()->hasAnswer() && again->preview()->applyEnabled(), qPrintable(again->statusText()));
            QCOMPARE(q->calls(), 0);
        }
    }

    // T023 (FR-009, US3): a new song's answer that wasn't used is offered by the next New song window, with the folder in its status
    // line; nothing is sent and nothing renamed by the offer.
    void newSongAnswerOffered() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        const auto replies = repliesOf(api, key);
        QVERIFY(std::filesystem::exists(replies / "api-call-1.txt"));
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        QVERIFY2(win.panel()->answerBox()->hasAnswer(), qPrintable(win.statusText()));
        QCOMPARE(win.panel()->answerBox()->bytes(), readFile(replies / "api-call-1.txt"));
        QVERIFY2(win.statusText().contains(QString::fromLatin1(kNewSongBack)) &&
                     win.statusText().contains(QDir::toNativeSeparators(QString::fromStdWString(replies.wstring()))),
                 qPrintable(win.statusText()));
        QVERIFY(std::filesystem::exists(replies / "api-call-1.txt") && !anyTaken(replies));
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // Row 9 (reader's last look, section 5): answers of two new songs lie in two folders, so the window names the first one's folder
    // and never says that all are in it.
    void newSongSeveralFirstFolderNamed() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        const std::string first = newSongAnswerLeft(d, api), second = newSongAnswerLeft(d, api);
        QVERIFY(!first.empty() && !second.empty() && first != second);
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        QVERIFY2(win.panel()->answerBox()->hasAnswer(), qPrintable(win.statusText()));
        QVERIFY2(win.statusText().contains(QStringLiteral("2 earlier answers from the Claude API for new songs you didn't save weren't used. One is shown. "
                                                          "The first is in ")) &&
                     !win.statusText().contains(QStringLiteral("all are in")),
                 qPrintable(win.statusText()));
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // Row 22 (reader's text): a new song's answers whose record of requests is missing are counted, in words that don't say they are
    // all of new songs.
    void newSongRecordMissingCounted() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        QVERIFY(std::filesystem::remove(pathOf(api) / "projects" / key / "calls.jsonl"));
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        QVERIFY(!win.panel()->answerBox()->hasAnswer());
        QVERIFY2(win.statusText().contains(QStringLiteral("1 earlier answers from the Claude API can't be offered here, because their record of requests is "
                                                          "missing or damaged. They are in ")),
                 qPrintable(win.statusText()));
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // T023 (FR-009): applied and stored: the `song-stored` mark is complete and names the stored song; no New song window offers it.
    void newSongStoredNotOffered() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        std::string key, songId;
        {
            MainWindow w(windowOptions(d));
            AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
            QVERIFY(askCreate(*win.panel(), fixture("replies/create_valid.txt"), api));
            key = keyOfFile(win.panel()->answerBox()->routeFile());
            QVERIFY2(win.panel()->applyResult(), qPrintable(win.panel()->statusText()));
            QVERIFY2(w.document()->workspaceService(), qPrintable(win.statusText()));
            songId = w.document()->workspaceService()->info().id.str();
            w.close();
        }
        const std::string mark = readFile(pathOf(api) / "projects" / key / "song-stored");
        QVERIFY2(mark.find(songId) != std::string::npos && mark.find("being stored") == std::string::npos, mark.c_str());
        QVERIFY(std::filesystem::exists(repliesOf(api, key) / "api-call-1.used.txt"));
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        QVERIFY2(!win.panel()->answerBox()->hasAnswer() && !win.statusText().contains(QString::fromLatin1(kNewSongBack)), qPrintable(win.statusText()));
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // T023 (FR-009): the song was stored without applying this answer (a later Create of the same window went into it): the New song
    // window doesn't offer it any more; the stored song finds it through the mark and offers it when it opens.
    void newSongStoredUnappliedOfferedInSong() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        std::string key;
        QString songFolder;
        {
            MainWindow w(windowOptions(d));
            AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
            QVERIFY(askCreate(*win.panel(), fixture("replies/create_valid.txt"), api));  // api-call-1: not applied
            key = keyOfFile(win.panel()->answerBox()->routeFile());
            QVERIFY(askCreate(*win.panel(), replaceAll(fixture("replies/create_valid.txt"), "TEMPO 140", "TEMPO 141"), api));  // api-call-2, another chart: applied, stored
            QVERIFY2(win.panel()->applyResult(), qPrintable(win.panel()->statusText()));
            songFolder = win.savedFolder();
            QVERIFY(!songFolder.isEmpty());
            w.close();
        }
        QVERIFY(std::filesystem::exists(repliesOf(api, key) / "api-call-1.txt"));
        const Installed studio(api);
        {
            MainWindow w(windowOptions(d));
            AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
            QVERIFY2(!win.panel()->answerBox()->hasAnswer(), qPrintable(win.statusText()));
            win.reject();
            w.close();
        }
        MainWindow w(windowOptions(d));
        QVERIFY(w.openSongWorkspace(songFolder, QStringLiteral("Song")).ok());
        AiVerbPanel panel(*w.document()->workspaceService(), "main", &w);
        QVERIFY2(panel.answerBox()->hasAnswer() && panel.answerBox()->bytes() == readFile(repliesOf(api, key) / "api-call-1.txt"), qPrintable(panel.statusText()));
        QCOMPARE(studio.p->calls(), 0);
        w.close();
    }

    // T023 (N4): the program stopped between the song's folder and the mark's second step: the mark says "being stored in <id>". The
    // next start finds that song with the answer's chart in the songs folder, completes the mark and doesn't offer the answer again.
    void stopBetweenFolderAndMark() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api"), songs = d.filePath("songs");
        const std::string reply = fixture("replies/create_valid.txt");
        const std::string key = newSongAnswerLeft(d, api, reply);
        QVERIFY(!key.empty());
        std::string songId;
        {  // the song as the window stores it, holding the answer's chart
            MainWindow w(windowOptions(d));
            auto c = v::checkVerbReply(requestFor(*std::make_unique<Song>(false), v::Verb::Create, Composition{}), nullptr, reply);
            QVERIFY(c.ok() && c.value().canApply());
            auto stored = AiNewSongWindow::storeChartSong(w.document(), songs, QStringLiteral("stopped song"), c.value().resultChart,
                                                          c.value().dialect, "claude-code", ws::ProviderRef{"ai_verb.create", "claude-test-model"});
            QVERIFY(stored.ok() && w.document()->workspaceService());
            songId = w.document()->workspaceService()->info().id.str();
            w.close();
        }
        QVERIFY(ar::takeAnswer(pathOf(api), key, "api-call-1") == ar::TakeResult::Taken);
        QVERIFY(ar::markSongStoring(pathOf(api), key, songId).ok());
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [songs] { return songs; }, &w);
        QVERIFY2(!win.panel()->answerBox()->hasAnswer(), qPrintable(win.statusText()));
        const std::string mark = readFile(pathOf(api) / "projects" / key / "song-stored");
        QVERIFY2(mark.find(songId) != std::string::npos && mark.find("being stored") == std::string::npos, mark.c_str());
        QVERIFY(std::filesystem::exists(repliesOf(api, key) / "api-call-1.used.txt") && !anyTaken(repliesOf(api, key)));
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // T023 (N2): applied, but the song couldn't be stored, and the window was closed: the take is given back at once, so the next New
    // song window offers the answer.
    void newSongAppliedNotStored() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api"), notAFolder = d.filePath("songs-file");
        writeFile(pathOf(notAFolder), "a file where the songs folder should be");
        std::string key;
        {
            MainWindow w(windowOptions(d));
            AiNewSongWindow win(w.document(), [notAFolder] { return notAFolder; }, &w);
            win.panel()->answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
            QVERIFY(askCreate(*win.panel(), fixture("replies/create_valid.txt"), api));
            key = keyOfFile(win.panel()->answerBox()->routeFile());
            (void)win.panel()->applyResult();
            QVERIFY2(!w.document()->workspaceService(), qPrintable(win.statusText()));
            win.done(QDialog::Rejected);
            w.close();
        }
        const auto replies = repliesOf(api, key);
        QVERIFY(std::filesystem::exists(replies / "api-call-1.txt") && !anyTaken(replies) && !std::filesystem::exists(replies / "api-call-1.used.txt"));
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        QVERIFY2(win.panel()->answerBox()->hasAnswer(), qPrintable(win.statusText()));
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // T023 (FR-009, S3, ruling 508, V1): a new song's answer taken while this studio runs (a second New song window, or a second studio,
    // while the first still runs): the taken file stays taken and the window names it with the reader's words of row 17.
    void secondStudioLeavesTaken() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        QVERIFY(ar::takeAnswer(pathOf(api), key, "api-call-1") == ar::TakeResult::Taken);  // the first window's take, this studio running
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        QVERIFY(anyTaken(repliesOf(api, key)) && !std::filesystem::exists(repliesOf(api, key) / "api-call-1.txt"));
        QVERIFY2(win.statusText().contains(QStringLiteral("Another New song window or another studio may be using an earlier answer for a new song (")) &&
                     win.statusText().contains(QStringLiteral("It is left alone for now. Close all studio windows and start again to get it back.")),
                 qPrintable(win.statusText()));
        QVERIFY(!win.panel()->preview()->applyEnabled());
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // T023 (FR-009, FR-014): a song's panel never shows a new song's answer, and the New song window never a song's.
    void noCrossOffer() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        const std::string call = sendThenStop(s, api, req, sectionReply(req, base));  // MG-4776: numbered after the new song's api-call-1
        QCOMPARE(call, std::string("api-call-2"));
        const std::string songAnswer = readFile(recordDir(api, s) / "replies" / (call + ".txt"));
        const std::string newSongAnswer = readFile(repliesOf(api, key) / "api-call-1.txt");
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QCOMPARE(panel->answerBox()->bytes(), songAnswer);
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        QCOMPARE(win.panel()->answerBox()->bytes(), newSongAnswer);
        QCOMPARE(q->calls() + studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // T026 (FR-006, S7): Cancel of the result discards a brought-back answer: no question, the panel says where the file stays,
    // `dropped` is written, the file is there as `.used.txt` and the next opening doesn't offer it.
    void cancelResultDiscards() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        int asked = 0;
        panel->answerBox()->setDropRunner([&] { ++asked; return AiAnswerBox::Choice::GoBack; });
        panel->cancelResult();
        const auto replies = recordDir(api, s) / "replies";
        QCOMPARE(asked, 0);
        QVERIFY2(panel->statusText().contains(QString::fromLatin1(kPutAside)) &&
                     panel->statusText().contains(QDir::toNativeSeparators(QString::fromStdWString((replies / "api-call-1.used.txt").wstring()))),
                 qPrintable(panel->statusText()));
        QVERIFY(std::filesystem::exists(replies / "api-call-1.used.txt"));
        QCOMPARE(waysOf(api, s, "api-call-1"), std::vector<std::string>{"dropped"});
        auto again = reopen(s, api, q);
        QVERIFY2(!again->answerBox()->hasAnswer(), qPrintable(again->statusText()));
        QCOMPARE(q->calls(), 0);
    }

    // T026 (FR-006, S7): the answer area's own "Put aside" does the same, with the owner's hint on it.
    void putAsideDiscards() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QPushButton* aside = putAsideButton(*panel);
        QVERIFY(aside && !aside->isHidden() && aside->isEnabled());
        QCOMPARE(aside->toolTip(), QStringLiteral("Put this answer aside. It won't be offered again; its file stays until you delete it."));
        int asked = 0;
        panel->answerBox()->setDropRunner([&] { ++asked; return AiAnswerBox::Choice::GoBack; });
        aside->click();
        const auto replies = recordDir(api, s) / "replies";
        QCOMPARE(asked, 0);
        QVERIFY2(panel->statusText().contains(QString::fromLatin1(kPutAside)), qPrintable(panel->statusText()));
        QVERIFY(std::filesystem::exists(replies / "api-call-1.used.txt"));
        QCOMPARE(waysOf(api, s, "api-call-1"), std::vector<std::string>{"dropped"});
        QVERIFY(!reopen(s, api, q)->answerBox()->hasAnswer());
        QCOMPARE(q->calls(), 0);
    }

    // T026 (FR-006): a new Send, and closing the window, don't discard: the answer is offered again.
    void newSendNotDiscard() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s(false);
        QCOMPARE(sendThenStop(s, api, requestFor(s, v::Verb::Create, Composition{}), fixture("replies/create_valid.txt")), std::string("api-call-1"));
        const auto replies = recordDir(api, s) / "replies";
        {
            auto q = paid({});
            auto panel = reopen(s, api, q);
            QVERIFY(panel->answerBox()->hasAnswer());
            QVERIFY(askCreate(*panel, fixture("replies/create_unreadable.txt"), api));  // a new Send
            QVERIFY(std::filesystem::exists(replies / "api-call-1.txt"));
            QVERIFY(panel->mayLoseReply());  // closing the window
            panel->answersLetGo();
        }
        QVERIFY(std::filesystem::exists(replies / "api-call-1.txt") && !std::filesystem::exists(replies / "api-call-1.used.txt"));
        const auto ways = waysOf(api, s, "api-call-1");  // MG-4803's `file` may be written (it stays in its file); never `dropped`
        QVERIFY(std::find(ways.begin(), ways.end(), std::string("dropped")) == ways.end());
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(panel->answerBox()->hasAnswer() && panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QCOMPARE(panel->answerBox()->bytes(), readFile(replies / "api-call-1.txt"));
        QCOMPARE(q->calls(), 0);
    }

    // T026 (F1): a newer answer to a question doesn't stand in front of an older Create answer that was never used.
    void olderCreateBeforeQuestion() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const std::string create = fixture("replies/create_valid.txt");
        QCOMPARE(sendThenStop(s, api, requestFor(s, v::Verb::Create, base), create), std::string("api-call-1"));
        const v::VerbRequest question = askFor(s, base);
        QVERIFY(!question.text.empty());
        QCOMPARE(sendThenStop(s, api, question, fixture("replies/ask_answer.txt")), std::string("api-call-2"));
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QCOMPARE(panel->answerBox()->bytes(), create);
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QCOMPARE(q->calls(), 0);
    }

    // T026 (F4, a guard of MG-5231's e954205230 in the window): a whole answer that arrived although the person pressed Cancel is
    // offered as whole and can be applied.
    void wholeAfterCancelApplicable() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s(false);
        ai::StructuredResponse r;
        r.ok = true;
        r.text = fixture("replies/create_valid.txt");
        r.stopReason = ai::StopReason::EndTurn;
        r.requestId = "req-stand-in";
        r.usage.reported = true;
        r.usage.inputTokens = 1000;
        r.usage.outputTokens = 2000;
        auto p = std::make_shared<PaidWithStep>("api-stand-in", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
        auto t = apiTransport(p, api);
        p->during = [w = std::weak_ptr<ApiRouteVerbTransport>(t)] {
            if (auto live = w.lock()) live->cancel();  // the person's Cancel while the answer is on its way
        };
        t->setProject(s.id());
        t->setSongStored(true);
        const VerbSendResult sent = t->send(requestFor(s, v::Verb::Create, Composition{}));
        QVERIFY(sent.replyFileComplete);
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY(panel->applyResult());
        QCOMPARE(q->calls(), 0);
    }

    // T026 (F6): an answer held by one panel isn't offered by another panel of the same studio made later.
    void secondPanelDoesNotOffer() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        auto q = paid({});
        auto first = reopen(s, api, q);
        QVERIFY(first->answerBox()->hasAnswer());
        AiVerbPanel second(*s.svc, "main");
        second.setTransport(apiTransport(q, api));
        QVERIFY2(!second.answerBox()->hasAnswer(), qPrintable(second.statusText()));
        QCOMPARE(q->calls(), 0);
    }

    // T026 (N10, edge case): a read-only window offers and shows, Apply off with the reason; Put aside does nothing there; no file is
    // renamed; a taken file is shown as taken (row 11).
    void readOnlyShowsOnly() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        const auto replies = recordDir(api, s) / "replies";
        s.store.setReadOnly(true);
        auto q = paid({});
        {
            auto panel = reopen(s, api, q);
            QVERIFY(panel->answerBox()->hasAnswer() && !panel->preview()->applyEnabled());
            QVERIFY2(panel->statusText().contains(QStringLiteral("This song is open read-only, so the answer can't be applied here.")), qPrintable(panel->statusText()));
            QPushButton* aside = putAsideButton(*panel);
            QVERIFY(!aside || aside->isHidden() || !aside->isEnabled());
            panel->cancelResult();
            QVERIFY(std::filesystem::exists(replies / "api-call-1.txt") && !std::filesystem::exists(replies / "api-call-1.used.txt"));
            QVERIFY(waysOf(api, s, "api-call-1").empty());
        }
        QVERIFY(takeAsAStop(api, s) > 0);
        const auto files = namesIn(replies);
        auto panel = reopen(s, api, q);
        QVERIFY2(panel->statusText().contains(QStringLiteral("Another studio window may be using this answer. It is only shown here; nothing was changed.")),
                 qPrintable(panel->statusText()));
        QVERIFY(!panel->preview()->applyEnabled());
        QCOMPARE(namesIn(replies), files);
        s.store.setReadOnly(false);
        QCOMPARE(q->calls(), 0);
    }

    // T026 (ruling 487, row 12, N10): a brought-back answer to a question is shown this once and gets `told`; a read-only window shows
    // it and writes nothing.
    void questionToldOnce() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest question = askFor(s, base);
        QVERIFY(!question.text.empty());
        QCOMPARE(sendThenStop(s, api, question, fixture("replies/ask_answer.txt")), std::string("api-call-1"));
        const auto replies = recordDir(api, s) / "replies";
        auto q = paid({});
        s.store.setReadOnly(true);
        {
            auto panel = reopen(s, api, q);
            QVERIFY(panel->answerBox()->hasAnswer());
            QVERIFY(std::filesystem::exists(replies / "api-call-1.txt") && waysOf(api, s, "api-call-1").empty());
        }
        s.store.setReadOnly(false);
        {
            auto panel = reopen(s, api, q);
            QVERIFY2(panel->statusText().contains(QStringLiteral("An earlier answer from the Claude API to your question (api-call-1) is back. It is shown this once; "
                                                                 "copy or save it if you want to keep it.")),
                     qPrintable(panel->statusText()));
            QVERIFY(std::filesystem::exists(replies / "api-call-1.used.txt"));
            QCOMPARE(waysOf(api, s, "api-call-1"), std::vector<std::string>{"told"});
        }
        QVERIFY(!reopen(s, api, q)->answerBox()->hasAnswer());
        QCOMPARE(waysOf(api, s, "api-call-1"), std::vector<std::string>{"told"});
        QCOMPARE(q->calls(), 0);
    }

    // Coordinator's risk 1 (T027, F6): the panel that held the answer is closed but not yet deleted (its deletion waits in the event
    // queue, as a dock that is rebuilt does it); a panel made now offers the answer. No claim is cleared by hand here.
    void closedPanelNotYetDeletedLetsGo() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        releaseKeptAnswerClaims();  // only what earlier test slots left
        auto q = paid({});
        QPointer<AiVerbPanel> old = new AiVerbPanel(*s.svc, "main");
        old->setTransport(apiTransport(q, api));
        QVERIFY2(old->answerBox()->hasAnswer(), qPrintable(old->statusText()));
        old->close();
        old->deleteLater();
        QVERIFY(old);  // not deleted yet
        AiVerbPanel next(*s.svc, "main");
        next.setTransport(apiTransport(q, api));
        QVERIFY2(next.answerBox()->hasAnswer(), qPrintable(next.statusText()));
        QCOMPARE(next.answerBox()->bytes(), readFile(recordDir(api, s) / "replies" / "api-call-1.txt"));
        QVERIFY2(next.preview()->applyEnabled(), qPrintable(next.statusText()));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!old);
        QCOMPARE(q->calls(), 0);
    }

    // Coordinator's ruling (T016): the fixed sentence that stands in for a brought-back request's text is never sent and never shown
    // as the person's words: not in the text to send, the status line, the preview, the kept candidate's note or the song's history.
    void stoodInSentenceNeverShownOrSent() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        const QString stoodIn = QStringLiteral("an earlier answer brought back");
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        const auto shown = [&] {
            QStringList texts{panel->outboundText(), panel->statusText()};
            for (auto* w : panel->preview()->findChildren<QLabel*>()) texts << w->text();
            for (auto* w : panel->preview()->findChildren<QPlainTextEdit*>()) texts << w->toPlainText();
            return texts.join(QLatin1Char('\n'));
        };
        QVERIFY2(!shown().contains(stoodIn, Qt::CaseInsensitive), qPrintable(shown()));
        QVERIFY(!panel->confirmSend());
        QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
        QVERIFY2(!shown().contains(stoodIn, Qt::CaseInsensitive), qPrintable(shown()));
        QVERIFY(!panel->confirmSend());
        auto flow = orch::CandidateFlow::open(*s.svc, "main");
        QVERIFY(flow.ok());
        for (const auto& c : flow.value().list()) QVERIFY2(!QString::fromStdString(c.note).contains(stoodIn, Qt::CaseInsensitive), c.note.c_str());
        auto history = s.svc->history("main", 20);
        QVERIFY(history.ok());
        for (const auto& h : history.value())
            QVERIFY2(!QString::fromStdString(h.record.reason + "\n" + h.record.scope).contains(stoodIn, Qt::CaseInsensitive), h.record.reason.c_str());
        QCOMPARE(q->calls(), 0);
    }

    // Reader's finding 1 (US3 scenario 1, SC-001): the shell makes the New song window and at once prepares the person's sentence. The
    // offered answer stays, with its Apply, and nothing is prepared or written; the person's sentence waits in the box. Applied and
    // stored: the file is used and only the applied answer's key is marked "stored in <id>" (finding 6).
    void shellCreateKeepsNewSongOffer() {
        QTemporaryDir d, songs;
        const QString api = d.filePath("claude-api");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        const auto replies = repliesOf(api, key);
        MainWindow w(studioOptions(d));
        const Installed studio(api);  // M1: after the studio2 window, which installs its own route under the same name
        w.studioShell()->setNewSongFolder(songs.path());
        QVERIFY(createOnSimplePage(w, kOtherSentence) && w.studioShell()->newSongWindow());
        AiNewSongWindow* win = w.studioShell()->newSongWindow();
        AiVerbPanel* panel = win->panel();
        QVERIFY2(panel->answerBox()->hasAnswer() && panel->preview()->applyEnabled(), qPrintable(win->statusText() + " | " + panel->statusText()));
        QCOMPARE(panel->answerBox()->bytes(), readFile(replies / "api-call-1.txt"));
        QVERIFY2(win->statusText().contains(QString::fromLatin1(kNewSongBack)), qPrintable(win->statusText()));
        QVERIFY(panel->outboundText().isEmpty());
        auto* sentence = panel->findChild<QPlainTextEdit*>(QStringLiteral("aiVerbSentence"));
        QVERIFY(sentence && sentence->toPlainText() == kOtherSentence);
        QCOMPARE(panel->verb(), v::Verb::Create);  // M2: the person's song description never waits under "Ask"
        const std::vector<std::string> left{"file"};  // MG-4803: written when newSongAnswerLeft's window closed; the offer writes nothing
        QVERIFY(waysOfKey(api, key, "api-call-1") == left && std::filesystem::exists(replies / "api-call-1.txt"));
        QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
        QVERIFY2(w.document()->workspaceService(), qPrintable(win->statusText()));
        const std::string songId = w.document()->workspaceService()->info().id.str();
        QVERIFY(std::filesystem::exists(replies / "api-call-1.used.txt"));
        QCOMPARE(waysOfKey(api, key, "api-call-1"), (std::vector<std::string>{"file", "in_song"}));  // MG-4803's line at the first close
        const std::string mark = readFile(pathOf(api) / "projects" / key / "song-stored");
        QVERIFY2(mark.find(songId) != std::string::npos && mark.find("being stored") == std::string::npos, mark.c_str());
        QCOMPARE(studio.p->calls(), 0);
        w.close();
    }

    // Reader's finding 1, the song's side: the simple page's Create is what first builds the AI verbs panel of a song that has an
    // unused answer. The answer stays offered, with its Apply; the sentence waits in the box; nothing is prepared.
    void shellCreateKeepsSongOffer() {
        QTemporaryDir d, songs;
        const QString api = d.filePath("claude-api");
        QString folder;
        std::string key;
        {  // a song with a folder, and a Create answer of its own that wasn't used
            MainWindow w(windowOptions(d));
            const std::string chartText = fixture("industrial-small.mgchart");
            auto stored = AiNewSongWindow::storeChartSong(w.document(), songs.path(), QStringLiteral("song with an answer"), chartText,
                                                          chart::Dialect::Industrial, "person");
            QVERIFY(stored.ok() && w.document()->workspaceService());
            folder = stored->folder;
            key = ar::projectKey(w.document()->workspaceService()->info().id.str());
            AiVerbPanel asker(*w.document()->workspaceService(), "main");
            QVERIFY(askCreate(asker, replaceAll(fixture("replies/create_valid.txt"), "TEMPO 140", "TEMPO 150"), api));
            QVERIFY(asker.answerBox()->hasAnswer());
            asker.answersLetGo();
            w.close();
        }
        QVERIFY(std::filesystem::exists(repliesOf(api, key) / "api-call-1.txt"));
        MainWindow w(studioOptions(d));
        const Installed studio(api);  // M1: after the studio2 window, which installs its own route under the same name
        QVERIFY(w.openSongWorkspace(folder, QStringLiteral("song with an answer")).ok());
        QVERIFY(createOnSimplePage(w, kOtherSentence));
        AiVerbPanel* panel = w.findChild<AiVerbPanel*>();
        QVERIFY(panel);
        QVERIFY2(panel->answerBox()->hasAnswer() && panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QCOMPARE(panel->answerBox()->bytes(), readFile(repliesOf(api, key) / "api-call-1.txt"));
        QVERIFY(panel->outboundText().isEmpty());
        auto* sentence = panel->findChild<QPlainTextEdit*>(QStringLiteral("aiVerbSentence"));
        QVERIFY(sentence && sentence->toPlainText() == kOtherSentence);
        QCOMPARE(panel->verb(), v::Verb::Create);  // M2
        // M3: a change of the kind while the offer stands leaves the offer, its Apply and its line as they are
        const QString said = panel->statusText();
        panel->setVerb(v::Verb::Ask);
        panel->setSelection(v::VerbScope{});  // and of the selection
        QVERIFY2(panel->preview()->applyEnabled() && panel->answerBox()->hasAnswer(), qPrintable(panel->statusText()));
        QCOMPARE(panel->statusText(), said);
        panel->setVerb(v::Verb::Create);
        QVERIFY(panel->preview()->applyEnabled());
        QVERIFY(waysOfKey(api, key, "api-call-1").empty());
        QCOMPARE(studio.p->calls(), 0);
        w.close();
    }

    // Reader's finding 2 (FR-009, row 20b): the mark says "being stored in <id>" and the songs folder can't be read (a drive that
    // isn't connected): the mark stays, the answer is shown with Apply off, and the window says why. Nothing renamed or sent.
    void storingMarkSongsFolderUnreadable() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api"), gone = d.filePath("songs-on-a-drive-not-connected");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        QVERIFY(ar::markSongStoring(pathOf(api), key, kGhostSong).ok());
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [gone] { return gone; }, &w);
        QVERIFY2(win.panel()->answerBox()->hasAnswer() && !win.panel()->preview()->applyEnabled(), qPrintable(win.statusText()));
        QVERIFY2(win.statusText().contains(row20b(gone)), qPrintable(win.statusText()));
        QCOMPARE(readFile(pathOf(api) / "projects" / key / "song-stored"), std::string("being stored in ") + kGhostSong + "\n");
        QVERIFY(std::filesystem::exists(repliesOf(api, key) / "api-call-1.txt") && !anyTaken(repliesOf(api, key)));
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // T030's whole run: each studio window's Create hands its recent songs to the New song window (N4). Once those studio windows
    // are closed, a later window that settles a `being stored in <id>` mark must not ask a closed studio for them; the mark is
    // settled as without them (finding 2's row 20b here).
    void storingMarkAfterStudioClosed() {
        for (int i = 0; i < 2; ++i) {
            QTemporaryDir d, songs;
            MainWindow w(studioOptions(d));
            const Installed studio(d.filePath("claude-api"));
            w.studioShell()->setNewSongFolder(songs.path());
            QVERIFY(createOnSimplePage(w, kOtherSentence) && w.studioShell()->newSongWindow());
            QCOMPARE(studio.p->calls(), 0);
            w.close();
        }
        storingMarkSongsFolderUnreadable();
    }

    // Reader's finding 2 (FR-009, row 20a): a song in the songs folder can't be read (damaged) and no readable song has the id: the
    // answer may be in that song. The mark stays, Apply off, the window names that song's folder.
    void storingMarkDamagedSong() {
        QTemporaryDir d, songs;
        const QString api = d.filePath("claude-api"), broken = songs.filePath("broken song");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        QVERIFY(QDir().mkpath(broken));
        writeFile(pathOf(songFileOf(broken)), "this is not a song file, only damage");
        QVERIFY(ar::markSongStoring(pathOf(api), key, kGhostSong).ok());
        const std::string before = readFile(pathOf(songFileOf(broken)));
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [songs = songs.path()] { return songs; }, &w);
        QVERIFY2(win.panel()->answerBox()->hasAnswer() && !win.panel()->preview()->applyEnabled(), qPrintable(win.statusText()));
        QVERIFY2(win.statusText().contains(row20a(broken)), qPrintable(win.statusText()));
        QCOMPARE(readFile(pathOf(api) / "projects" / key / "song-stored"), std::string("being stored in ") + kGhostSong + "\n");
        QCOMPARE(readFile(pathOf(songFileOf(broken))), before);
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // Reader's finding 3: settling a mark looks at the person's songs without writing to them: an older song stays byte for byte
    // unchanged (no upgrade, no safety copy), and a song whose lock another program holds keeps that lock and its lock note.
    void storingMarkLeavesSongsAlone() {
        QTemporaryDir d, songs;
        const QString api = d.filePath("claude-api"), older = songs.filePath("older song"), held = songs.filePath("song in use");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        QVERIFY(plantOlderSong(older));
        const std::string olderBytes = readFile(pathOf(songFileOf(older)));
        const auto olderNames = namesIn(pathOf(older));
        {
            MainWindow maker(windowOptions(d));
            QVERIFY(AiNewSongWindow::storeChartSong(maker.document(), songs.path(), QStringLiteral("song in use"), fixture("industrial-small.mgchart"),
                                                    chart::Dialect::Industrial, "person").ok());
            maker.close();
        }
        QStringList made = QDir(songs.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        made.removeAll(QStringLiteral("older song"));
        QCOMPARE(made.size(), 1);
        const QString inUse = songs.filePath(made.front());
        auto other = ws::openWorkspaceDirectory(QDir(inUse).absolutePath().toStdString(), "another program");  // holds the lock
        QVERIFY(other.ok() && !other->readOnly);
        const std::string lockNote = readFile(pathOf(QDir(inUse).filePath(QStringLiteral("workspace.lock"))));
        QVERIFY(ar::markSongStoring(pathOf(api), key, kGhostSong).ok());
        const Installed studio(api);
        {
            MainWindow w(windowOptions(d));
            AiNewSongWindow win(w.document(), [songs = songs.path()] { return songs; }, &w);
            win.reject();
            w.close();
        }
        QCOMPARE(readFile(pathOf(songFileOf(older))), olderBytes);
        QCOMPARE(namesIn(pathOf(older)), olderNames);
        auto probe = ws::probeLock(QDir(inUse).absolutePath().toStdString());
        QVERIFY(probe.ok() && probe->held);
        QCOMPARE(readFile(pathOf(QDir(inUse).filePath(QStringLiteral("workspace.lock")))), lockNote);
        QVERIFY(!other->readOnly);
        QCOMPARE(studio.p->calls(), 0);
    }

    // Reader's finding 4 (FR-006, SC-004, ruling 517: no exception): Cancel of the result in the New song window puts a new song's
    // answer aside like anywhere else: no question, row 6 with the file, `dropped`, `.used.txt`, and the next window doesn't offer it.
    // "Put aside" is there too.
    void newSongCancelDiscards() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        const auto replies = repliesOf(api, key);
        const Installed studio(api);
        {
            MainWindow w(windowOptions(d));
            AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
            AiVerbPanel* panel = win.panel();
            QVERIFY2(panel->answerBox()->hasAnswer() && panel->preview()->applyEnabled(), qPrintable(win.statusText()));
            QPushButton* aside = putAsideButton(*panel);
            QVERIFY(aside && !aside->isHidden() && aside->isEnabled());
            int asked = 0;
            panel->answerBox()->setDropRunner([&] { ++asked; return AiAnswerBox::Choice::GoBack; });
            panel->cancelResult();
            QCOMPARE(asked, 0);
            QVERIFY2(panel->statusText().contains(QString::fromLatin1(kPutAside)) &&
                         panel->statusText().contains(QDir::toNativeSeparators(QString::fromStdWString((replies / "api-call-1.used.txt").wstring()))),
                     qPrintable(panel->statusText()));
            QVERIFY(!panel->statusText().contains(QStringLiteral("Result discarded")));
            win.reject();
            w.close();
        }
        QVERIFY(std::filesystem::exists(replies / "api-call-1.used.txt"));
        QCOMPARE(waysOfKey(api, key, "api-call-1"), (std::vector<std::string>{"file", "dropped"}));  // MG-4803's line at the first close
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        QVERIFY2(!win.panel()->answerBox()->hasAnswer() && !win.statusText().contains(QString::fromLatin1(kNewSongBack)), qPrintable(win.statusText()));
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
    }

    // Reader's last look, point 3: an answer brought back in the New song window; then the Claude API can't be used any more (the
    // person chose another AI, or it became unusable) and the person presses Apply. The song-stored mark goes into the folder of the
    // answer's own file, so a stop right after can't lead to a second song.
    void newSongAiChangedStillMarked() {
        QTemporaryDir d, songs;
        const QString api = d.filePath("claude-api");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        std::optional<Installed> studio(std::in_place, api);
        const std::shared_ptr<Paid> p = studio->p;
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = songs.path()] { return folder; }, &w);
        QVERIFY2(win.panel()->answerBox()->hasAnswer() && win.panel()->preview()->applyEnabled(), qPrintable(win.statusText()));
        studio.reset();  // the studio's Claude API connection is gone
        QVERIFY2(win.panel()->applyResult(), qPrintable(win.panel()->statusText()));
        QVERIFY2(w.document()->workspaceService(), qPrintable(win.statusText()));
        const std::string songId = w.document()->workspaceService()->info().id.str();
        QCOMPARE(readFile(pathOf(api) / "projects" / key / "song-stored"), std::string("stored in ") + songId + "\n");
        QVERIFY(std::filesystem::exists(repliesOf(api, key) / "api-call-1.used.txt"));
        QCOMPARE(p->calls(), 0);
        w.close();
    }

    // Reader's last look, section 4: a new song's answer file that can't be opened is named with the words the song's opening uses
    // for it (MG-5231), not skipped without a word. It stays, and nothing is sent.
    void newSongUnreadableAnswerNamed() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        const std::filesystem::path file = repliesOf(api, key) / "api-call-1.txt";
#ifdef _WIN32
        std::FILE* held = _wfsopen(file.c_str(), L"rb", _SH_DENYRW);  // another program holds it
        QVERIFY(held);
#else
        std::filesystem::permissions(file, std::filesystem::perms::none);
        if (std::ifstream(file).good()) QSKIP("this user reads every file");
#endif
        {
            const Installed studio(api);
            MainWindow w(windowOptions(d));
            AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
            QVERIFY2(!win.panel()->answerBox()->hasAnswer(), qPrintable(win.statusText()));
            const QString named = QStringLiteral("An answer of an earlier Claude API request can't be read (%1: it can't be opened). Nothing was sent.")
                                      .arg(QDir::toNativeSeparators(QString::fromStdWString(file.wstring())));
            QVERIFY2(win.statusText().contains(named), qPrintable(win.statusText()));
            QCOMPARE(studio.p->calls(), 0);
            win.reject();
            w.close();
        }
#ifdef _WIN32
        std::fclose(held);
#else
        std::filesystem::permissions(file, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
#endif
        QVERIFY(std::filesystem::exists(file));
    }

    // Reader's finding 5: an earlier store stopped after "being stored in <id>" and that song isn't there (every place read). The
    // answer is offered; applied and stored now, the mark names the new song, though the window holds this answer taken meanwhile.
    void newSongOlderMarkStoredAgain() {
        QTemporaryDir d, songs;
        const QString api = d.filePath("claude-api");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        QVERIFY(ar::markSongStoring(pathOf(api), key, kGhostSong).ok());
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = songs.path()] { return folder; }, &w);
        QVERIFY2(win.panel()->answerBox()->hasAnswer() && win.panel()->preview()->applyEnabled(), qPrintable(win.statusText()));
        QVERIFY2(win.panel()->applyResult(), qPrintable(win.panel()->statusText()));
        QVERIFY2(w.document()->workspaceService(), qPrintable(win.statusText()));
        const std::string songId = w.document()->workspaceService()->info().id.str();
        QCOMPARE(readFile(pathOf(api) / "projects" / key / "song-stored"), std::string("stored in ") + songId + "\n");
        QVERIFY(std::filesystem::exists(repliesOf(api, key) / "api-call-1.used.txt") && !anyTaken(repliesOf(api, key)));
        QCOMPARE(waysOfKey(api, key, "api-call-1"), (std::vector<std::string>{"file", "in_song"}));  // MG-4803's line at the first close
        QCOMPARE(studio.p->calls(), 0);
        w.close();
    }

    // Reader's finding 7 (FR-003, row 14): the person edits the song after the opening and then presses Apply on a brought-back edit:
    // refused with row 14 before anything is kept, taken or marked; the answer stays and is offered again.
    void editAfterOpeningRefusedBeforeKeep() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        const auto replies = recordDir(api, s) / "replies";
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY(personEdits(s));
        QVERIFY(!panel->applyResult());
        QVERIFY2(panel->statusText().contains(QStringLiteral("The song changed since this answer, so it can't be applied. You can show, copy, save or delete it.")),
                 qPrintable(panel->statusText()));
        QVERIFY(std::filesystem::exists(replies / "api-call-1.txt") && !anyTaken(replies) && !std::filesystem::exists(replies / "api-call-1.used.txt"));
        QVERIFY(waysOf(api, s, "api-call-1").empty());
        auto flow = orch::CandidateFlow::open(*s.svc, "main");
        QVERIFY(flow.ok());
        for (const auto& c : flow.value().list()) {
            const auto call = c.record.details.parameters.find("call_record");
            QVERIFY(call == c.record.details.parameters.end() || call->second != "api-call-1");
        }
        QVERIFY(reopen(s, api, q)->answerBox()->hasAnswer());
        QCOMPARE(q->calls(), 0);
    }

    // Reader's finding 8a (contract, T021): a file whose text isn't the one its answer line names is shown, but it gets no kept line,
    // also when the person puts it aside.
    void unmatchedFileGetsNoKeptLine() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        const auto replies = recordDir(api, s) / "replies";
        writeFile(replies / "api-call-1.txt", "a text changed by hand");
        const std::string callsBefore = readFile(recordDir(api, s) / "calls.jsonl");
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY(panel->answerBox()->hasAnswer() && !panel->preview()->applyEnabled());
        if (QPushButton* aside = putAsideButton(*panel); aside && !aside->isHidden() && aside->isEnabled()) aside->click();
        else panel->cancelResult();
        QCOMPARE(readFile(recordDir(api, s) / "calls.jsonl"), callsBefore);
        QCOMPARE(q->calls(), 0);
    }

    // Reader's finding 8b: the person changes the kind of request while a brought-back answer is shown, then puts it aside: the
    // `dropped` line still goes to the answer's own record.
    void verbChangedThenPutAsideKeepsLine() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        QVERIFY(personEdits(s));  // M3: an offer that can be applied now survives a change of kind; this one can't be applied
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY(panel->answerBox()->hasAnswer() && !panel->preview()->applyEnabled());
        panel->setVerb(v::Verb::Ask);
        QPushButton* aside = putAsideButton(*panel);
        QVERIFY(aside && !aside->isHidden() && aside->isEnabled());
        aside->click();
        QVERIFY(std::filesystem::exists(recordDir(api, s) / "replies" / "api-call-1.used.txt"));
        QCOMPARE(waysOf(api, s, "api-call-1"), std::vector<std::string>{"dropped"});
        QCOMPARE(q->calls(), 0);
    }

    // Reader's small point 14 (FR-011, N10): in a read-only window "Delete the reply..." is not offered, so no file is removed there,
    // also not one another window has taken.
    void readOnlyNoDelete() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s;
        const Composition base = s.score();
        const v::VerbRequest req = requestFor(s, v::Verb::SectionEdit, base);
        QCOMPARE(sendThenStop(s, api, req, sectionReply(req, base)), std::string("api-call-1"));
        const auto replies = recordDir(api, s) / "replies";
        const auto files = namesIn(replies);
        s.store.setReadOnly(true);
        auto q = paid({});
        auto panel = reopen(s, api, q);
        QVERIFY(panel->answerBox()->hasAnswer());
        auto* del = panel->answerBox()->findChild<QPushButton*>(QStringLiteral("aiVerbReplyDelete"));
        QVERIFY(del);
        if (!del->isHidden() && del->isEnabled()) {
            panel->setReplyQuestionRunner([](const QString&) { return true; });
            del->click();
        }
        QVERIFY(del->isHidden() || !del->isEnabled());
        QCOMPARE(namesIn(replies), files);
        s.store.setReadOnly(false);
        QCOMPARE(q->calls(), 0);
    }

    // Reader's M4 (FR-009, row 20a): the mark names a song that isn't in the songs folder, and a recent song lies on a drive that isn't
    // there: it may be that song, so the mark stays, the answer is shown with Apply off and the window names that place.
    void storingMarkRecentSongDriveMissing() {
#ifndef _WIN32
        QSKIP("drive letters are a Windows matter");
#else
        QString drive;
        for (char c = 'Z'; c >= 'D' && drive.isEmpty(); --c)
            if (!QFileInfo::exists(QStringLiteral("%1:/").arg(QLatin1Char(c)))) drive = QStringLiteral("%1:").arg(QLatin1Char(c));
        if (drive.isEmpty()) QSKIP("every drive letter is in use here");
        QTemporaryDir d, songs;
        const QString api = d.filePath("claude-api"), away = drive + QStringLiteral("/Songs/song on another drive");
        const std::string key = newSongAnswerLeft(d, api);
        QVERIFY(!key.empty());
        QVERIFY(ar::markSongStoring(pathOf(api), key, kGhostSong).ok());
        AiNewSongWindow::setRecentSongsSource([away] { return QStringList{away}; });
        const auto forget = qScopeGuard([] { AiNewSongWindow::setRecentSongsSource({}); });
        const Installed studio(api);
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = songs.path()] { return folder; }, &w);
        QVERIFY2(win.panel()->answerBox()->hasAnswer() && !win.panel()->preview()->applyEnabled(), qPrintable(win.statusText()));
        QVERIFY2(win.statusText().contains(row20a(away)), qPrintable(win.statusText()));
        QCOMPARE(readFile(pathOf(api) / "projects" / key / "song-stored"), std::string("being stored in ") + kGhostSong + "\n");
        QCOMPARE(studio.p->calls(), 0);
        win.reject();
        w.close();
#endif
    }
};

MG_QTEST_MAIN(test_mg5284_answers_offered_again, TestMg5284AnswersOfferedAgain)
#include "test_mg5284_answers_offered_again.moc"
