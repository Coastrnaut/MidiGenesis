// Resumable role tool loops (MG-611 follow-up). See include/midigenesis/orchestration/durable_role_loops.h.
#include "midigenesis/orchestration/durable_role_loops.h"

#include <algorithm>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <utility>

#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/task_dag.h"

namespace mg::orch {

namespace {

ai::ToolLoopResult loopFailure(const std::string& code, const std::string& message) {
    ai::ToolLoopResult r;
    r.ok = false;
    const bool policy = code == "toolloop.decision_needed" || code == kNoPlaceCode || code == kAskAgainCode || code == kNoCallsLeftCode;
    const auto kind = code == kRunLimitCode ? ai::FailureKind::LimitExceeded : policy ? ai::FailureKind::PolicyRefused : ai::FailureKind::InvalidRequest;
    r.failure = ai::makeFailure(kind, code, message);
    return r;
}

constexpr const char* kAnswerSessionBrief = "AI answers of the Session tab";

bool hasTaskOf(const SessionView& view, std::string_view role) {
    return std::any_of(view.tasks.begin(), view.tasks.end(), [&](const auto& t) { return t.assignment.role == role || t.record.role == role; });
}

// MG-5313: a session as one reader finds it. When not everything could be read that is the reason, and not the error that followed from it.
Result<SessionView> loadWhole(ws::StoreReader& reader, const ws::SessionId& session) {
    auto view = loadSessionFrom(reader, session);
    if (auto s = reader.whole(); !s.ok()) return s.error();
    return view;
}

PlannedTask answersOf(const std::string& role) { return {std::string(kAnswerTaskPrefix) + role, TaskKind::Review, TaskRegion::wholeSong(), role, {}}; }

}  // namespace

LoopTaskResolver sessionRoleTask(ws::SessionId session) {
    return [session](ws::WorkspaceStore& store, std::string_view role) -> Result<std::optional<ws::TaskId>> {
        auto reader = store.read();
        if (!reader.ok()) return reader.error();
        auto view = loadWhole(*reader.value(), session);
        if (!view.ok()) return view.error();
        for (const auto& t : view.value().tasks)
            if (t.assignment.role == role || t.record.role == role) return std::optional<ws::TaskId>(t.record.id);
        return std::optional<ws::TaskId>{};
    };
}

std::vector<std::string> rolesWithoutRecord(ws::WorkspaceStore& store, const ws::SessionId& session, std::string_view runId,
                                            const std::vector<std::string>& roles) {
    const auto taskFor = sessionRoleTask(session);
    std::vector<std::string> out;
    for (const auto& role : roles) {
        const auto found = taskFor(store, role);
        const auto task = found.ok() ? found.value() : std::nullopt;
        const auto known = [&](bool tools) {
            const auto first = ws::loopStatus(store, *task, roleLoopId(runId, role, 1, 1, tools));
            return first.ok() && first.value().status != ws::LoopStatus::NotStarted;
        };
        if (!task || (!known(true) && !known(false))) out.push_back(role);
    }
    return out;
}

Status ensureRoleTasks(ws::WorkspaceStore& store, const ws::SessionId& session, const std::vector<std::string>& roles) {
    SessionService sessions(store);
    auto view = [&]() -> Result<SessionView> {
        auto reader = store.read();
        if (!reader.ok()) return reader.error();
        return loadWhole(*reader.value(), session);
    }();
    if (!view.ok()) return view.error();
    for (const auto& role : roles)
        if (!hasTaskOf(view.value(), role))
            if (auto added = sessions.addTask(session, answersOf(role), 1, TaskActor::systemActor()); !added.ok()) return added.error();
    return okStatus();
}

Result<ws::SessionId> answerSession(ws::WorkspaceStore& store, std::string_view branch, const std::vector<std::string>& roles) {
    SessionService sessions(store);
    std::optional<ws::SessionId> had;
    {  // MG-5313: one reader, and nothing is made while a session with places may stand in the part that can't be read
        auto r = store.read();
        if (!r.ok()) return r.error();
        const auto all = r.value()->sessions();
        if (!all.ok()) return all.error();
        const auto known = r.value()->branches();
        if (!known.ok()) return known.error();
        std::string id(branch);  // the caller gives a name or an id
        for (const auto& b : known.value())
            if (b.name == branch) id = b.id.str();
        for (auto rec = all.value().rbegin(); rec != all.value().rend() && !had; ++rec) {  // the newest first
            if (rec->status != ws::SessionStatus::Active || rec->branch.str() != id) continue;
            auto view = loadWhole(*r.value(), rec->id);
            if (!view.ok()) return view.error();
            if (view.value().brief == kAnswerSessionBrief) had = rec->id;
        }
        if (auto s = r.value()->whole(); !s.ok()) return s.error();
    }
    if (had) {
        if (auto s = ensureRoleTasks(store, *had, roles); !s.ok()) return s.error();
        return *had;
    }
    TaskGraph graph;
    for (const auto& role : roles)
        if (auto s = graph.addTask(answersOf(role)); !s.ok()) return s.error();
    DurableSessionConfig cfg;
    cfg.mode = ws::SessionMode::Guided;
    cfg.branch = std::string(branch);
    cfg.brief = kAnswerSessionBrief;
    auto made = sessions.create(cfg, graph, TaskActor::systemActor());
    if (!made.ok()) return made.error();
    return made.value().record.id;
}

bool validRoleLoopRunId(std::string_view runId) {
    return !runId.empty() && runId.size() <= kMaxRoleLoopRunIdBytes &&
           std::all_of(runId.begin(), runId.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); });
}

std::string roleLoopId(std::string_view runId, std::string_view role, int attempt, int generation, bool tools) {
    std::string r;
    for (char c : role) {
        const char l = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
        r.push_back(((l >= 'a' && l <= 'z') || (l >= '0' && l <= '9') || l == '_') ? l : '_');
    }
    if (r.empty()) r = "role";
    std::string tail = "-" + std::to_string(std::max(1, attempt));
    if (generation > 1) tail += "-g" + std::to_string(generation);
    const std::size_t room = ws::kMaxLoopIdBytes - std::min(ws::kMaxLoopIdBytes, runId.size() + 1 + tail.size());
    if (r.size() > room) r.resize(room);
    return std::string(runId) + (tools ? "-" : "_") + r + tail;
}

namespace {
// Where the "-gN" of a later generation starts; npos: a first generation (a role's own name may hold "-g").
std::size_t generationAt(const std::string& loop) {
    const auto g = loop.rfind("-g");
    return g != std::string::npos && g + 2 < loop.size() &&
                   std::all_of(loop.begin() + static_cast<std::ptrdiff_t>(g + 2), loop.end(), [](char c) { return c >= '0' && c <= '9'; })
               ? g
               : std::string::npos;
}
// Is `loop` a record of this run: "<run>-..." (a tool loop) or "<run>_..." (MG-4749: a request without tools)?
bool ofRun(const std::string& loop, std::string_view run) {
    return loop.size() > run.size() && loop.compare(0, run.size(), run) == 0 && (loop[run.size()] == '-' || loop[run.size()] == '_');
}
// The role and the attempt of a record. Requests with and without tools, and later generations, are other settings of the same one.
std::string sameRequest(const std::string& loop, std::string_view run) { return loop.substr(run.size() + 1, generationAt(loop) - run.size() - 1); }

// MG-4765 (ruling 412): everything that one attempt of a role sent in this run, with tools and without, in the order in which it began.
Result<std::vector<ws::LoopInfo>> generationsOf(ws::WorkspaceStore& store, const ws::TaskId& task, std::string_view run, std::string_view role, int attempt) {
    using R = Result<std::vector<ws::LoopInfo>>;
    std::vector<ws::LoopInfo> had;
    for (const bool tools : {true, false})
        for (int g = 1; g <= kMaxRoleLoopGenerations; ++g) {
            auto info = ws::loopStatus(store, task, roleLoopId(run, role, attempt, g, tools));
            if (!info.ok()) return info.error();
            if (info.value().status == ws::LoopStatus::NotStarted) break;
            had.push_back(std::move(info).take());
        }
    std::stable_sort(had.begin(), had.end(), [](const auto& a, const auto& b) { return a.started < b.started; });
    return R(std::move(had));
}
}  // namespace

bool loopOfRole(std::string_view run, std::string_view role, const std::string& loop) {
    if (!ofRun(loop, run)) return false;
    const std::string mine = sameRequest(loop, run);
    return mine == sameRequest(roleLoopId(run, role, 1), run) || mine == sameRequest(roleLoopId(run, role, 2), run);
}

std::shared_ptr<ai::ModelProvider> storedAnswersOnly(bool mock) {
    class Stored final : public ai::ModelProvider {
    public:
        explicit Stored(bool mock) : mock_(mock) {}
        std::string name() const override { return "stored answers"; }
        bool isMock() const override { return mock_; }
        ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
        void cancel() override {}
        ai::StructuredResponse send(const ai::StructuredRequest&) override {
            return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::PolicyRefused, kNoCallsLeftCode, "the role is offline by its saved settings; nothing was sent"));
        }

    private:
        bool mock_;
    };
    return std::make_shared<Stored>(mock);
}

ToolLoopRunner durableRoleLoopRunner(DurableRoleLoopConfig cfg) {
    struct Counters {
        std::mutex mutex;
        std::map<std::string, int, std::less<>> byRole;
        int notRecorded = 0;  // requests of a model that doesn't charge, in a song without a place for its answers
    };
    auto counters = std::make_shared<Counters>();
    if (!cfg.recompute) {
        const std::string propose = songToolProviderName(kSessionProposeTool);
        cfg.recompute = [propose](std::string_view tool) { return tool == propose; };
    }
    auto shared = std::make_shared<const DurableRoleLoopConfig>(std::move(cfg));
    return [shared, counters](std::string_view role, ai::ModelProvider& provider, const ai::StructuredRequest& req,
                              const std::vector<ai::ClientTool>& tools, const ai::ToolLoopOptions& opts) -> ai::ToolLoopResult {
        int attempt = 0;
        {
            std::lock_guard<std::mutex> lock(counters->mutex);
            attempt = ++counters->byRole[std::string(role)];
        }
        const DurableRoleLoopConfig& c = *shared;
        const auto roleSpent = [](const std::string& calls) { return loopFailure(kNoCallsLeftCode, "the role's " + calls + " of this run are used up; nothing was sent"); };
        const auto noneLeft = [] { return loopFailure(kRunLimitCode, "the run's limit leaves no request; nothing was sent"); };
        const auto setOffline = [] { return loopFailure(kNoCallsLeftCode, "the role is offline by its saved settings; nothing was sent"); };  // MG-1313
        auto inMemory = [&] {
            if (opts.storedOnly) return setOffline();
            if (ai::mayCharge(provider))  // MG-4749
                return loopFailure(kNoPlaceCode, "the song has no place to keep this answer, so nothing was sent");
            std::unique_lock<std::mutex> lock(counters->mutex);
            if (opts.runCallLimit && *opts.runCallLimit <= counters->notRecorded) return noneLeft();
            if (opts.newCallLimit && *opts.newCallLimit <= 0) return roleSpent("calls");
            lock.unlock();
            auto r = ai::runToolLoop(provider, req, tools, opts);
            lock.lock();
            counters->notRecorded += r.providerCalls;
            return r;
        };
        // MG-5313: nobody can tell what was sent for the role, so nothing is sent, also when the model doesn't charge. The run is told.
        const auto unread = [&c](const Error& e) {
            if (c.onUnread) c.onUnread(e);
            return loopFailure(e.code, e.message);
        };
        const auto cantBeRead = [&unread](const Error& e) { return e.code == ws::kPartReadCode ? unread(e) : loopFailure(e.code, e.message); };
        if (!c.openStore || !c.taskFor || !validRoleLoopRunId(c.runId)) return inMemory();
        auto opened = c.openStore();  // this loop's thread gets its own connection
        if (!opened.ok() || !opened.value()) {
            if (ai::mayCharge(provider)) return inMemory();  // refused there, as before
            return unread(opened.ok() ? Error{"ws.store.unavailable", "the song file is not open"} : opened.error());
        }
        ws::WorkspaceStore& store = *opened.value();
        const auto place = c.taskFor(store, role);
        if (!place.ok()) return unread(place.error());
        const auto& task = place.value();
        if (!task) return inMemory();
        ws::DurableLoopOptions o;
        o.loop = opts;
        // Every composer tool keeps its effects in this run's memory (reads over an immutable snapshot; the propose tool
        // stages into this run's role session), so a started tool without a saved result may run again on resume.
        o.rerunSafe = [](std::string_view) { return true; };
        o.recompute = c.recompute;
        const int asksNow = std::clamp(opts.maxIterations, 1, 32);
        o.maxSends = asksNow;  // earlier runs' sends count against the role's call budget
        o.recordLimit = c.recordLimit;
        o.asked = c.asked;
        o.unnamedAnswersBy = c.unnamedAnswersBy;
        o.openWithoutAnswer = c.resumed;
        // MG-4765 (ruling 412): everything that the role sent in this run, whichever settings it was sent with, is read before anything is
        // sent. A generation is one request; the settings can also go back to an earlier one.
        auto stored = generationsOf(store, *task, c.runId, role, attempt);
        if (!stored.ok()) return cantBeRead(stored.error());
        const std::vector<ws::LoopInfo> had = std::move(stored).take();
        if (opts.storedOnly) {  // MG-1313: the newest review that came to its end, or else the newest answered part of one
            auto best = had.end();
            int sent = 0;
            for (auto l = had.begin(); l != had.end(); ++l) {
                sent += l->countedSends;
                if (l->turnsAnswered == 0 || l->finishCode == "toolloop.abandoned") continue;
                if (best == had.end() || l->status == ws::LoopStatus::FinishedOk || best->status != ws::LoopStatus::FinishedOk) best = l;
            }
            if (best == had.end()) return setOffline();
            o.anyRequest = true;
            o.beforeNewSend = [setOffline]() -> std::optional<ai::ProviderFailure> { return setOffline().failure; };
            auto r = ws::runDurableToolLoop(store, *task, best->loop, provider, req, tools, o);
            if (!r.ok()) return cantBeRead(r.error());
            if (c.observe) c.observe(role, best->loop, r.value());
            r.value().result.earlierCalls = std::max(0, sent - r.value().replayedTurns);
            return r.value().result;
        }
        const std::string digest = ws::loopRequestDigest(req, tools);
        const auto fit = std::find_if(had.begin(), had.end(), [&](const ws::LoopInfo& l) { return l.requestDigest == digest; });
        const bool isNew = fit == had.end();
        const bool complete = !isNew && fit->status == ws::LoopStatus::FinishedOk;  // its stored answers are used; nothing is sent
        RoleAskedAgain before{std::string(role)};
        int used = 0;           // by the other generations
        bool newerSend = false;  // another generation sent something after this one
        for (auto l = had.begin(); l != had.end(); ++l) {
            if (l == fit) continue;
            const bool waits = l->status == ws::LoopStatus::DecisionNeeded;
            const bool retry = (waits || l->failedTurn) && c.retryChosen && c.retryChosen(l->loop);
            used += l->countedSends;
            before.answered = before.answered || l->turnsAnswered > 0;
            before.withoutAnswer = before.withoutAnswer || l->unansweredSends > (retry ? 1 : 0);
            newerSend = newerSend || isNew || l->lastSend > fit->lastSend;
            if (complete) continue;
            if (l->finishCode == "toolloop.abandoned")  // the person's decision holds for the changed request too
                return loopFailure("toolloop.abandoned", "the person abandoned this loop; nothing was sent");
            if (waits && !retry)
                return loopFailure("toolloop.decision_needed", "loop '" + l->loop + "' waits for your decision about a turn whose answer was lost; nothing was sent");
        }
        if (isNew && static_cast<int>(had.size()) >= kMaxRoleLoopGenerations)
            return loopFailure("ws.toolloop.changed", "the role's request changed too often in this run; nothing was sent");
        const int own = isNew ? 0 : fit->countedSends;
        // The run's limit, also when the role has calls left. Counted from the records: they hold the requests of the roles that come later, too.
        int free = 0;
        const bool retried = std::any_of(had.begin(), had.end(), [&](const ws::LoopInfo& l) {
            return (l.retryAgreed || (c.retryChosen && c.retryChosen(l.loop))) &&
                   std::none_of(had.begin(), had.end(), [&](const ws::LoopInfo& o) { return o.lastSend > l.lastSend; });  // not used yet
        });
        const int roleFree = std::max(opts.newCallLimit.value_or(32), retried ? 1 : 0);  // the person's "Retry" allows the one request
        if (opts.runCallLimit && !complete) {
            const auto sent = runSends(store, c.runId);
            if (!sent.ok()) return cantBeRead(sent.error());
            free = std::max(0, *opts.runCallLimit - sent.value().counted);
        }
        const bool runSpent = opts.runCallLimit && free == 0;
        if (isNew && runSpent) return noneLeft();
        const int most = opts.runCallLimit && !had.empty() ? std::clamp(std::max(asksNow, had.front().maxIterations), 1, 32) : asksNow;
        // Every stored answer is used, however few requests the run has left (a stored loop keeps its own number of turns); only new ones are limited.
        if (opts.runCallLimit) o.maxSends = std::clamp(own + std::min(free, roleFree), 0, most);
        o.beforeNewSend = [&noneLeft, &roleSpent, runSpent, roleFree]() -> std::optional<ai::ProviderFailure> {
            if (runSpent) return noneLeft().failure;
            if (roleFree == 0) return roleSpent("calls").failure;
            return std::nullopt;
        };
        if (had.size() > (isNew ? 0u : 1u)) {
            const int limit = had.front().maxIterations;  // the one that the role's first request was started with
            before.callsLeft = std::min(std::max(0, limit - used - own), roleFree);
            o.maxSends = std::clamp(limit - used, 0, *o.maxSends);
            if (isNew) o.loop.maxIterations = std::max(1, *o.maxSends);
            o.beforeNewSend = [&c, &noneLeft, &roleSpent, runSpent, before, limit, newerSend]() -> std::optional<ai::ProviderFailure> {
                if (runSpent) return noneLeft().failure;
                const bool ask = newerSend && (before.answered || before.withoutAnswer);
                const bool yes = (!ask && before.callsLeft > 0) || !c.mayAskAgain || c.mayAskAgain(before);
                if (before.callsLeft == 0)
                    return roleSpent(std::to_string(limit) + " call(s)").failure;
                if (!yes) return loopFailure(kAskAgainCode, "the role was asked before with another request; nothing was sent").failure;
                return std::nullopt;
            };
            if (isNew) {  // before the new generation is recorded
                if (const auto no = o.beforeNewSend()) {
                    ai::ToolLoopResult r;
                    r.failure = *no;
                    r.earlierCalls = used;
                    return r;
                }
                o.beforeNewSend = {};
            }
        }
        const auto alike = std::count_if(had.begin(), had.end(), [&](const ws::LoopInfo& l) { return (l.loop[c.runId.size()] == '-') == !tools.empty(); });
        const std::string id = isNew ? roleLoopId(c.runId, role, attempt, static_cast<int>(alike) + 1, !tools.empty()) : fit->loop;
        auto r = ws::runDurableToolLoop(store, *task, id, provider, req, tools, o);
        if (!r.ok()) return cantBeRead(r.error());
        if (c.observe) c.observe(role, id, r.value());
        if (c.onNotRecorded && r.value().result.failure.code == "toolloop.record") {
            const auto& answer = r.value().result.unrecordedAnswer;
            c.onNotRecorded({std::string(role), r.value().replyNotRecorded, answer ? ai::answerForThePerson(*answer) : std::string(),
                             answer && answer->ok && tools.empty()});
        }
        r.value().result.earlierCalls = used + std::max(0, own - r.value().replayedTurns);
        return r.value().result;
    };
}

ai::StructuredResponse sendRecorded(const ToolLoopRunner& runner, std::string_view role, ai::ModelProvider& provider,
                                    const ai::StructuredRequest& req, std::function<bool()> mayGoOn, std::optional<int> runCallLimit,
                                    std::optional<int> newCallLimit, bool storedOnly) {
    // Keeps the whole answer of a request that is sent. No tool is offered, so a model without tool use will do.
    class KeepsAnswer final : public ai::ModelProvider {
    public:
        explicit KeepsAnswer(ai::ModelProvider& p) : p_(p) {}
        std::string name() const override { return p_.name(); }
        bool isMock() const override { return p_.isMock(); }
        ai::ProviderCapabilities capabilities() const override {
            auto c = p_.capabilities();
            c.toolUse = true;
            return c;
        }
        std::optional<ai::ProviderFailure> refusalBeforeSend(const ai::StructuredRequest& r) const override { return p_.refusalBeforeSend(r); }
        void cancel() override { p_.cancel(); }
        void resetCancel() override { p_.resetCancel(); }
        bool sharesTrackNames() const override { return p_.sharesTrackNames(); }
        ai::StructuredResponse send(const ai::StructuredRequest& r) override {
            answer = p_.send(r);
            return *answer;
        }
        std::optional<ai::StructuredResponse> answer;

    private:
        ai::ModelProvider& p_;
    } once(provider);
    ai::ToolLoopOptions opts;
    opts.maxIterations = 2;  // one request, and one more only when the person decides to repeat a lost one
    opts.mayTakeTurn = std::move(mayGoOn);
    opts.runCallLimit = runCallLimit;
    opts.newCallLimit = newCallLimit;
    opts.storedOnly = storedOnly;
    const ai::ToolLoopResult r = runner(role, once, req, {}, opts);
    if (once.answer && !storedOnly) {  // MG-1313: with stored answers only, nothing is sent; a refused try is not the answer
        once.answer->earlierCalls = r.earlierCalls;
        once.answer->heldInRecord = r.lastAnswer.held;
        return *once.answer;
    }
    ai::StructuredResponse out;  // answered in an earlier part of this run, or refused before sending
    out.ok = r.ok;
    out.providerName = provider.name();
    out.text = r.text;
    out.stopReason = r.stopReason;
    out.stopReasonRaw = r.stopReasonRaw;
    out.usage = r.usage;
    out.failure = r.failure;
    if (!r.ok) out.refusedText = r.lastAnswer.text;  // MG-5293
    out.heldInRecord = r.lastAnswer.held;
    out.answeredBy = r.answeredBy;
    out.earlierCalls = std::max(0, r.earlierCalls - (r.replayedTurns > 0 ? 0 : 1));  // the caller counts one call itself
    return out;
}

Result<std::vector<RoleAskedAgain>> rolesAskedAgain(mgl::Project song, SessionConfig config, DurableRoleLoopConfig loops) {
    using R = Result<std::vector<RoleAskedAgain>>;
    // Stands for the model of the run: the same abilities, so the same requests, and nothing leaves.
    class SendsNothing final : public ai::ModelProvider {
    public:
        explicit SendsNothing(ai::ModelProvider& p) : p_(p) {}
        std::string name() const override { return p_.name(); }
        bool isMock() const override { return p_.isMock(); }
        ai::ProviderCapabilities capabilities() const override { return p_.capabilities(); }
        std::optional<ai::ProviderFailure> refusalBeforeSend(const ai::StructuredRequest& r) const override { return p_.refusalBeforeSend(r); }
        void cancel() override {}
        ai::StructuredResponse send(const ai::StructuredRequest&) override {
            return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::PolicyRefused, "orch.run.look", "only looked at; nothing was sent"));
        }

    private:
        ai::ModelProvider& p_;
    };
    if (!config.provider || !loops.openStore) return R(std::vector<RoleAskedAgain>{});
    auto left = std::make_shared<std::set<std::string>>();  // the first generation of each loop that sent something
    {
        auto store = loops.openStore();
        if (!store.ok()) return store.error();
        auto all = ws::recordedLoops(*store.value(), loops.runId);
        if (!all.ok()) return all.error();
        for (const auto& l : all.value()) {
            if (l.countedSends == 0 || !ofRun(l.loop, loops.runId)) continue;
            left->insert(sameRequest(l.loop, loops.runId));
        }
    }
    if (left->empty()) return R(std::vector<RoleAskedAgain>{});
    auto again = std::make_shared<std::vector<RoleAskedAgain>>();
    const std::string run = loops.runId;
    loops.recordLimit = 0;
    loops.onNotRecorded = {};
    loops.onUnread = {};
    loops.observe = {};
    loops.mayAskAgain = [again](const RoleAskedAgain& r) {
        const auto known = std::find_if(again->begin(), again->end(), [&](const RoleAskedAgain& k) { return k.role == r.role; });
        if (known == again->end()) {
            again->push_back(r);
        } else {
            known->answered = known->answered || r.answered;
            known->withoutAnswer = known->withoutAnswer || r.withoutAnswer;
            known->callsLeft = std::min(known->callsLeft, r.callsLeft);
        }
        return false;
    };
    const auto runner = [inner = durableRoleLoopRunner(std::move(loops)), left, run, turns = std::make_shared<std::map<std::string, int>>()](
                            std::string_view role, ai::ModelProvider& provider, const ai::StructuredRequest& req,
                            const std::vector<ai::ClientTool>& tools, const ai::ToolLoopOptions& opts) {
        auto r = inner(role, provider, req, tools, opts);
        if (r.failure.code == kAskAgainCode) ++r.earlierCalls;  // it would be sent, so the role's second review has one call less
        left->erase(sameRequest(roleLoopId(run, role, ++(*turns)[std::string(role)]), run));
        return r;
    };
    SendsNothing nobody(*config.provider);
    config.provider = &nobody;
    if (config.tools) {
        auto policy = std::make_shared<RoleToolPolicy>(*config.tools);
        policy->runner = runner;
        config.tools = policy;
    }
    config.recorder = runner;
    config.keepAnswer = {};
    config.mustStop = {};
    config.looksOnly = true;
    config.resumed = false;
    config.mayGoOn = [left] { return !left->empty(); };  // every loop that sent something was looked at
    config.mayStartRole = {};                            // MG-4707: the run's own gate is not asked here, so mayGoOn also ends the look before a role
    auto state = CompositionState::create(std::move(song));
    if (!state.ok()) return R::fail(state.error.code, state.error.message);
    Coordinator(*state.state, std::move(config)).run();
    return R(*again);
}

Result<std::vector<ws::LoopInfo>> openRunLoops(ws::WorkspaceStore& store, std::string_view runId, bool alsoFailed) {
    using R = Result<std::vector<ws::LoopInfo>>;
    if (!validRoleLoopRunId(runId)) return R::fail("orch.loops.run_id", "a run id is 1..16 of [a-z0-9]");
    const auto every = ws::recordedLoops(store, runId);
    if (!every.ok()) return every.error();
    std::vector<ws::LoopInfo> out;
    for (const auto& l : every.value()) {
        if (!ofRun(l.loop, runId)) continue;
        const auto followedBy = [&](auto later) {
            return std::any_of(every.value().begin(), every.value().end(), [&](const ws::LoopInfo& o) {
                return o.task == l.task && ofRun(o.loop, runId) && sameRequest(o.loop, runId) == sameRequest(l.loop, runId) && later(o);
            });
        };
        // A loop that a changed request took the place of is not open work, unless it waits for the person: the settings went back to
        // it (MG-4765, ruling 412).
        const bool open = l.status == ws::LoopStatus::DecisionNeeded ||
                          (l.status == ws::LoopStatus::InProgress && !followedBy([&](const ws::LoopInfo& o) { return o.started > l.started; }));
        // A request that ended without an answer, unless the role sent another one later: the person was asked about this one then.
        const bool failed = alsoFailed && l.failedTurn && !followedBy([&](const ws::LoopInfo& o) { return o.lastSend > l.lastSend; });
        if (open || failed) out.push_back(l);
    }
    return R(std::move(out));
}

std::function<std::optional<StoredRequest>(const std::string&, int, int)> storedRequests(const DurableRoleLoopConfig& cfg) {
    // A read that failed is no "nothing stored": the caller is told, so that a paid answer isn't passed over (MG-1313 amendment 001).
    const auto unread = [tell = cfg.onUnread](const Error& why) -> std::optional<StoredRequest> {
        if (tell) tell(why);
        return std::nullopt;
    };
    return [openStore = cfg.openStore, taskFor = cfg.taskFor, run = cfg.runId, unread](const std::string& role, int maxTokens, int review) -> std::optional<StoredRequest> {
        if (!openStore || !taskFor || !validRoleLoopRunId(run)) return std::nullopt;
        auto store = openStore();
        if (!store.ok()) return unread(store.error());
        if (!store.value()) return std::nullopt;
        const auto place = taskFor(*store.value(), role);
        if (!place.ok()) return unread(place.error());
        if (!place.value()) return std::nullopt;  // the run itself asks again before it sends, and is refused then
        const auto& task = place.value();
        std::optional<StoredRequest> found;
        const auto had = generationsOf(*store.value(), *task, run, role, review);
        if (!had.ok()) return unread(had.error());
        for (const auto& l : had.value()) {
            if (l.countedSends == 0) continue;
            if (!found) found.emplace();
            found->sends += l.countedSends;
            if (l.finishCode != "toolloop.abandoned") found->answered += l.turnsAnswered;
            found->complete = found->complete || l.status == ws::LoopStatus::FinishedOk;
            found->withTools = found->withTools || l.withTools;
            const int tokens = l.maxTokens > 0 ? l.maxTokens : maxTokens;  // an earlier version did not record it
            if (tokens <= maxTokens) found->maxTokens = std::max(found->maxTokens, tokens);
        }
        return found;
    };
}

Result<RunSends> runSends(ws::WorkspaceStore& store, std::string_view runId) {
    if (!validRoleLoopRunId(runId)) return Result<RunSends>::fail("orch.loops.run_id", "a run id is 1..16 of [a-z0-9]");
    auto loops = ws::recordedLoops(store, runId);
    if (!loops.ok()) return loops.error();
    RunSends n;
    for (const auto& l : loops.value()) {
        if (!ofRun(l.loop, runId)) continue;
        n.answered += l.turnsAnswered;
        n.unanswered += l.deliveredSends - l.turnsAnswered;
        n.counted += l.countedSends;
    }
    return n;
}

}  // namespace mg::orch
