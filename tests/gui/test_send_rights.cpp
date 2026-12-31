// MG-3449 (offscreen): the person confirms they may send an imported song before an AI verb sends it. Scripted mock
// providers only; nothing reaches a real model or the network. Rows: an imported song and No sends nothing and records
// send.rights_declined; Yes sends once through the Claude API route and leaves one mg.send_rights/1 line beside the
// call records; a song made here asks nothing and writes no send-rights file; the model-provider and Claude API
// transports refuse an imported request with no (or another request's) confirmation before any provider call.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <future>
#include <optional>
#include <sstream>
#include <thread>

#include "ai_verb_panel.h"
#include "api_verb_transport.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
namespace v = mg::ai::verbs;
namespace ar = mg::ai::apiroute;
namespace sr = mg::ai::sendrights;
namespace cp = mg::ws::chartproj;
namespace fs = std::filesystem;

namespace {
std::string fixture(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::string readAll(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::shared_ptr<ai::ScriptedModelProvider> provider(const std::string& reply) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = reply;
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "req-mock-1";
    r.usage.reported = true;
    r.usage.inputTokens = 10;
    r.usage.outputTokens = 20;
    return std::make_shared<ai::ScriptedModelProvider>("rights-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
}

std::shared_ptr<ar::ApiVerbRoute> route(std::shared_ptr<ai::ModelProvider> p, const QString& folder) {
    ar::Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = fs::path(folder.toStdWString());
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    return ar::ApiVerbRoute::create(std::move(p), std::move(o)).value();
}

// A chart song; imported: then marked as read from a MIDI file (as the SMF import marks it).
struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    explicit Song(bool imported) {
        svc.emplace(ws::WorkspaceService::create(store, "send-rights-gui").take());
        ws::Actor person = ws::Actor::user();
        person.fileImport = true;
        (void)cp::importChart(*svc, "main", fixture("industrial-small.mgchart"), chart::Dialect::Industrial, "claude-test", person);
        if (imported) {
            auto head = svc->snapshot("main").value();
            Composition c = head.envelope.score;
            c.metadata[kSourceKey] = "smf-import";
            ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "mark", "mark", {}};
            (void)svc->commit(req, ws::Actor::user());
        }
    }
    Composition score() { return svc->snapshot("main").value().envelope.score; }
};

void ask(AiVerbPanel& panel) {
    panel.setVerb(v::Verb::Ask);
    v::VerbScope sc;
    sc.occurrenceId = "s2";
    panel.setSelection(sc);
    panel.setSentence("why is the chorus weak?");
}

v::VerbRequest importedRequest(Song& s) {
    const Composition base = s.score();
    v::VerbInput in;
    in.privateMarks = [] { return mg::PrivateMarks{}; };
    in.verb = v::Verb::Ask;
    in.sentence = "why is the chorus weak?";
    in.song = &base;
    in.scope.occurrenceId = "s2";  // as the panel's selection: a named target, so no question comes back
    auto built = v::buildVerbRequest(in);
    if (!built.ok() || !built.value().request) return v::VerbRequest{};
    return *built.value().request;
}
}  // namespace

class TestSendRights : public QObject {
    Q_OBJECT
private slots:
    void declinedSendsNothing() {
        QTemporaryDir dir;
        Song s(true);
        QVERIFY(readFromFile(s.score()));
        auto p = provider(fixture("replies/ask_answer.txt"));
        int consentAsked = 0;
        auto t = std::make_shared<ApiRouteVerbTransport>(route(p, dir.path()), [&](const ar::Preview&, const QString&) {
            ++consentAsked;
            return true;
        });
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(t);
        int asked = 0;
        QString question;
        panel.setRightsRunner([&](const QString& qn) {
            ++asked;
            question = qn;
            return false;
        });
        ask(panel);
        QVERIFY(panel.prepare());
        QVERIFY(!panel.confirmSend());
        QCOMPARE(asked, 1);
        QVERIFY(question.contains("MIDI file") && question.contains("Claude API"));
        // This way (W1) asks before every send, and its question says so.
        QVERIFY2(question.contains("asked again for each send") && !question.contains("until you close"), qPrintable(question));
        QCOMPARE(consentAsked, 0);  // the rights question is its own question, before the route's consent
        QCOMPARE(p->calls(), 0);
        QVERIFY(!panel.busy());
        QCOMPARE(panel.outcomes().back().kind, std::string("refused"));
        QCOMPARE(panel.outcomes().back().code, std::string(sr::kDeclinedCode));
        QVERIFY(panel.statusText().contains("Nothing was sent"));
        QVERIFY(!panel.confirmSend());  // nothing prepared any more: no resend
        QCOMPARE(p->calls(), 0);
        bool anyRecord = false;
        for (const auto& e : fs::recursive_directory_iterator(fs::path(dir.path().toStdWString())))
            if (e.path().filename() == sr::kFileName) anyRecord = true;
        QVERIFY(!anyRecord);
    }

    void confirmedSendsOnceAndRecords() {
        QTemporaryDir dir;
        Song s(true);
        auto p = provider(fixture("replies/ask_answer.txt"));
        auto t = std::make_shared<ApiRouteVerbTransport>(route(p, dir.path()), [](const ar::Preview&, const QString&) { return true; });
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(t);
        int asked = 0;
        panel.setRightsRunner([&](const QString&) {
            ++asked;
            return true;
        });
        ask(panel);
        QVERIFY(panel.prepare());
        const std::string sent = panel.outboundText().toStdString();
        QVERIFY(panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && !panel.answerText().isEmpty(), 10000);
        QCOMPARE(asked, 1);
        QCOMPARE(p->calls(), 1);
        QCOMPARE(p->lastRequest().turns.at(0).text, sent);  // the request text is unchanged by the confirmation
        const fs::path file = fs::path(dir.path().toStdWString()) / "projects" / ar::projectKey(s.svc->info().id.str()) / sr::kFileName;
        const std::string text = readAll(file);
        QCOMPARE(std::count(text.begin(), text.end(), '\n'), std::ptrdiff_t{1});
        auto line = Json::parse(text.substr(0, text.size() - 1));
        QVERIFY(line.ok());
        QCOMPARE(line.value()["schema"].asString(), std::string(sr::kSchema));
        QCOMPARE(line.value()["origin"].asString(), std::string("smf-import"));
        QCOMPARE(line.value()["request_sha256"].asString(), sha256Hex(sent));
        QVERIFY(text.find(sent.substr(0, 40)) == std::string::npos);  // no request text in the record
        // a second send asks again (a Yes covers one request)
        ask(panel);
        QVERIFY(panel.prepare());
        auto p2calls = p->calls();
        panel.setRightsRunner([&](const QString&) {
            ++asked;
            return false;
        });
        QVERIFY(!panel.confirmSend());
        QCOMPARE(asked, 2);
        QCOMPARE(p->calls(), p2calls);
    }

    // MG-4774, ruling 368: another program uses the record: the window waits about 2 seconds, sends nothing and says why.
    void recordInUseSendsNothing() {
        QTemporaryDir dir;
        Song s(true);
        auto p = provider(fixture("replies/ask_answer.txt"));
        auto t = std::make_shared<ApiRouteVerbTransport>(route(p, dir.path()), [](const ar::Preview&, const QString&) { return true; });
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(t);
        panel.setRightsRunner([](const QString&) { return true; });
        ask(panel);
        QVERIFY(panel.prepare());
        const fs::path folder = fs::path(dir.path().toStdWString()) / "projects" / ar::projectKey(s.svc->info().id.str());
        fs::create_directories(folder);
        std::promise<bool> taken;
        std::promise<void> done;
        std::thread holder([&] {
            platform::NamedProcessLock lock(recordLockName(folder / sr::kFileName));
            taken.set_value(lock.acquire(true));
            done.get_future().wait();
        });
        const bool held = taken.get_future().get();
        QElapsedTimer clock;
        clock.start();
        (void)panel.confirmSend();
        const bool ended = QTest::qWaitFor([&] { return !panel.busy(); }, 30000);
        const qint64 took = clock.elapsed();
        done.set_value();
        holder.join();
        QVERIFY(held && ended);
        QVERIFY2(took >= 1500 && took < 8000, qPrintable(QString::number(took)));
        QCOMPARE(p->calls(), 0);
        QVERIFY(!fs::exists(folder / sr::kFileName));
        QCOMPARE(panel.outcomes().back().code, std::string(sr::kRecordFailedCode));
        QVERIFY2(panel.statusText().contains("could not be saved"), qPrintable(panel.statusText()));
    }

    void ownSongAsksNothing() {
        QTemporaryDir dir;
        Song s(false);
        QVERIFY(!readFromFile(s.score()));
        auto p = provider(fixture("replies/ask_answer.txt"));
        auto t = std::make_shared<ApiRouteVerbTransport>(route(p, dir.path()), [](const ar::Preview&, const QString&) { return true; });
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(t);
        int asked = 0;
        panel.setRightsRunner([&](const QString&) {
            ++asked;
            return false;
        });
        ask(panel);
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && !panel.answerText().isEmpty(), 10000);
        QCOMPARE(asked, 0);
        QCOMPARE(p->calls(), 1);
        for (const auto& e : fs::recursive_directory_iterator(fs::path(dir.path().toStdWString())))
            QVERIFY(e.path().filename() != sr::kFileName);
    }

    // MG-1290: the answer to the question is kept, No as well as Yes, apart from every send permission.
    void theAnswerIsKeptApartFromSendConsent() {
        QTemporaryDir dir;
        const QString settingsFile = dir.path() + "/settings.ini";  // the consent store is kept beside it
        Song s(true);
        auto p = provider(fixture("replies/ask_answer.txt"));
        auto t = std::make_shared<ApiRouteVerbTransport>(route(p, dir.path()), [](const ar::Preview&, const QString&) { return true; });
        qt::ConsentStore consent(settingsFile);
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(t);
        bool answer = false;
        QString question;
        panel.setRightsRunner([&](const QString& qn) {
            question = qn;
            return answer;
        });
        const auto kept = [&]() -> std::optional<bool> {  // as another start of the studio reads it
            qt::ConsentStore reopened(settingsFile);
            return reopened.rightsAnswer(*s.svc, "smf-import");
        };
        const auto grants = [&] { return ws::ConsentStoreFile(fs::path(consent.storePath().toStdWString())).load().value().grants.size(); };
        // planted: a dialog that asks but drops the answer leaves nothing to read
        panel.setRightsRecorder([](ws::WorkspaceService&, const std::string&, bool) { return okStatus(); });
        ask(panel);
        QVERIFY(panel.prepare() && !panel.confirmSend());
        QVERIFY(!kept());
        // No is kept, nothing is sent and no send permission appears
        panel.setRightsRecorder([&](ws::WorkspaceService& song, const std::string& origin, bool yes) { return consent.recordRightsAnswer(song, origin, yes); });
        ask(panel);
        QVERIFY(panel.prepare() && !panel.confirmSend());
        QVERIFY(question.contains("is kept on this computer"));
        QVERIFY(kept() == std::optional<bool>(false));
        QCOMPARE(p->calls(), 0);
        QCOMPARE(grants(), std::size_t{0});
        // Yes replaces it; it sends this one request and gives no send permission
        answer = true;
        ask(panel);
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && !panel.answerText().isEmpty(), 10000);
        QCOMPARE(p->calls(), 1);
        QVERIFY(kept() == std::optional<bool>(true));
        QCOMPARE(grants(), std::size_t{0});
        // the kept Yes is not an answer to the next question: it is asked again, and No sends nothing
        question.clear();
        answer = false;
        ask(panel);
        QVERIFY(panel.prepare() && !panel.confirmSend());
        QVERIFY(!question.isEmpty());
        QCOMPARE(p->calls(), 1);
        QVERIFY(kept() == std::optional<bool>(false));
        answer = true;
        // an answer that can not be stored: nothing is sent
        panel.setRightsRecorder([](ws::WorkspaceService&, const std::string&, bool) -> Status { return Error{"ws.consent.store_damaged", "planted"}; });
        ask(panel);
        QVERIFY(panel.prepare() && !panel.confirmSend());
        QCOMPARE(p->calls(), 1);
        QVERIFY(panel.statusText().contains("ws.consent.store_damaged"));
    }

    // MG-4833: the cost record of the Claude API is gone although a call is recorded. The person is asked before the consent; No sends
    // nothing and writes nothing, Yes starts a new record and goes on.
    void costRecordGoneAsksThePerson() {
        QTemporaryDir dir;
        auto p = provider("unused");
        auto rt = route(p, dir.path());
        const std::filesystem::path root = rt->options().folder;
        const std::filesystem::path other = root / "projects" / "0123456789abcdef";
        std::filesystem::create_directories(other);
        std::ofstream(other / "calls.jsonl", std::ios::binary)
            << R"({"call":7,"event":"open","id":"api-call-7","schema":"mg.studio_api_call/1","worst_micros":1000})" << "\n";
        // Another song's own record is gone too: one question for each record.
        const std::filesystem::path third = root / "projects" / "fedcba9876543210";
        std::filesystem::create_directories(third);
        std::ofstream(third / "calls.jsonl", std::ios::binary)
            << R"({"call":8,"event":"open","id":"api-call-8","journal":"project","schema":"mg.studio_api_call/1","worst_micros":1000})" << "\n";
        int consents = 0, asked = 0;
        bool yes = false;
        ApiRouteVerbTransport api(rt, [&](const ar::Preview&, const QString&) {
            ++consents;
            return false;
        });
        api.setCostRecordRunner([&](const QString& problem) {
            ++asked;
            return yes && problem.contains("budget-journal.jsonl");
        });
        api.setProject("p1");
        v::VerbRequest req;
        req.text = "a text without a song";
        req.textSha256 = sha256Hex(req.text);
        req.content = mg::ai::SongContent::noSong();
        QCOMPARE(api.send(req).failureCode, std::string("route.api.limit_unreadable"));
        QCOMPARE(asked, 1);
        QCOMPARE(consents, 0);
        QVERIFY(!std::filesystem::exists(root / "budget-journal.jsonl") && !std::filesystem::exists(third / "budget-journal.jsonl"));
        yes = true;
        QCOMPARE(api.send(req).failureCode, std::string("route.api.consent_declined"));  // on to the next question
        QCOMPARE(asked, 3);
        QCOMPARE(consents, 1);
        QVERIFY(std::filesystem::exists(root / "budget-journal.jsonl") && std::filesystem::exists(third / "budget-journal.jsonl"));
        QCOMPARE(p->calls(), 0);
    }

    void transportsRefuseUnconfirmed() {
        QTemporaryDir dir;
        Song s(true);
        v::VerbRequest req = importedRequest(s);
        QVERIFY(req.material.imported());
        // model-provider adapter
        auto p = provider("unused");
        ModelProviderVerbTransport plain(p, QStringLiteral("Mock"), 256);
        auto r = plain.send(req);
        QVERIFY(!r.ok);
        QCOMPARE(r.failureCode, std::string(sr::kUnconfirmedCode));
        QCOMPARE(p->calls(), 0);
        // Claude API transport (consent would be given)
        auto p2 = provider("unused");
        int consentAsked = 0;
        ApiRouteVerbTransport api(route(p2, dir.path()), [&](const ar::Preview&, const QString&) {
            ++consentAsked;
            return true;
        });
        api.setProject("p1");
        auto r2 = api.send(req);
        QCOMPARE(r2.failureCode, std::string(sr::kUnconfirmedCode));
        QCOMPARE(p2->calls(), 0);
        QCOMPARE(consentAsked, 0);
        // a confirmation for another request is not this request's confirmation
        sr::Confirmation other;
        other.requestTextSha256 = sha256Hex(req.text + "x");
        req.rights = other;
        QCOMPARE(plain.send(req).failureCode, std::string(sr::kUnconfirmedCode));
        QCOMPARE(api.send(req).failureCode, std::string(sr::kUnconfirmedCode));
        QCOMPARE(p->calls() + p2->calls(), 0);
        // with this request's confirmation the adapter sends once
        sr::Confirmation mine;
        mine.requestTextSha256 = req.textSha256;
        req.rights = mine;
        QVERIFY(plain.send(req).failureCode != sr::kUnconfirmedCode);
        QCOMPARE(p->calls(), 1);
    }
};

MG_QTEST_MAIN(test_send_rights, TestSendRights)
#include "test_send_rights.moc"
