// Parallel role execution (MG-373). Contract: specs/373-mg-373-parallel-role-execution/contracts/parallel-roles.md.
#include "midigenesis/orchestration/parallel_roles.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <exception>
#include <set>
#include <thread>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::orch {

namespace ai = mg::ai;

// ---------------- shared budget ----------------

SharedBudget::SharedBudget(SharedBudgetLimits limits, Clock clock) : limits_(limits), clock_(std::move(clock)) {
    if (!clock_) {
        clock_ = [] {
            return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        };
    }
    start_ = clock_();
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
    if (limits_.maxCalls > 0 && usage_.calls >= limits_.maxCalls)
        return refuse("orch.parallel.budget_calls", "the shared budget of " + std::to_string(limits_.maxCalls) + " calls is used up");
    if (limits_.maxTokens > 0 && usage_.tokens + usage_.reservedTokens + want > limits_.maxTokens)
        return refuse("orch.parallel.budget_tokens", "the shared token budget of " + std::to_string(limits_.maxTokens) + " would be exceeded");
    ++usage_.calls;
    usage_.reservedTokens += want;
    usage_.peakTokens = std::max(usage_.peakTokens, usage_.tokens + usage_.reservedTokens);
    return Ticket{next_++, want};
}

void SharedBudget::settle(const Ticket& ticket, std::optional<std::int64_t> actualTokens) {
    std::lock_guard<std::mutex> lock(mutex_);
    usage_.reservedTokens -= ticket.tokens;
    usage_.tokens += actualTokens ? std::max<std::int64_t>(0, *actualTokens) : ticket.tokens;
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
    auto ticket = budget_.reserve(inputEstimate_ + std::max(0, req.maxTokens));
    if (!ticket.ok()) {
        const bool cancelled = ticket.error().code == "orch.parallel.cancelled";
        return ai::failedResponse(*this, ai::makeFailure(cancelled ? ai::FailureKind::Cancelled : ai::FailureKind::LimitExceeded,
                                                         cancelled ? "budget.cancelled" : kSharedBudgetExhausted,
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
    if (code == kSharedBudgetExhausted || code.rfind("orch.parallel.budget_", 0) == 0) return JobOutcome::BudgetExhausted;
    if (code == "orch.parallel.cancelled" || code == "budget.cancelled") return JobOutcome::Cancelled;
    return JobOutcome::Failed;
}

}  // namespace

bool footprintsOverlap(const Footprint& a, const Footprint& b, std::vector<std::string>* cells) {
    cells->clear();
    if (a.whole || b.whole) {
        cells->push_back("*");
        return true;
    }
    *cells = overlapCells(a, b);
    return !cells->empty();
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

    // ---- workers: compute only, results by job index ----
    std::vector<WorkerResult> results(jobs.size());
    std::atomic<std::size_t> nextJob{0};
    auto worker = [&] {
        for (;;) {
            const std::size_t i = nextJob.fetch_add(1);
            if (i >= jobs.size()) return;
            WorkerResult& out = results[i];
            out.ran = true;
            try {
                const ws::Snapshot snapshot = base;  // the task's own copy of the immutable base version
                auto value = jobs[i].work(snapshot, budget);
                if (!value.ok()) {
                    out.error = value.error();
                    continue;
                }
                out.ingest = ingestRoleResultJson(snapshot.envelope.score, jobs[i].scope, value.value());
            } catch (const std::exception&) {
                out.error = Error{"orch.parallel.exception", "the role's work failed with an exception"};
            } catch (...) {
                out.error = Error{"orch.parallel.exception", "the role's work failed with an exception"};
            }
        }
    };
    {
        const std::size_t n = std::min<std::size_t>(static_cast<std::size_t>(options.workers), std::max<std::size_t>(jobs.size(), 1));
        std::vector<std::thread> pool;
        pool.reserve(n);
        for (std::size_t t = 0; t < n; ++t) pool.emplace_back(worker);
        for (auto& t : pool) t.join();
    }

    // ---- single writer: batch (plan) order ----
    BatchReport report;
    report.baseToken = base.token.str();
    Composition merged = base.envelope.score;
    std::vector<std::pair<std::string, Footprint>> mergedFootprints;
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
        for (const auto& [key, fp] : mergedFootprints) {
            cells.clear();
            if (footprintsOverlap(fp, in.footprint, &cells)) {
                with = key;
                break;
            }
        }
        if (!with.empty() || options.storeJobCandidates) {
            auto stored = storeIngestedCandidate(service, ids, job.task, CandidateProvenance{job.role, job.providerProfile, job.model, job.mock},
                                                 base, in, ws::utcNow());
            if (!stored.ok()) return stored.error();
            jr.candidateRecordHash = stored.value().recordHash;
        }
        if (!with.empty()) {
            jr.outcome = JobOutcome::Conflict;
            jr.overlapCells = cells;
            jr.conflictWith = with;
            report.jobs.push_back(std::move(jr));
            continue;
        }
        const IngestResult applied = checkNotePatch(merged, job.scope, in.patch);
        if (applied.outcome != IngestOutcome::Accepted || !applied.candidate) {
            // Disjoint by footprint but not applicable on the combined draft: keep it separate, never force it.
            jr.outcome = JobOutcome::Conflict;
            jr.conflictWith = "merged-draft";
            report.jobs.push_back(std::move(jr));
            continue;
        }
        merged = *applied.candidate;
        mergedFootprints.emplace_back(job.key, in.footprint);
        anyMerged = true;
        jr.outcome = JobOutcome::Merged;
        report.jobs.push_back(std::move(jr));
    }
    if (anyMerged) {
        auto head = service.snapshot(base.branch.name);
        if (!head.ok()) return head.error();
        if (head.value().token.str() != base.token.str()) {
            report.baseMoved = true;
        } else {
            auto env = ws::candidateEnvelope(base.envelope, merged, "parallel batch merge");
            if (!env.ok()) return env.error();
            auto saved = ws::saveCandidate(service, base, "parallel/batch", env.value(), "lead", "merged draft of a parallel batch");
            if (!saved.ok()) return saved.error();
            report.mergedBranch = saved.value().branch;
            report.mergedRevision = saved.value().revision.str();
            report.mergedHash = saved.value().hash;
        }
    }
    report.budget = budget.usage();
    return report;
}

}  // namespace mg::orch
