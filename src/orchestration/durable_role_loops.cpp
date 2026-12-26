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

PlannedTask answersOf(const std::string& role) { return {std::string(kAnswerTaskPrefix) + role, TaskKind::Review, TaskRegion::wholeSong(), role, {}}; }

}  // namespace

LoopTaskResolver sessionRoleTask(ws::SessionId session) {
    return [session](ws::WorkspaceStore& store, std::string_view role) -> std::optional<ws::TaskId> {
        auto view = SessionService(store).load(session);
        if (!view.ok()) return std::nullopt;
        for (const auto& t : view.value().tasks)
            if (t.assignment.role == role || t.record.role == role) return t.record.id;
        return std::nullopt;
    };
}

std::vector<std::string> rolesWithoutRecord(ws::WorkspaceStore& store, const ws::SessionId& session, std::string_view runId,
                                            const std::vector<std::string>& roles) {
    const auto taskFor = sessionRoleTask(session);
    std::vector<std::string> out;
    for (const auto& role : roles) {
        const auto task = taskFor(store, role);
        const auto first = task ? ws::loopStatus(store, *task, roleLoopId(runId, role, 1, 1)) : Result<ws::LoopInfo>(Error{"none", ""});
        if (!first.ok() || first.value().status == ws::LoopStatus::NotStarted) out.push_back(role);
    }
    return out;
}

Status ensureRoleTasks(ws::WorkspaceStore& store, const ws::SessionId& session, const std::vector<std::string>& roles) {
    SessionService sessions(store);
    auto view = sessions.load(session);
    if (!view.ok()) return view.error();
    for (const auto& role : roles)
        if (!hasTaskOf(view.value(), role))
            if (auto added = sessions.addTask(session, answersOf(role), 1, TaskActor::systemActor()); !added.ok()) return added.error();
    return okStatus();
}

Result<ws::SessionId> answerSession(ws::WorkspaceStore& store, std::string_view branch, const std::vector<std::string>& roles) {
    SessionService sessions(store);
    auto all = sessions.list();
    if (!all.ok()) return all.error();
    std::string id(branch);  // the caller gives a name or an id
    {
        auto r = store.read();
        if (!r.ok()) return r.error();
        auto known = r.value()->branches();
        if (!known.ok()) return known.error();
        for (const auto& b : known.value())
            if (b.name == branch) id = b.id.str();
    }
    for (auto rec = all.value().rbegin(); rec != all.value().rend(); ++rec) {  // the newest first
        if (rec->status != ws::SessionStatus::Active || rec->branch.str() != id) continue;
        auto view = sessions.load(rec->id);
        if (!view.ok() || view.value().brief != kAnswerSessionBrief) continue;
        if (auto s = ensureRoleTasks(store, rec->id, roles); !s.ok()) return s.error();
        return rec->id;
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

std::string roleLoopId(std::string_view runId, std::string_view role, int attempt, int generation) {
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
    return std::string(runId) + "-" + r + tail;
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
}  // namespace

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
        const auto noneLeft = [] { return loopFailure(kRunLimitCode, "the run's limit leaves no request; nothing was sent"); };
        auto inMemory = [&] {
            if (ai::mayCharge(provider))  // MG-4749
                return loopFailure(kNoPlaceCode, "the song has no place to keep this answer, so nothing was sent");
            std::unique_lock<std::mutex> lock(counters->mutex);
            if (opts.runCallLimit && *opts.runCallLimit <= counters->notRecorded) return noneLeft();
            lock.unlock();
            auto r = ai::runToolLoop(provider, req, tools, opts);
            lock.lock();
            counters->notRecorded += r.providerCalls;
            return r;
        };
        if (!c.openStore || !c.taskFor || !validRoleLoopRunId(c.runId)) return inMemory();
        auto opened = c.openStore();  // this loop's thread gets its own connection
        if (!opened.ok() || !opened.value()) return inMemory();
        ws::WorkspaceStore& store = *opened.value();
        const auto task = c.taskFor(store, role);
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
        std::vector<ws::LoopInfo> had;
        while (static_cast<int>(had.size()) < kMaxRoleLoopGenerations) {
            auto info = ws::loopStatus(store, *task, roleLoopId(c.runId, role, attempt, static_cast<int>(had.size()) + 1));
            if (!info.ok()) return loopFailure(info.error().code, info.error().message);
            if (info.value().status == ws::LoopStatus::NotStarted) break;
            had.push_back(std::move(info).take());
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
        if (isNew && static_cast<int>(had.size()) == kMaxRoleLoopGenerations)
            return loopFailure("ws.toolloop.changed", "the role's request changed too often in this run; nothing was sent");
        const int own = isNew ? 0 : fit->countedSends;
        // The run's limit, also when the role has calls left. Counted from the records: they hold the requests of the roles that come later, too.
        int free = 0;
        if (opts.runCallLimit && !complete) {
            const auto sent = runSends(store, c.runId);
            if (!sent.ok()) return loopFailure(sent.error().code, sent.error().message);
            free = std::max(0, *opts.runCallLimit - sent.value().counted);
        }
        const bool runSpent = opts.runCallLimit && free == 0;
        if (isNew && runSpent) return noneLeft();
        const int most = opts.runCallLimit && !had.empty() ? std::clamp(std::max(asksNow, had.front().maxIterations), 1, 32) : asksNow;
        if (opts.runCallLimit) {  // every stored answer is used, however few requests the run has left; only new ones are limited
            if (!isNew) o.loop.maxIterations = most;
            o.maxSends = std::clamp(own + free, 0, most);
        }
        o.beforeNewSend = [&noneLeft, runSpent]() { return runSpent ? std::optional(noneLeft().failure) : std::nullopt; };
        if (had.size() > (isNew ? 0u : 1u)) {
            const int limit = had.front().maxIterations;  // the one that the role's first request was started with
            before.callsLeft = std::max(0, limit - used - own);
            o.maxSends = std::clamp(limit - used, 0, *o.maxSends);
            if (isNew) o.loop.maxIterations = std::max(1, *o.maxSends);
            o.beforeNewSend = [&c, &noneLeft, runSpent, before, limit, newerSend]() -> std::optional<ai::ProviderFailure> {
                if (runSpent) return noneLeft().failure;
                const bool ask = newerSend && (before.answered || before.withoutAnswer);
                const bool yes = (!ask && before.callsLeft > 0) || !c.mayAskAgain || c.mayAskAgain(before);
                if (before.callsLeft == 0)
                    return loopFailure(kNoCallsLeftCode, "the role's " + std::to_string(limit) + " call(s) of this run are used up; nothing was sent").failure;
                if (!yes) return loopFailure(kAskAgainCode, "the role was asked before with another request; nothing was sent").failure;
                return std::nullopt;
            };
            if (isNew) {  // before the new generation is recorded
                if (const auto no = o.beforeNewSend()) {
                    ai::ToolLoopResult r;
                    r.failure = *no;
                    return r;
                }
                o.beforeNewSend = {};
            }
        }
        const std::string id = isNew ? roleLoopId(c.runId, role, attempt, static_cast<int>(had.size()) + 1) : fit->loop;
        auto r = ws::runDurableToolLoop(store, *task, id, provider, req, tools, o);
        if (!r.ok()) return loopFailure(r.error().code, r.error().message);
        if (c.observe) c.observe(role, id, r.value());
        if (c.onNotRecorded && r.value().result.failure.code == "toolloop.record") c.onNotRecorded(r.value().replyNotRecorded);
        r.value().result.earlierCalls = used + std::max(0, own - r.value().replayedTurns);
        return r.value().result;
    };
}

ai::StructuredResponse sendRecorded(const ToolLoopRunner& runner, std::string_view role, ai::ModelProvider& provider,
                                    const ai::StructuredRequest& req, std::function<bool()> mayGoOn, std::optional<int> runCallLimit) {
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
    const ai::ToolLoopResult r = runner(role, once, req, {}, opts);
    if (once.answer) {
        once.answer->earlierCalls = r.earlierCalls;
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
        auto all = ws::recordedLoops(*store.value(), loops.runId + "-");
        if (!all.ok()) return all.error();
        for (const auto& l : all.value()) {
            if (l.countedSends == 0) continue;
            left->insert(l.loop.substr(0, generationAt(l.loop)));
        }
    }
    if (left->empty()) return R(std::vector<RoleAskedAgain>{});
    auto again = std::make_shared<std::vector<RoleAskedAgain>>();
    const std::string run = loops.runId;
    loops.recordLimit = 0;
    loops.onNotRecorded = {};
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
        left->erase(roleLoopId(run, role, ++(*turns)[std::string(role)]));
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
    auto state = CompositionState::create(std::move(song));
    if (!state.ok()) return R::fail(state.error.code, state.error.message);
    Coordinator(*state.state, std::move(config)).run();
    return R(*again);
}

Result<std::vector<ws::LoopInfo>> openRunLoops(ws::WorkspaceStore& store, std::string_view runId, bool alsoFailed) {
    using R = Result<std::vector<ws::LoopInfo>>;
    if (!validRoleLoopRunId(runId)) return R::fail("orch.loops.run_id", "a run id is 1..16 of [a-z0-9]");
    auto all = ws::openLoops(store);
    if (!all.ok()) return all.error();
    const std::string prefix = std::string(runId) + "-";
    std::vector<ws::LoopInfo> out;
    for (auto& l : all.value()) {
        if (l.loop.rfind(prefix, 0) != 0) continue;
        // A loop superseded by its next generation (the request changed and a fresh loop was started) is not open work, unless it waits for the
        // person: the settings went back to it (MG-4765, ruling 412).
        std::string next = l.loop + "-g2";
        if (const auto g = generationAt(l.loop); g != std::string::npos)
            next = l.loop.substr(0, g) + "-g" + std::to_string(std::stoi(l.loop.substr(g + 2)) + 1);
        if (next.size() <= ws::kMaxLoopIdBytes && l.status != ws::LoopStatus::DecisionNeeded) {
            auto later = ws::loopStatus(store, l.task, next);
            if (!later.ok()) return later.error();
            if (later.value().status != ws::LoopStatus::NotStarted) continue;
        }
        out.push_back(l);
    }
    if (alsoFailed) {
        const auto every = ws::recordedLoops(store, prefix);
        if (!every.ok()) return every.error();
        const auto first = [](const std::string& loop) { return loop.substr(0, generationAt(loop)); };
        for (const auto& l : every.value()) {
            if (!l.failedTurn || l.status == ws::LoopStatus::DecisionNeeded) continue;
            // Another request of the role that was sent later: the person was asked about this one then.
            const bool later = std::any_of(every.value().begin(), every.value().end(),
                                           [&](const ws::LoopInfo& o) { return o.task == l.task && first(o.loop) == first(l.loop) && o.lastSend > l.lastSend; });
            const bool listed = std::any_of(out.begin(), out.end(), [&](const ws::LoopInfo& o) { return o.task == l.task && o.loop == l.loop; });
            if (!later && !listed) out.push_back(l);
        }
    }
    return R(std::move(out));
}

std::function<std::optional<StoredRequest>(const std::string&, int)> storedRequests(const DurableRoleLoopConfig& cfg) {
    return [openStore = cfg.openStore, taskFor = cfg.taskFor, run = cfg.runId](const std::string& role, int maxTokens) -> std::optional<StoredRequest> {
        if (!openStore || !taskFor || !validRoleLoopRunId(run)) return std::nullopt;
        auto store = openStore();
        if (!store.ok() || !store.value()) return std::nullopt;
        const auto task = taskFor(*store.value(), role);
        if (!task) return std::nullopt;
        std::optional<StoredRequest> found;
        for (int g = 1; g <= kMaxRoleLoopGenerations; ++g) {
            const auto l = ws::loopStatus(*store.value(), *task, roleLoopId(run, role, 1, g));
            if (!l.ok() || l.value().status == ws::LoopStatus::NotStarted) break;
            if (l.value().countedSends == 0) continue;
            if (!found) found.emplace();
            found->withTools = found->withTools || l.value().withTools;
            const int tokens = l.value().maxTokens > 0 ? l.value().maxTokens : maxTokens;  // an earlier version did not record it
            if (tokens <= maxTokens) found->maxTokens = std::max(found->maxTokens, tokens);
        }
        return found;
    };
}

Result<RunSends> runSends(ws::WorkspaceStore& store, std::string_view runId) {
    if (!validRoleLoopRunId(runId)) return Result<RunSends>::fail("orch.loops.run_id", "a run id is 1..16 of [a-z0-9]");
    auto loops = ws::recordedLoops(store, std::string(runId) + "-");
    if (!loops.ok()) return loops.error();
    RunSends n;
    for (const auto& l : loops.value()) {
        n.answered += l.turnsAnswered;
        n.unanswered += l.deliveredSends - l.turnsAnswered;
        n.counted += l.countedSends;
    }
    return n;
}

}  // namespace mg::orch
