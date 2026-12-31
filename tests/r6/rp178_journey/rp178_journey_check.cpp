// MG-2721 (extends MG-828): backlog.r8_448.ac01. One person's session goes through the seven RP-178 fixes in order, on one song
// in one workspace: offer, markers, locks, validate, cancel, spend, promote. SOURCES.md names the feature and test behind each step.
// Every provider is scripted (protocol test, never a real model); no network, 0 USD. The studio window's texts aren't part of it.
//
// Usage: mg_core_tests rp178_journey_check WS_MCP_EXE WS_EXE CLI_EXE CORPUS_DIR WORK_DIR [--plant P1..P7]
// Without --plant: 7 lines "step <name>: ok", then "rp178_journey_check: OK". With --plant the one thing that feature put right is
// taken out of the journey; the check then says "plant P: OK" only when that step fails, for that reason, and no step before it.
#include "mg_test_main.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

#include "../../core_standalone/session_mode_fixture.h"
#include "../midi_fidelity/smf_builder.h"
#include "../provider_cancel/slow_provider.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/online_offer.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;

constexpr Tick kBar = 1920;
constexpr const char* kModel = "priced-model";
constexpr const char* kSession = "journey session";    // no limit: the cancelled request, the next one and the plan
constexpr const char* kLimited = "journey with limit";  // the spend step's session
constexpr std::int64_t kLimitMicros = 9000;             // one answer costs 6000 (0.006 USD); a second one doesn't fit

struct Plant {
    const char* id;
    const char* step;
    const char* detail;  // what the step must complain about; another failure doesn't count
};
constexpr Plant kPlants[] = {
    {"P1", "offer", "the offer is not as it was before"},
    {"P2", "markers", "the section markers are lost"},
    {"P3", "locks", "the first Piano refuses an edit"},
    {"P4", "validate", "the command and the tool differ"},
    {"P5", "cancel", "the next request was not answered"},
    {"P6", "spend", "a request over the limit was sent"},
    {"P7", "promote", "the person's edit on main is lost"},
};

std::string readBytes(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

ai::PriceTable prices() {
    ai::PriceTable t;
    for (const char* model : {kModel, "slow-model"}) {
        ai::ModelPrice p;
        p.model = model;
        p.inputPerMTok = 3.0;
        p.outputPerMTok = 15.0;
        (void)t.set(p);
    }
    return t;
}

// 1000 tokens in and 200 out: 0.006 USD at the prices above.
ai::StructuredResponse answer(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.isMock = true;
    r.text = std::move(text);
    r.model = kModel;
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.reported = true;
    r.usage.inputTokens = 1000;
    r.usage.outputTokens = 200;
    return r;
}

ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = kModel;
    r.system = "You are the lead composer. Answer with one JSON object.";
    r.turns = {{"user", "Plan the song.", {}, {}}};
    r.maxTokens = 400;
    return r;
}

// Plant P5: the cancel reaches the provider and nothing takes it back before the next request.
class StickyCancel : public r6test::ForwardingDecorator {
public:
    using ForwardingDecorator::ForwardingDecorator;
    void resetCancel() override {}
};

// Counts what reaches a scripted provider, and whether the song held a new record of this very request at that moment: exactly one
// row that wasn't there at an earlier request, and it is marked as going out. An older row doesn't count.
class CountingProvider : public r6test::ForwardingDecorator {
public:
    CountingProvider(ai::ModelProvider& inner, ws::WorkspaceStore& store, std::string label, std::set<std::string>& seen)
        : ForwardingDecorator(inner), store_(store), label_(std::move(label)), seen_(seen) {}
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++sends;
        const auto rows = ws::ProviderBudgetLedger(store_).attempts(label_);
        int added = 0, goingOut = 0;
        if (rows.ok())
            for (const auto& a : rows.value())
                if (seen_.insert(a.id.str()).second) {
                    ++added;
                    goingOut += a.state == ws::AttemptState::Dispatched;
                }
        if (added == 1 && goingOut == 1) ++recordedBefore;
        return ForwardingDecorator::send(r);
    }
    int sends = 0, recordedBefore = 0;

private:
    ws::WorkspaceStore& store_;
    std::string label_;
    std::set<std::string>& seen_;  // the rows of every earlier request of the journey
};

using Finding = std::tuple<std::string, std::string, std::int64_t>;  // code, severity, line
struct Verdict {
    bool ok = true;
    std::set<Finding> findings;
};
std::optional<Verdict> verdictOf(const Json& j) {
    if (!j.isObject() || !j.contains("ok") || !j["diagnostics"].isArray()) return std::nullopt;
    Verdict v;
    v.ok = j["ok"].asBool();
    for (const auto& d : j["diagnostics"].asArray()) v.findings.insert({d["code"].asString(), d["severity"].asString(), d["line"].asInt()});
    return v;
}

class Journey {
public:
    Journey(std::string wsMcp, std::string wsCli, std::string cli, fs::path corpus, fs::path work, std::string plant)
        : wsMcp_(std::move(wsMcp)), wsCli_(std::move(wsCli)), cli_(std::move(cli)), corpus_(std::move(corpus)), work_(std::move(work)),
          plant_(std::move(plant)) {}

    // Each step returns "" when the person sees what the feature promised, else what is wrong.
    std::vector<std::pair<std::string, std::function<std::string()>>> steps() {
        return {{"offer", [this] { return offer(); }},       {"markers", [this] { return markers(); }}, {"locks", [this] { return locks(); }},
                {"validate", [this] { return validate(); }}, {"cancel", [this] { return cancel(); }},   {"spend", [this] { return spend(); }},
                {"promote", [this] { return promote(); }}};
    }

private:
    bool planted(const char* id) const { return plant_ == id; }

    // MG-828: the person starts to connect and cancels; the offer is as it was and nothing may be contacted.
    std::string offer() {
        const ai::ProviderTarget claude{"claude@api.anthropic.com", ai::ProviderKind::Claude, true};
        ai::OnlineOfferPolicy policy;
        const auto before = policy.snapshot();
        const auto announced = policy.announcements().size();
        if (before.mode != ai::OfferMode::Offered) return "the session doesn't start with the offer";
        if (!policy.accept(claude).ok() || policy.mode() != ai::OfferMode::Accepted) return "the connection can't be started";
        if (!planted("P1") && !policy.withdraw(before).ok()) return "the cancel is refused";
        if (policy.mode() != before.mode || policy.choice() != before.choice || policy.target() || policy.announcements().size() != announced)
            return "the offer is not as it was before";
        if (policy.mayContact(claude, true).code != "offer.not_accepted") return "the provider may be contacted after the cancel";
        return {};
    }

    // MG-830: a MIDI file with two markers, a key change at bar 5 and two parts named Piano becomes the song on main.
    std::string markers() {
        using namespace mgtest_smf;
        std::vector<midi::RawEvent> low{mgtest_smf::text(0, 0x03, "Piano")}, high{mgtest_smf::text(0, 0x03, "Piano")};
        for (int bar = 0; bar < 8; ++bar) {
            const int root = bar < 4 ? 36 : 38;
            low.push_back(noteOn(bar * kBar, root, 90, 0));
            low.push_back(noteOff(bar * kBar + kBar, root, 0));
            high.push_back(noteOn(bar * kBar, root + 40, 80, 1));
            high.push_back(noteOff(bar * kBar + kBar, root + 40, 1));
        }
        const auto bytes = file({{marker(0, "intro"), keySig(0, 0, 0), marker(4 * kBar, "theme"), keySig(4 * kBar, 2, 0)}, low, high}, 8 * kBar);
        auto smf = midi::readSmf(bytes);
        if (!smf.ok()) return "the MIDI file can't be read: " + smf.error().message;
        if (planted("P2"))
            for (auto& t : smf.value().tracks) std::erase_if(t.events, [](const midi::RawEvent& e) { return e.isMeta() && e.metaType == 0x06; });
        midi::ImportReport report;
        auto song = midi::smfToComposition(smf.value(), report);
        if (!song.ok()) return "the MIDI file can't be imported: " + song.error().message;
        const Composition& c = song.value();
        const auto section = [&](std::size_t i, const char* label, int bar) {
            return c.sections[i].label == label && c.sections[i].startBar == bar && c.sections[i].bars == 4;
        };
        if (c.sections.size() != 2 || !section(0, "intro", 0) || !section(1, "theme", 4)) return "the section markers are lost";
        if (!(c.key == KeySignature{0, "major"}) || c.keyChanges.size() != 1 || c.keyChanges[0].bar != 4 ||
            !(c.keyChanges[0].key == KeySignature{2, "major"}))
            return "the key change at bar 5 is lost";
        if (c.tracks.size() != 2 || c.tracks[0].name != "Piano" || c.tracks[1].name != "Piano") return "the two parts aren't both named Piano";
        if (!report.warnings.empty()) return "the import warns: " + report.warnings.front().message;

        store_ = std::make_shared<ws::MemoryWorkspaceStore>();
        auto service = ws::WorkspaceService::create(*store_, "RP-178 journey");
        if (!service.ok()) return "no workspace: " + service.error().message;
        song_.emplace(std::move(service).take());
        auto person = ws::DocumentBridge::attach(*song_);
        if (!person.ok()) return "main can't be opened: " + person.error().message;
        main_.emplace(std::move(person).take());
        if (const auto r = main_->edit(c, "import"); !r.ok()) return "the song isn't stored: " + r.error().message;
        return {};
    }

    // MG-829: the person locks the second Piano; the first, of the same name, stays free.
    std::string locks() {
        Composition c = main_->score();
        const StableId second = c.tracks[1].id;
        for (auto& t : c.tracks)
            if (t.id == second || (planted("P3") && t.name == c.tracks[1].name)) t.locked = true;
        if (const auto r = main_->edit(c, "lock the second Piano"); !r.ok()) return "the lock is refused: " + r.error().message;
        if (const auto r = setVelocity(*main_, 0, 0, 101); !r.ok()) return "the first Piano refuses an edit: " + r.error().message;
        const auto refused = setVelocity(*main_, 1, 0, 101);
        if (refused.ok()) return "the locked second Piano takes an edit";
        if (refused.error().code != "ws.service.locked") return "the locked second Piano refuses for another reason: " + refused.error().code;
        const auto stored = song_->snapshot("main");
        if (!stored.ok()) return "main can't be read";
        lockedPiano_ = stored.value().envelope.score.tracks[1];
        lockedPianoText_ = savedTrack(stored.value().envelope.score, 1);
        if (!lockedPiano_->locked || lockedPiano_->id != second) return "the lock isn't on the second Piano";
        return {};
    }

    // MG-831: `midigenesis mgl validate` and mgl.validate of the workspace's own MCP host say the same about one plan with an error.
    std::string validate() {
        for (const std::string& exe : {wsMcp_, wsCli_, cli_}) {
            std::error_code ec;
            if (!fs::is_regular_file(exe, ec)) return "missing " + exe;
        }
        const fs::path source = corpus_ / "undef_theme.mgl", plan = work_ / "plan.mgl", folder = work_ / "host.mgworkspace";
        const std::string before = readBytes(source);
        if (before.empty()) return "missing " + source.string();
        std::ofstream(plan, std::ios::binary | std::ios::trunc) << before;

        const auto typed = platform::runCommand(cli_, {"mgl", "validate", plan.string(), "--json"}, {});
        const auto typedJson = Json::parse(typed.out);
        const auto fromCommand = typedJson.ok() ? verdictOf(typedJson.value()) : std::nullopt;
        if (!fromCommand) return "the command gives no verdict (exit " + std::to_string(typed.exitCode) + "): " + typed.err;

        const auto created = platform::runCommand(wsCli_, {"create", folder.string(), "--title", "RP-178 journey"}, {});
        if (created.exitCode != 0) return "midigenesis_ws can't create a workspace: " + created.err;
        Json args = Json::object(), params = Json::object(), call = Json::object();
        args["source"] = Json(planted("P4") ? "\n" + before : before);  // P4: the tool reads another text than the command
        params["name"] = Json("mgl.validate");
        params["arguments"] = args;
        call["jsonrpc"] = Json("2.0");
        call["id"] = Json(std::int64_t{2});
        call["method"] = Json("tools/call");
        call["params"] = params;
        platform::CommandOptions opt;
        opt.stdinText = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\",\"capabilities\":{},"
                        "\"clientInfo\":{\"name\":\"rp178_journey_check\",\"version\":\"1\"}}}\n"
                        "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n" +
                        call.dump() + "\n";
        const auto host = platform::runCommand(wsMcp_, {"--workspace", folder.string()}, opt);
        std::optional<Verdict> fromTool;
        std::istringstream in(host.out);
        for (std::string line; std::getline(in, line);) {
            const auto j = Json::parse(line);
            if (j.ok() && j.value().isObject() && j.value()["id"].isNumber() && j.value()["id"].asInt() == 2)
                fromTool = verdictOf(j.value()["result"]["structuredContent"]);
        }
        if (!fromTool) return "the tool gives no verdict (exit " + std::to_string(host.exitCode) + "): " + host.err;

        // The plan has to have an error on a line, or two empty answers would agree.
        const auto& f = fromCommand->findings;
        if (fromCommand->ok || typed.exitCode == 0 || std::none_of(f.begin(), f.end(), [](const Finding& x) { return std::get<2>(x) > 0; }))
            return "the command finds no error on a line of the plan";
        if (fromTool->ok != fromCommand->ok || fromTool->findings != f) return "the command and the tool differ";
        if (readBytes(source) != before) return "the source plan was changed";
        return {};
    }

    // MG-832: one request is cancelled while it waits; the next one is sent and answered, and nothing is sent again.
    std::string cancel() {
        r6test::SlowScriptedProvider slow(30000);
        StickyCancel sticky(slow);
        CountingProvider counted(planted("P5") ? static_cast<ai::ModelProvider&>(sticky) : slow, *store_, kSession, seenRows_);
        ws::OpenOnUseBudgetPort port(opener(), kSession);
        ws::PersistentBudgetProvider recorded(counted, port, {kSession, "critic", "mock", "slow-model"}, prices());
        ai::BudgetedProvider provider(recorded, {}, prices());

        ai::StructuredResponse first;
        std::thread sender([&] { first = provider.send(r6test::slowRequest()); });
        const bool waiting = slow.waitInFlight(20000);
        provider.cancel();
        sender.join();

        std::atomic<bool> answered{false};
        std::thread releaser([&] {
            while (!answered && !slow.waitInFlight(50)) {}
            if (!answered) slow.release();
        });
        const auto second = provider.send(r6test::slowRequest());
        answered = true;
        releaser.join();
        sends_ += counted.sends;
        recordedBefore_ += counted.recordedBefore;
        if (!waiting) return "the first request never reached the provider";
        if (first.ok || first.failure.kind != ai::FailureKind::Cancelled) return "the first request wasn't cancelled";
        if (!second.ok) return "the next request was not answered: " + second.failure.message;
        if (slow.sends() != 2) return std::to_string(slow.sends()) + " requests were sent instead of 2";
        return {};
    }

    // MG-833: the first request of a role is recorded before it goes out; the second one doesn't fit the session's limit and stays here.
    std::string spend() {
        ai::ScriptedModelProvider mock("scripted", r6test::slowCaps(), {answer(R"({"commentary":"One."})"), answer(R"({"commentary":"Two."})")});
        CountingProvider counted(mock, *store_, kLimited, seenRows_);
        ws::BudgetLimitValues limit;
        if (!planted("P6")) limit.maxCostMicros = kLimitMicros;
        ws::OpenOnUseBudgetPort port(opener(), kLimited, limit);
        ws::PersistentBudgetProvider recorded(counted, port, {kLimited, "composer_session", "mock", kModel}, prices());
        orch::ProviderBudget calls;
        calls.maxCalls = 1;
        calls.maxOutputTokens = 400;
        orch::Provenance who;
        who.role = "lead_composer";
        const auto first = orch::askProvider(recorded, request(), calls, who);
        const auto second = recorded.send(request());
        sends_ += counted.sends;
        recordedBefore_ += counted.recordedBefore;
        if (!first.ok) return "the request within the limit fails: " + first.failure;
        if (counted.sends > 1 || second.ok) return "a request over the limit was sent";
        if (second.failure.kind != ai::FailureKind::LimitExceeded || second.failure.code != "budget.persistent_refused")
            return "the request over the limit is refused for another reason: " + second.failure.code;
        const auto rows = ws::ProviderBudgetLedger(*store_).attempts(kLimited);
        if (!rows.ok() || rows.value().size() != 1) return "the song doesn't hold one record of the one request";
        const auto& a = rows.value().front();
        if (a.state != ws::AttemptState::Completed || a.role != "lead_composer" || !a.costMicros || *a.costMicros != 6000)
            return "the record doesn't name the role, the end and the cost of the request";
        return {};
    }

    // MG-834: the draft and main both changed; the promotion keeps both. An offline proposal is approved as the offline engine's.
    std::string promote() {
        auto& ids = ws::processIdGenerator();
        if (const auto r = song_->createBranch("draft-journey", ws::BranchKind::Draft, "main", ws::Actor::user()); !r.ok())
            return "no draft: " + r.error().message;
        orch::SessionService sessions(*store_, ids, mgtest::StepClock{});
        const auto plan = orch::planSongDag({{"intro", 1, 4}, {"theme", 5, 8}});
        if (!plan.ok()) return "no session plan: " + plan.error().message;
        const auto session = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-journey", plan.value());
        if (!session.ok()) return "no session: " + session.error().message;
        auto draft = ws::DocumentBridge::attach(*song_, "draft-journey");
        if (!draft.ok()) return "the draft can't be opened: " + draft.error().message;
        if (const auto r = setVelocity(draft.value(), 0, 5, 61); !r.ok()) return "the draft refuses an edit: " + r.error().message;
        if (setVelocity(draft.value(), 1, 5, 61).ok()) return "the locked second Piano takes an edit on the draft";
        if (const auto r = setVelocity(*main_, 0, 1, 77); !r.ok()) return "main refuses the person's edit: " + r.error().message;

        orch::PromotionSummary summary;
        if (planted("P7")) {
            if (const auto r = main_->edit(draft.value().score(), "the draft's head on main"); !r.ok()) return "the plant can't be made: " + r.error().message;
        } else {
            const auto view = sessions.load(session.value());
            if (!view.ok()) return "the session can't be read: " + view.error().message;
            const auto done = orch::promoteDraft(*song_, ids, ws::UtcTime{1700000500000}, view.value(), *main_, orch::TaskActor::user(), "take the draft",
                                                 "collab", &summary);
            if (!done.ok()) return "the promotion is refused: " + done.error().code + ": " + done.error().message;
        }
        auto stored = song_->snapshot("main");
        if (!stored.ok()) return "main can't be read";
        const auto& notes = stored.value().envelope.score.tracks[0].notes;
        if (notes[1].velocity != 77) return "the person's edit on main is lost";
        if (notes[5].velocity != 61) return "the draft's edit is lost";
        if (summary.fastForward) return "the promotion says main hadn't moved";

        std::string error;
        const auto author = offlineAuthor(error);
        if (!author) return error;
        auto person = ws::DocumentBridge::attach(*song_);
        if (!person.ok()) return "main can't be opened: " + person.error().message;
        Composition proposal = person.value().score();
        proposal.tracks[0].notes[2].velocity = 55;
        const std::string token(person.value().token());
        const auto approved =
            person.value().approve(proposal, token, "approve", std::nullopt, orch::approvalProviderRef(*author, "claude", "session-model"));
        if (!approved.ok()) return "the approval is refused: " + approved.error().message;
        const auto about = song_->revisionMetadata(approved.value().revision.str());
        if (!about.ok() || !about.value().provider || about.value().provider->profile != "offline" || about.value().provider->model != "offline-engine")
            return "the approved change isn't recorded as the offline engine's";

        // The whole session: the locked part is as it was, and the song holds a record of every request that was sent, made before it.
        stored = song_->snapshot("main");
        if (!stored.ok() || !(stored.value().envelope.score.tracks[1] == *lockedPiano_)) return "the locked second Piano changed";
        if (lockedPianoText_.empty() || savedTrack(stored.value().envelope.score, 1) != lockedPianoText_)
            return "the locked second Piano is saved with other bytes";
        std::size_t rows = 0;
        for (const char* label : {kSession, kLimited}) {
            const auto r = ws::ProviderBudgetLedger(*store_).attempts(label);
            if (!r.ok()) return std::string("no records of ") + label;
            rows += r.value().size();
        }
        if (sends_ != 4 || recordedBefore_ != sends_ || rows != static_cast<std::size_t>(sends_))
            return std::to_string(sends_) + " requests sent (4 expected), " + std::to_string(recordedBefore_) + " recorded before, " +
                   std::to_string(rows) + " records";
        return {};
    }

    // The author of a proposal that a session with a provider made after its one provider call was spent.
    std::optional<orch::ProposalAuthor> offlineAuthor(std::string& error) {
        const auto parsed = mgl::parseText(
            "MGL 1\nCOMPOSITION \"Journey\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
            "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
            "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n");
        error = "the session's plan doesn't compile";
        if (!parsed.ok()) return std::nullopt;
        mgl::Project project;
        project.plan = *parsed.document;
        const auto compiled = mgl::compile(project.plan);
        if (!compiled.ok()) return std::nullopt;
        project.score = *compiled.composition;
        auto state = orch::CompositionState::create(std::move(project));
        if (!state.ok()) return std::nullopt;

        ai::ScriptedModelProvider mock(
            "scripted", r6test::slowCaps(),
            {answer(R"({"form":[{"type":"intro","weight":1},{"type":"verse","weight":2},{"type":"chorus","weight":2},{"type":"outro","weight":1}],)"
                    R"("energy_shape":"arch","narrative":["Opens quietly.","States the idea.","Lifts the hook.","Settles."]})")});
        CountingProvider counted(mock, *store_, kSession, seenRows_);
        ws::OpenOnUseBudgetPort port(opener(), kSession);
        ws::PersistentBudgetProvider recorded(counted, port, {kSession, "composer_session", "mock", kModel}, prices());
        orch::SessionConfig cfg;
        orch::CompositionBrief brief;
        brief.genre = "pop";
        brief.durationSeconds = 40;
        cfg.brief = brief;
        cfg.provider = &recorded;
        cfg.model = kModel;
        cfg.budget.providerCallsPerSession = 1;
        orch::Coordinator session(*state.state, cfg);
        session.run();
        error = "the session's plan isn't the provider's";
        std::string planId, pendingId, base;
        for (const auto& p : session.proposals())
            if (p.role == orch::kLeadComposerRole && p.author.kind == orch::ProposalAuthorKind::Provider) {
                planId = p.id;
                pendingId = p.pendingId;
            }
        for (const auto& p : state.state->pending())
            if (p.id == pendingId) base = p.baseRevision;
        if (planId.empty() || !state.state->approve({pendingId, base, orch::kUserAuthor}).ok()) return std::nullopt;
        session.run();
        sends_ += counted.sends;
        recordedBefore_ += counted.recordedBefore;
        error = "the session makes no proposal after its provider call is spent";
        std::optional<orch::ProposalAuthor> author;
        for (const auto& p : session.proposals())
            if (p.id != planId) author = p.author;
        return author;
    }

    ws::OpenOnUseBudgetPort::StoreOpener opener() const {
        return [store = store_]() -> Result<std::shared_ptr<ws::WorkspaceStore>> { return std::shared_ptr<ws::WorkspaceStore>(store); };
    }
    // The track as the song file holds it.
    static std::string savedTrack(const Composition& c, std::size_t track) { return toJson(c)["tracks"].asArray().at(track).dump(); }
    static Result<ws::CommitResult> setVelocity(ws::DocumentBridge& bridge, std::size_t track, std::size_t note, int velocity) {
        Composition c = bridge.score();
        c.tracks[track].notes[note].velocity = velocity;
        return bridge.edit(c, "velocity");
    }

    std::string wsMcp_, wsCli_, cli_;
    fs::path corpus_, work_;
    std::string plant_;
    std::shared_ptr<ws::MemoryWorkspaceStore> store_;  // the one workspace; every step after the import works on it
    std::optional<ws::WorkspaceService> song_;
    std::optional<ws::DocumentBridge> main_;
    std::optional<Track> lockedPiano_;  // as stored at the end of the step locks
    std::string lockedPianoText_;       // the same, as the song file holds it
    std::set<std::string> seenRows_;    // the request records seen at a send so far
    int sends_ = 0, recordedBefore_ = 0;
};
}  // namespace

MG_TEST_MAIN_ARGS(rp178_journey_check, int argc, char** argv) {
    const std::string plantId = argc == 8 && std::string(argv[6]) == "--plant" ? argv[7] : "";
    const Plant* plant = nullptr;
    for (const Plant& p : kPlants)
        if (plantId == p.id) plant = &p;
    if (argc != 6 && !plant) {
        std::fprintf(stderr, "usage: rp178_journey_check WS_MCP_EXE WS_EXE CLI_EXE CORPUS_DIR WORK_DIR [--plant P1..P7]\n");
        return 2;
    }
    const fs::path work = argv[5];
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    Journey journey(argv[1], argv[2], argv[3], argv[4], work, plantId);
    for (const auto& [name, step] : journey.steps()) {
        const std::string wrong = step();
        std::printf("step %s: %s\n", name.c_str(), wrong.empty() ? "ok" : ("FAIL " + wrong).c_str());
        std::fflush(stdout);
        if (wrong.empty()) continue;
        if (!plant || name != plant->step || wrong.rfind(plant->detail, 0) != 0) return 1;
        std::printf("rp178_journey_check plant %s: OK\n", plant->id);
        return 0;
    }
    if (plant) {
        std::printf("rp178_journey_check plant %s: FAIL no step noticed it\n", plant->id);
        return 1;
    }
    std::puts("rp178_journey_check: OK");
    return 0;
}
