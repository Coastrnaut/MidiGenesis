// Parallel role execution (MG-373). Contract: specs/373-mg-373-parallel-role-execution/contracts/parallel-roles.md.
#include "midigenesis/orchestration/parallel_roles.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <exception>
#include <map>
#include <optional>
#include <set>
#include <thread>
#include <tuple>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/role_schedule.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::orch {

namespace ai = mg::ai;

// ---------------- shared budget ----------------

namespace {
// MG-3523: the job whose share this thread's reservations use (set by SharedBudget::ShareHolderScope).
thread_local const SharedBudget* tlShareBudget = nullptr;
thread_local std::string tlShareKey;
}  // namespace

SharedBudget::ShareHolderScope::ShareHolderScope(const SharedBudget& budget, std::string key)
    : prevBudget_(tlShareBudget), prevKey_(tlShareKey) {
    tlShareBudget = &budget;
    tlShareKey = std::move(key);
}

SharedBudget::ShareHolderScope::~ShareHolderScope() {
    tlShareBudget = prevBudget_;
    tlShareKey = std::move(prevKey_);
}

Status SharedBudget::enableRoleShares(const std::vector<std::string>& keys) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (sharesOn_) return Status::fail("orch.parallel.shares", "role shares are already on for this budget");
    if (keys.empty()) return Status::fail("orch.parallel.shares", "role shares need at least one job");
    if (usage_.calls > 0) return Status::fail("orch.parallel.shares", "role shares must be turned on before the first reservation");
    std::set<std::string> seen;
    for (const auto& k : keys)
        if (!seen.insert(k).second) return Status::fail("orch.parallel.shares", "job " + k + " appears twice");
    const auto n = static_cast<std::int64_t>(keys.size());
    holders_.clear();
    for (std::size_t i = 0; i < keys.size(); ++i) {
        Holder h;
        h.key = keys[i];
        const auto idx = static_cast<std::int64_t>(i);
        auto first = [&](std::int64_t limit) { return limit / n + (idx < limit % n ? 1 : 0); };
        h.calls.first = h.calls.fin = limits_.maxCalls > 0 ? first(limits_.maxCalls) : 0;
        h.tokens.first = h.tokens.fin = limits_.maxTokens > 0 ? first(limits_.maxTokens) : 0;
        holders_.push_back(std::move(h));
    }
    sharesOn_ = true;
    return okStatus();
}

bool SharedBudget::roleSharesOn() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return sharesOn_;
}

void SharedBudget::finishShare(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!sharesOn_) return;
    std::size_t idx = holders_.size();
    for (std::size_t i = 0; i < holders_.size(); ++i)
        if (holders_[i].key == key) idx = i;
    if (idx == holders_.size() || holders_[idx].ended) return;
    holders_[idx].ended = true;
    ended_.push_back(key);
    std::vector<std::size_t> receivers;
    for (std::size_t i = 0; i < holders_.size(); ++i)
        if (!holders_[i].ended) receivers.push_back(i);
    auto move = [&](std::int64_t limit, Share Holder::*dim) {
        if (limit <= 0) return;
        Share& from = holders_[idx].*dim;
        const std::int64_t rest = std::max<std::int64_t>(0, from.fin - from.used - from.open);
        if (rest == 0) return;
        if (receivers.empty()) {
            from.stranded += rest;
            return;
        }
        from.out += rest;
        from.fin -= rest;
        const auto n = static_cast<std::int64_t>(receivers.size());
        for (std::size_t r = 0; r < receivers.size(); ++r) {
            const std::int64_t part = rest / n + (static_cast<std::int64_t>(r) < rest % n ? 1 : 0);
            Share& to = holders_[receivers[r]].*dim;
            to.in += part;
            to.fin += part;
        }
    };
    move(limits_.maxCalls, &Holder::calls);
    move(limits_.maxTokens, &Holder::tokens);
}

Json SharedBudget::roleSharesJson(const std::map<std::string, std::string>& roles) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!sharesOn_) return Json();
    Json j = Json::object();
    j["schema"] = "mg.role_shares/1";
    Json order = Json::array(), ended = Json::array();
    for (const auto& h : holders_) order.push(Json(h.key));
    for (const auto& k : ended_) ended.push(Json(k));
    j["order"] = order;
    j["end_order"] = ended;
    j["rule"] = kRoleSharesRule;
    Json dims = Json::object();
    auto dim = [&](const char* name, std::int64_t limit, Share Holder::*d) {
        if (limit <= 0) return;
        Json o = Json::object();
        o["limit"] = limit;
        Json arr = Json::array();
        for (const auto& h : holders_) {
            const Share& x = h.*d;
            Json e = Json::object();
            e["key"] = h.key;
            const auto it = roles.find(h.key);
            e["role"] = it == roles.end() ? std::string() : it->second;
            e["first"] = x.first;
            e["used"] = x.used;
            e["moved_in"] = x.in;
            e["moved_out"] = x.out;
            e["final"] = x.fin;
            e["stranded"] = x.stranded;
            arr.push(e);
        }
        o["jobs"] = arr;
        dims[name] = o;
    };
    dim("calls", limits_.maxCalls, &Holder::calls);
    dim("tokens", limits_.maxTokens, &Holder::tokens);
    j["dimensions"] = dims;
    return j;
}

SharedBudget::SharedBudget(SharedBudgetLimits limits, Clock clock) : limits_(limits), clock_(std::move(clock)) {
    if (!clock_) {
        clock_ = [] {
            return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        };
    }
    start_ = clock_();
}

bool SharedBudget::timeUp() const {
    if (limits_.maxWallMs <= 0) return false;
    const std::int64_t now = clock_();
    return now - start_ >= limits_.maxWallMs;
}

Result<SharedBudget::Ticket> SharedBudget::reserve(std::int64_t worstCaseTokens) {
    using R = Result<Ticket>;
    const std::int64_t want = std::max<std::int64_t>(0, worstCaseTokens);
    const std::int64_t now = clock_();
    std::lock_guard<std::mutex> lock(mutex_);
    usage_.elapsedMs = now - start_;
    auto refuse = [&](const char* code, const std::string& message) {
        ++usage_.refused;
        return R::fail(code, message);
    };
    if (cancelled_) return refuse("orch.parallel.cancelled", "the batch was cancelled; no further call is started");
    if (limits_.maxWallMs > 0 && now - start_ >= limits_.maxWallMs)
        return refuse("orch.parallel.budget_time", "the shared time budget of " + std::to_string(limits_.maxWallMs) + " ms is used up");
    int holder = -1;
    if (sharesOn_) {  // MG-3523: the job's share first, then the total
        if (tlShareBudget == this)
            for (std::size_t i = 0; i < holders_.size(); ++i)
                if (holders_[i].key == tlShareKey) holder = static_cast<int>(i);
        if (holder < 0) return refuse(kRoleShareRefused, "the request names no job of this batch");
        const Holder& h = holders_[static_cast<std::size_t>(holder)];
        if (h.ended) return refuse(kRoleShareRefused, "job " + h.key + " has ended");
        if (limits_.maxCalls > 0 && h.calls.used + 1 > h.calls.fin)
            return refuse(kRoleShareRefused, "job " + h.key + " (calls): share left " + std::to_string(h.calls.fin - h.calls.used) + ", request 1");
        if (limits_.maxTokens > 0 && h.tokens.used + h.tokens.open + want > h.tokens.fin)
            return refuse(kRoleShareRefused, "job " + h.key + " (tokens): share left " +
                                                 std::to_string(h.tokens.fin - h.tokens.used - h.tokens.open) + ", request " + std::to_string(want));
    }
    if (limits_.maxCalls > 0 && usage_.calls >= limits_.maxCalls)
        return refuse("orch.parallel.budget_calls", "the shared budget of " + std::to_string(limits_.maxCalls) + " calls is used up");
    if (limits_.maxTokens > 0 && usage_.tokens + usage_.reservedTokens + want > limits_.maxTokens)
        return refuse("orch.parallel.budget_tokens", "the shared token budget of " + std::to_string(limits_.maxTokens) + " would be exceeded");
    ++usage_.calls;
    usage_.reservedTokens += want;
    usage_.peakTokens = std::max(usage_.peakTokens, usage_.tokens + usage_.reservedTokens);
    if (holder >= 0) {
        Holder& h = holders_[static_cast<std::size_t>(holder)];
        if (limits_.maxCalls > 0) ++h.calls.used;
        if (limits_.maxTokens > 0) h.tokens.open += want;
    }
    return Ticket{next_++, want, holder};
}

void SharedBudget::settle(const Ticket& ticket, std::optional<std::int64_t> actualTokens) {
    std::lock_guard<std::mutex> lock(mutex_);
    usage_.reservedTokens -= ticket.tokens;
    usage_.tokens += actualTokens ? std::max<std::int64_t>(0, *actualTokens) : ticket.tokens;
    if (sharesOn_ && limits_.maxTokens > 0 && ticket.holder >= 0 && static_cast<std::size_t>(ticket.holder) < holders_.size()) {
        Share& t = holders_[static_cast<std::size_t>(ticket.holder)].tokens;  // MG-3523: charged to its job, even after it ended
        t.open -= ticket.tokens;
        t.used += actualTokens ? std::max<std::int64_t>(0, *actualTokens) : ticket.tokens;
    }
    usage_.peakTokens = std::max(usage_.peakTokens, usage_.tokens + usage_.reservedTokens);
}

void SharedBudget::cancel() {
    std::lock_guard<std::mutex> lock(mutex_);
    cancelled_ = true;
}

bool SharedBudget::cancelled() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return cancelled_;
}

SharedBudgetUsage SharedBudget::usage() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return usage_;
}

SharedBudgetProvider::SharedBudgetProvider(ai::ModelProvider& inner, SharedBudget& budget, std::int64_t inputEstimate)
    : inner_(inner), budget_(budget), inputEstimate_(std::max<std::int64_t>(0, inputEstimate)) {}

ai::StructuredResponse SharedBudgetProvider::send(const ai::StructuredRequest& req) {
    if (auto refusal = inner_.refusalBeforeSend(req)) return ai::failedResponse(*this, std::move(*refusal));  // MG-4314: nothing reserved
    auto ticket = budget_.reserve(inputEstimate_ + std::max(0, req.maxTokens));
    if (!ticket.ok()) {
        const bool cancelled = ticket.error().code == "orch.parallel.cancelled";
        const bool share = ticket.error().code == kRoleShareRefused;  // MG-3523
        return ai::failedResponse(*this, ai::makeFailure(cancelled ? ai::FailureKind::Cancelled : ai::FailureKind::LimitExceeded,
                                                         cancelled ? "budget.cancelled" : share ? kRoleShareRefused : kSharedBudgetExhausted,
                                                         ticket.error().message + "; nothing was sent"));
    }
    ++sent_;
    ai::StructuredResponse r = inner_.send(req);
    std::optional<std::int64_t> actual;
    if (r.usage.reported)
        actual = r.usage.inputTokens + r.usage.cacheCreationInputTokens + r.usage.cacheReadInputTokens + r.usage.outputTokens;
    budget_.settle(ticket.value(), actual);
    return r;
}

// ---------------- batch ----------------

std::string_view jobOutcomeName(JobOutcome o) {
    switch (o) {
        case JobOutcome::Merged: return "merged";
        case JobOutcome::Conflict: return "conflict";
        case JobOutcome::Analysis: return "analysis";
        case JobOutcome::Quarantined: return "quarantined";
        case JobOutcome::Failed: return "failed";
        case JobOutcome::BudgetExhausted: return "budget_exhausted";
        case JobOutcome::Cancelled: return "cancelled";
    }
    return "failed";
}

std::string BatchReport::digest() const {
    Json j = Json::object();
    j["base"] = baseToken;
    j["base_moved"] = baseMoved;
    j["merged_hash"] = mergedHash ? Json(*mergedHash) : Json();
    Json arr = Json::array();
    for (const auto& r : jobs) {
        Json o = Json::object();
        o["key"] = r.key;
        o["outcome"] = std::string(jobOutcomeName(r.outcome));
        o["result"] = r.resultHash;
        Json cells = Json::array();
        for (const auto& c : r.overlapCells) cells.push(Json(c));
        o["cells"] = cells;
        o["conflict_with"] = r.conflictWith;
        o["findings"] = static_cast<std::int64_t>(r.findings);
        o["error"] = r.errorCode;
        if (r.conflictKind == "context_stale") {  // MG-1237: only here, so every other digest is unchanged
            o["kind"] = r.conflictKind;
            Json bars = Json::array();
            for (int b : r.contextBars) bars.push(Json(static_cast<std::int64_t>(b)));
            o["context_bars"] = bars;
        }
        arr.push(o);
    }
    j["jobs"] = arr;
    return sha256Hex(j.dump());
}

Json roleResultDocument(const std::string& summary, const std::vector<Finding>& findings, const NotePatch& patch) {
    Json j = Json::object();
    j["schema"] = kRoleResultSchemaId;
    j["summary"] = summary;
    Json f = Json::array();
    for (const auto& x : findings) {
        Json o = Json::object();
        if (!x.track.empty()) o["track"] = x.track;
        o["bar"] = x.bar;
        o["message"] = x.message;
        f.push(o);
    }
    j["findings"] = f;
    j["patch"] = notePatchToJson(patch);
    return j;
}

namespace {

struct WorkerResult {
    bool ran = false;
    std::optional<Error> error;
    IngestResult ingest;
};

JobOutcome outcomeForError(const std::string& code) {
    if (code == kSharedBudgetExhausted || code == kRoleShareRefused || code.rfind("orch.parallel.budget_", 0) == 0) return JobOutcome::BudgetExhausted;
    if (code == "orch.parallel.cancelled" || code == "budget.cancelled" || code == kSongStoppedCode) return JobOutcome::Cancelled;
    return JobOutcome::Failed;
}

// MG-1237: bars a footprint touches (note cells and chord bars), ascending.
std::set<int> footprintBars(const Footprint& f) {
    std::set<int> bars(f.chordBars.begin(), f.chordBars.end());
    for (const auto& [track, bar] : f.cells) bars.insert(bar);
    return bars;
}

// MG-1237: every track the footprint names is on the GM percussion channel in `base` (and it names at least one).
bool percussionOnly(const Footprint& f, const Composition& base) {
    std::set<std::string> names = f.tracks;
    for (const auto& [track, bar] : f.cells) names.insert(track);
    if (names.empty() || f.whole || !f.chordBars.empty()) return false;
    for (const auto& n : names) {
        bool drum = false;
        for (const auto& t : base.tracks)
            if (t.name == n) drum = t.channel == kPercussionChannel;
        if (!drum) return false;
    }
    return true;
}

struct MergedEntry {
    std::string key;
    Footprint footprint;
    bool harmonic = false;
    std::map<StableId, std::string> notes{};  // MG-5404: the base notes it changes or removes -> their cell ("track@bar")
};

// MG-5404: the base notes that a change alters or removes, each with the bar it starts in.
std::map<StableId, std::string> notesTouched(const Composition& base, const NotePatch& patch) {
    std::set<StableId> ids(patch.remove.begin(), patch.remove.end());
    for (const auto& m : patch.modify) ids.insert(m.id);
    std::map<StableId, std::string> out;
    for (const auto& t : base.tracks)
        for (const auto& n : t.notes)
            if (ids.count(n.id)) out.emplace(n.id, t.name + "@" + std::to_string(base.timeMap.tickToBar(n.start).bar + 1));
    return out;
}

// MG-2181 AC-4: clashes of the merged song between tracks written by two different merged jobs, not in the base song.
std::vector<CrossRoleClash> crossRoleClashes(const Composition& baseSong, const Composition& mergedSong,
                                             const std::vector<MergedEntry>& entries) {
    std::map<std::string, std::set<std::size_t>> writers;  // track name -> merged entries that wrote notes there
    for (std::size_t i = 0; i < entries.size(); ++i) {
        for (const auto& cell : entries[i].footprint.cells) writers[cell.first].insert(i);
        for (const auto& t : entries[i].footprint.tracks) writers[t].insert(i);
    }
    using Key = std::tuple<std::string, std::string, int, int, Tick>;
    std::set<Key> before;
    for (const auto& f : analysis::lineClashes(baseSong).findings)
        if (f.kind == analysis::LineFindingKind::Clash) before.insert({f.partA, f.partB, f.pitchA, f.pitchB, f.tick});
    std::vector<CrossRoleClash> out;
    for (const auto& f : analysis::lineClashes(mergedSong).findings) {
        if (f.kind != analysis::LineFindingKind::Clash) continue;
        if (before.count({f.partA, f.partB, f.pitchA, f.pitchB, f.tick})) continue;
        const auto a = writers.find(f.partA), b = writers.find(f.partB);
        if (a == writers.end() || b == writers.end()) continue;
        // Two different jobs: some writer of A differs from some writer of B (pick the first such pair in plan order).
        std::optional<std::pair<std::size_t, std::size_t>> pair;
        for (std::size_t x : a->second) {
            for (std::size_t y : b->second)
                if (x != y) {
                    pair = std::make_pair(x, y);
                    break;
                }
            if (pair) break;
        }
        if (!pair) continue;
        out.push_back(CrossRoleClash{entries[pair->first].key, entries[pair->second].key, f});
    }
    return out;
}

}  // namespace

bool changesHarmonicContext(const RoleJob& job) {
    if (job.harmonicContext) return *job.harmonicContext;
    return job.role == "harmony_specialist" || job.role == "form_specialist";
}

bool footprintsOverlap(const Footprint& a, const Footprint& b, std::vector<std::string>* cells) {
    cells->clear();
    if (a.whole || b.whole) {
        cells->push_back("*");
        return true;
    }
    *cells = overlapCells(a, b);
    return !cells->empty();
}

namespace {

// MG-5362: the finished parts of a group that ends without a stored joined draft.
struct KeptParts {
    std::size_t finished = 0, kept = 0;           // finished = generation parts with an accepted answer
    std::vector<std::optional<std::string>> records;  // by job index: the candidate's record hash
    std::optional<Error> failure;                 // the first part that could not be stored
};

// Stores each finished part as a candidate, in plan order; one that fails does not stop the next. A part that has a candidate
// already is found in the store, never stored twice. It reads the workers' answers, so parts behind the writer's place count too.
KeptParts keepFinishedParts(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::Snapshot& base, const std::vector<RoleJob>& jobs,
                            const std::vector<WorkerResult>& results) {
    KeptParts out;
    out.records.resize(jobs.size());
    for (std::size_t i = 0; i < jobs.size(); ++i) {
        const RoleJob& job = jobs[i];
        const WorkerResult& w = results[i];
        if (job.kind != JobKind::Generation || w.error || w.ingest.outcome != IngestOutcome::Accepted) continue;
        ++out.finished;
        auto stored = storeIngestedCandidate(service, ids, job.task, CandidateProvenance{job.role, job.providerProfile, job.model, job.mock}, base,
                                             w.ingest, ws::utcNow());
        if (stored.ok()) {
            ++out.kept;
            out.records[i] = stored.value().recordHash;
        } else if (!out.failure) {
            out.failure = stored.error();
        }
    }
    return out;
}

// The error that ended the group, with what was kept; unchanged when no part was finished.
Error withKeptParts(Error e, const KeptParts& parts) {
    if (parts.finished == 0) return e;
    e.message += "; " + std::to_string(parts.kept) + " of " + std::to_string(parts.finished) +
                 (parts.finished == 1 ? " finished part was kept as a candidate" : " finished parts were kept as candidates");
    return e;
}

}  // namespace

// MG-4768: the MG-1259 check on the scopes of the writing jobs; every route that runs role tasks side by side passes here.
static Status refuseDeclaredOverlap(const std::vector<RoleJob>& jobs, const Composition& song) {
    int lastBar = std::max(1, song.totalBars());
    for (const auto& j : jobs)
        if (!j.scope.wholeSong) lastBar = std::max(lastBar, j.scope.toBar);
    RoleSchedule s;
    for (const auto& j : jobs) {
        if (j.kind != JobKind::Generation) continue;
        const bool whole = j.scope.wholeSong;
        s.entries.push_back({j.key, j.role, j.scope.tracks, whole ? 1 : j.scope.fromBar, whole ? lastBar : j.scope.toBar, static_cast<int>(s.entries.size()) + 1});
    }
    return validateRoleSchedule(s);
}

Result<BatchReport> runParallelBatch(ws::WorkspaceService& service, ws::IdGenerator& ids, const TaskGraph& plan, const ws::Snapshot& base,
                                     const std::vector<RoleJob>& jobs, SharedBudget& budget, const ParallelOptions& options) {
    using R = Result<BatchReport>;
    if (options.workers < 1 || options.workers > kMaxParallelWorkers)
        return R::fail("orch.parallel.workers", "workers must be 1.." + std::to_string(kMaxParallelWorkers));
    std::set<std::string> keys;
    for (const auto& j : jobs) {
        if (!keys.insert(j.key).second) return R::fail("orch.parallel.duplicate", "plan key " + j.key + " appears twice in the batch");
        if (!plan.find(j.key)) return R::fail("orch.parallel.unknown_key", "plan key " + j.key + " is not in the plan");
        if (!j.work) return R::fail("orch.parallel.job", "job " + j.key + " has no work function");
    }
    for (std::size_t a = 0; a < jobs.size(); ++a)
        for (std::size_t b = a + 1; b < jobs.size(); ++b)
            if (!plan.independent(jobs[a].key, jobs[b].key))
                return R::fail("orch.parallel.dependent", "plan tasks " + jobs[a].key + " and " + jobs[b].key +
                                                              " depend on each other and cannot run in one parallel batch");
    if (!options.allowDeclaredOverlap)
        if (auto apart = refuseDeclaredOverlap(jobs, base.envelope.score); !apart.ok()) return apart.error();

    if (options.roleShares) {  // MG-3523
        std::vector<std::string> order;
        for (const auto& j : jobs) order.push_back(j.key);
        auto on = budget.enableRoleShares(order);
        if (!on.ok()) return on.error();
    }

    // ---- workers: compute only, results by job index ----
    std::vector<WorkerResult> results(jobs.size());
    std::atomic<std::size_t> nextJob{0};
    auto worker = [&] {
        for (;;) {
            const std::size_t i = nextJob.fetch_add(1);
            if (i >= jobs.size()) return;
            WorkerResult& out = results[i];
            out.ran = true;
            std::optional<SharedBudget::ShareHolderScope> holder;
            if (options.roleShares) holder.emplace(budget, jobs[i].key);
            try {
                const ws::Snapshot snapshot = base;  // the task's own copy of the immutable base version
                auto value = jobs[i].work(snapshot, budget);
                if (!value.ok())
                    out.error = value.error();
                else
                    out.ingest = ingestRoleResultJson(snapshot.envelope.score, jobs[i].scope, value.value());
            } catch (const std::exception&) {
                out.error = Error{"orch.parallel.exception", "the role's work failed with an exception"};
            } catch (...) {
                out.error = Error{"orch.parallel.exception", "the role's work failed with an exception"};
            }
            if (options.roleShares) budget.finishShare(jobs[i].key);  // MG-3523: any outcome
        }
    };
    {
        const std::size_t n = std::min<std::size_t>(static_cast<std::size_t>(options.workers), std::max<std::size_t>(jobs.size(), 1));
        std::vector<std::thread> pool;
        pool.reserve(n);
        for (std::size_t t = 0; t < n; ++t) pool.emplace_back(worker);
        for (auto& t : pool) t.join();
    }

    // MG-5362: every way out below without a stored joined draft keeps the finished parts first.
    const auto keepAndFail = [&](Error e) { return withKeptParts(std::move(e), keepFinishedParts(service, ids, base, jobs, results)); };

    // ---- single writer: batch (plan) order ----
    BatchReport report;
    report.baseToken = base.token.str();
    Composition merged = base.envelope.score;
    std::vector<MergedEntry> mergedFootprints;
    bool anyMerged = false;
    for (std::size_t i = 0; i < jobs.size(); ++i) {
        const RoleJob& job = jobs[i];
        const WorkerResult& w = results[i];
        JobReport jr;
        jr.key = job.key;
        jr.role = job.role;
        if (w.error) {
            jr.outcome = outcomeForError(w.error->code);
            jr.errorCode = w.error->code;
            report.jobs.push_back(std::move(jr));
            continue;
        }
        const IngestResult& in = w.ingest;
        if (in.outcome == IngestOutcome::Quarantined) {
            jr.outcome = JobOutcome::Quarantined;
            jr.errorCode = in.issues.empty() ? std::string("ingest.quarantined") : in.issues.front().code;
            report.jobs.push_back(std::move(jr));
            continue;
        }
        jr.findings = in.findings.size();
        if (job.kind == JobKind::Analysis || in.outcome == IngestOutcome::Summarized) {
            if (job.kind == JobKind::Analysis && !in.patch.empty()) {
                jr.outcome = JobOutcome::Quarantined;
                jr.errorCode = "orch.parallel.analysis_patch";
            } else {
                jr.outcome = JobOutcome::Analysis;
            }
            report.jobs.push_back(std::move(jr));
            continue;
        }
        jr.resultHash = in.resultHash;
        std::vector<std::string> cells;
        std::string with;
        const auto touched = notesTouched(base.envelope.score, in.patch);
        for (const auto& m : mergedFootprints) {
            cells.clear();
            if (!footprintsOverlap(m.footprint, in.footprint, &cells)) {
                // MG-5404: an early first note counts in the bar it starts in for one scope and in the bar it opens for another. Two
                // changes of one note are a conflict in both cases.
                std::set<std::string> same;
                for (const auto& [id, cell] : touched)
                    if (m.notes.count(id)) same.insert(cell);
                cells.assign(same.begin(), same.end());
            }
            if (!cells.empty()) {
                with = m.key;
                break;
            }
        }
        // MG-1237: shared bars with an earlier merged result where either side changes harmonic context.
        std::string staleWith;
        std::vector<int> staleBars;
        const bool harmonic = changesHarmonicContext(job);
        if (with.empty() && options.contextCheck) {
            const std::set<int> mine = footprintBars(in.footprint);
            for (const auto& m : mergedFootprints) {
                const bool dependsOnEarlier = m.harmonic && !percussionOnly(in.footprint, base.envelope.score);
                const bool changesEarlier = harmonic && !percussionOnly(m.footprint, base.envelope.score);
                if (!dependsOnEarlier && !changesEarlier) continue;
                std::vector<int> shared;
                for (int b : footprintBars(m.footprint))
                    if (mine.count(b)) shared.push_back(b);
                if (shared.empty()) continue;
                staleWith = m.key;
                staleBars = std::move(shared);
                break;
            }
        }
        // The change on the combined draft of the results merged so far. One that no longer fits there is a conflict too, and
        // like every conflict it is stored, also when merged results are not (ParallelOptions::storeJobCandidates).
        std::optional<IngestResult> applied;
        if (with.empty() && staleWith.empty()) applied = checkNotePatch(merged, job.scope, in.patch);
        const bool fits = applied && applied->outcome == IngestOutcome::Accepted && applied->candidate;
        if (!fits || options.storeJobCandidates) {
            auto stored = storeIngestedCandidate(service, ids, job.task, CandidateProvenance{job.role, job.providerProfile, job.model, job.mock},
                                                 base, in, ws::utcNow());
            if (!stored.ok()) return keepAndFail(stored.error());
            jr.candidateRecordHash = stored.value().recordHash;
        }
        if (!with.empty()) {
            jr.outcome = JobOutcome::Conflict;
            jr.overlapCells = cells;
            jr.conflictWith = with;
            jr.conflictKind = "overlap";
            report.jobs.push_back(std::move(jr));
            continue;
        }
        if (!staleWith.empty()) {
            jr.outcome = JobOutcome::Conflict;
            jr.conflictWith = staleWith;
            jr.conflictKind = "context_stale";
            jr.contextBars = std::move(staleBars);
            report.jobs.push_back(std::move(jr));
            continue;
        }
        if (!fits) {
            // Disjoint by footprint but not applicable on the combined draft: keep it separate, never force it.
            jr.outcome = JobOutcome::Conflict;
            jr.conflictWith = "merged-draft";
            jr.conflictKind = "merged_draft";
            report.jobs.push_back(std::move(jr));
            continue;
        }
        merged = *applied->candidate;
        mergedFootprints.push_back(MergedEntry{job.key, in.footprint, harmonic, touched});
        anyMerged = true;
        jr.outcome = JobOutcome::Merged;
        report.jobs.push_back(std::move(jr));
    }
    if (anyMerged) {
        auto head = service.snapshot(base.branch.name);
        if (!head.ok()) return keepAndFail(head.error());
        if (head.value().token.str() != base.token.str()) {
            report.baseMoved = true;
            const KeptParts parts = keepFinishedParts(service, ids, base, jobs, results);  // MG-5362: the draft is not joined
            if (parts.failure) return withKeptParts(*parts.failure, parts);
            for (std::size_t i = 0; i < report.jobs.size(); ++i)
                if (parts.records[i]) report.jobs[i].candidateRecordHash = parts.records[i];
        } else {
            auto env = ws::candidateEnvelope(base.envelope, merged, "parallel batch merge");
            if (!env.ok()) return keepAndFail(env.error());
            auto saved = ws::saveCandidate(service, base, "parallel/batch", env.value(), "lead", "merged draft of a parallel batch");
            if (!saved.ok()) return keepAndFail(saved.error());
            report.mergedBranch = saved.value().branch;
            report.mergedRevision = saved.value().revision.str();
            report.mergedHash = saved.value().hash;
            if (mergedFootprints.size() >= 2) report.crossRoleClashes = crossRoleClashes(base.envelope.score, merged, mergedFootprints);
        }
    }
    report.budget = budget.usage();
    if (options.roleShares) {  // MG-3523
        std::map<std::string, std::string> roles;
        for (const auto& j : jobs) roles[j.key] = j.role;
        report.roleShares = budget.roleSharesJson(roles);
    }
    return report;
}

}  // namespace mg::orch
