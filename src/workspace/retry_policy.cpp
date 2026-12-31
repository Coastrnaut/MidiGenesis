// Retry policy (MG-372). Contract: specs/372-mg-372-retry-policy/contracts/retry-policy.md; rules:
// specs/372-mg-372-retry-policy/data-model.md. Qt-free, network-free; never sends, never waits.
#include "midigenesis/workspace/retry_policy.h"

#include <algorithm>
#include <utility>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/json.h"

namespace mg::ws {

namespace ai = mg::ai;

std::string_view failureClassName(FailureClass c) {
    switch (c) {
        case FailureClass::Transient: return "transient";
        case FailureClass::Ambiguous: return "ambiguous";
        case FailureClass::Paused: return "paused";
        case FailureClass::Permanent: return "permanent";
        case FailureClass::Cancelled: return "cancelled";
    }
    return "permanent";
}

std::string_view retryActionName(RetryAction a) {
    switch (a) {
        case RetryAction::RetryNow: return "retry_now";
        case RetryAction::AskPerson: return "ask_person";
        case RetryAction::Pause: return "pause";
        case RetryAction::Fail: return "fail";
        case RetryAction::Stop: return "stop";
        case RetryAction::Exhausted: return "exhausted";
        case RetryAction::BudgetRefused: return "budget_refused";
    }
    return "fail";
}

FailureClassification classifyFailure(const ai::ProviderFailure& f) {
    FailureClassification c;
    // 1. Cancellation stops (MG-371); never retried.
    if (f.kind == ai::FailureKind::Cancelled) {
        c.cls = FailureClass::Cancelled;
        c.provenUnsent = ai::failedBeforeSending(f);
        return c;
    }
    // 2. The single MG-493 pause rule (429, spend limits, 529).
    const ai::FailoverDecision d = ai::decideFailover(f, false);
    if (d.action == ai::FailoverAction::Pause) {
        c.cls = FailureClass::Paused;
        c.pauseReason = d.reason;
        return c;
    }
    // 3. A host name that could not be looked up: refused before any byte left (transient, costs nothing).
    if (f.kind == ai::FailureKind::PolicyRefused && f.code == "net.dns_failed" && f.httpStatus == 0) {
        c.cls = FailureClass::Transient;
        c.provenUnsent = true;
        return c;
    }
    // 4. Server errors 500/502/503: the body may already have been processed (and charged), so the outcome is uncertain
    //    and the request is held for the person (owner rule: automatic resend only for rate limits). A provider "do not
    //    retry" hint, or another 5xx status, makes it permanent.
    if (f.kind == ai::FailureKind::ServerError) {
        const bool status = f.httpStatus == 0 || f.httpStatus == 500 || f.httpStatus == 502 || f.httpStatus == 503;
        c.cls = status && f.retryable ? FailureClass::Ambiguous : FailureClass::Permanent;
        return c;
    }
    const bool streamCut = f.code == "provider.stream_idle" || f.code.rfind("stream.", 0) == 0;
    // 5. Unknown outcome: client timeouts, 408, 504, network errors after the dispatch mark, cut streams. Never resent
    //    automatically; MG-341 decision of the person.
    if (f.kind == ai::FailureKind::Timeout || f.kind == ai::FailureKind::Network || streamCut) {
        c.cls = FailureClass::Ambiguous;
        c.incomplete = streamCut;
        return c;
    }
    // 7. Everything else, unknown statuses included, is permanent (fail closed).
    c.cls = FailureClass::Permanent;
    c.provenUnsent = ai::failedBeforeSending(f);
    return c;
}

Status validateRetryLimits(const RetryLimits& l) {
    if (l.automaticAttempts < 1 || l.automaticAttempts > l.maxAttempts || l.maxAttempts > kMaxAttemptsLimit)
        return Status::fail("ws.retry.limits", "retry limits must satisfy 1 <= automatic attempts <= maximum attempts <= " +
                                                   std::to_string(kMaxAttemptsLimit));
    return okStatus();
}

RetryAction decideRetryAction(FailureClass cls, int attemptNumber, const RetryLimits& limits) {
    switch (cls) {
        case FailureClass::Transient:
            return attemptNumber < limits.automaticAttempts && attemptNumber < limits.maxAttempts ? RetryAction::RetryNow : RetryAction::Exhausted;
        case FailureClass::Ambiguous: return RetryAction::AskPerson;
        case FailureClass::Paused: return RetryAction::Pause;
        case FailureClass::Permanent: return RetryAction::Fail;
        case FailureClass::Cancelled: return RetryAction::Stop;
    }
    return RetryAction::Fail;
}

namespace {

std::string explanationFor(RetryAction a, int number, const RetryLimits& l) {
    switch (a) {
        case RetryAction::RetryNow:
            return "The request never left this computer (host name not found); a new attempt (" + std::to_string(number + 1) + " of at most " +
                   std::to_string(l.automaticAttempts) + " automatic) was recorded with its own reservation.";
        case RetryAction::AskPerson:
            return "The request may have been processed (and charged); it is not repeated unless you choose to retry.";
        case RetryAction::Pause:
            return "The provider limited or refused the work; it is paused until you choose how to continue.";
        case RetryAction::Fail: return "The request failed and is not retried automatically.";
        case RetryAction::Stop: return "The request was cancelled; nothing is retried.";
        case RetryAction::Exhausted:
            return "Automatic retries are exhausted after " + std::to_string(number) + " attempts; you can retry explicitly.";
        case RetryAction::BudgetRefused: return "A retry would exceed the budget; nothing more was sent.";
    }
    return {};
}

TaskStatus taskStatusFor(RetryAction a) {
    switch (a) {
        case RetryAction::RetryNow: return TaskStatus::Queued;
        case RetryAction::AskPerson: return TaskStatus::Uncertain;
        case RetryAction::Pause: return TaskStatus::Interrupted;
        case RetryAction::Stop: return TaskStatus::Cancelled;
        default: return TaskStatus::Failed;
    }
}

Result<std::optional<AttemptId>> successorOf(StoreReader& rd, const AttemptRecord& a) {
    auto t = rd.task(a.task);
    if (!t.ok()) return t.error();
    if (!t.value()) return Result<std::optional<AttemptId>>::fail("ws.retry.not_found", "no task " + a.task.str());
    auto all = rd.attemptsForSession(t.value()->session);
    if (!all.ok()) return all.error();
    for (const auto& other : all.value()) {
        auto e = rd.journalEntry(other.id);
        if (!e.ok()) return e.error();
        if (e.value() && e.value()->retryOf && *e.value()->retryOf == a.id) return std::optional<AttemptId>(other.id);
    }
    if (auto s = rd.whole(); !s.ok()) return s.error();  // MG-5313: its retry may stand in the part that can't be read
    return std::optional<AttemptId>();
}

Result<std::vector<AttemptId>> chainIn(StoreReader& rd, const AttemptId& attempt) {
    using R = Result<std::vector<AttemptId>>;
    std::vector<AttemptId> out;
    std::optional<AttemptId> cur = attempt;
    while (cur) {
        if (out.size() > static_cast<std::size_t>(kMaxAttemptsLimit)) return R::fail("ws.retry.chain", "attempt chain longer than the limit");
        if (std::find(out.begin(), out.end(), *cur) != out.end()) return R::fail("ws.retry.chain", "attempt chain is cyclic");
        auto a = rd.attempt(*cur);
        if (!a.ok()) return a.error();
        if (!a.value()) return R::fail("ws.retry.not_found", "no attempt " + cur->str());
        out.push_back(*cur);
        auto e = rd.journalEntry(*cur);
        if (!e.ok()) return e.error();
        cur = e.value() ? e.value()->retryOf : std::nullopt;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

std::string decisionPayload(const RetryStep& s, const TaskId& task, const ai::ProviderFailure& f, const RetryLimits& l) {
    Json j = Json::object();
    j["actor"] = "system";
    j["attempt"] = s.attempt.str();
    j["task"] = task.str();
    j["class"] = std::string(failureClassName(s.classification.cls));
    j["action"] = std::string(retryActionName(s.action));
    j["attempt_number"] = s.attemptNumber;
    j["max_automatic"] = l.automaticAttempts;
    j["max_attempts"] = l.maxAttempts;
    j["code"] = f.code.substr(0, 64);
    j["http_status"] = f.httpStatus;
    j["proven_unsent"] = s.classification.provenUnsent;
    j["incomplete"] = s.classification.incomplete;
    j["pause_reason"] = s.classification.pauseReason ? Json(std::string(ai::pauseReasonName(*s.classification.pauseReason))) : Json();
    j["retry_after_ms"] = f.retryAfterMs;
    return j.dump();
}

Status appendEvent(StoreTransaction& w, std::string kind, const AttemptId& subject, std::string payload) {
    auto id = processIdGenerator().next<IdKind::Event>();
    if (!id.ok()) return id.error();
    return w.appendEvent(EventRecord{id.value(), std::move(kind), subject.str(), std::move(payload), utcNow()});
}

}  // namespace

RetryPolicy::RetryPolicy(RequestJournal& journal, RetryLimits limits) : journal_(&journal), limits_(limits) {}

Result<std::vector<AttemptId>> RetryPolicy::chain(const AttemptId& attempt) {
    auto rd = journal_->store().read();
    if (!rd.ok()) return rd.error();
    return chainIn(*rd.value(), attempt);
}

Result<int> RetryPolicy::attemptNumber(const AttemptId& attempt) {
    auto c = chain(attempt);
    if (!c.ok()) return c.error();
    return static_cast<int>(c.value().size());
}

Result<RetryStep> RetryPolicy::onFailure(const AttemptId& attempt, const ai::ProviderFailure& failure, const Usage& usage,
                                         const RetryRequest& next) {
    using R = Result<RetryStep>;
    if (auto s = validateRetryLimits(limits_); !s.ok()) return s.error();
    WorkspaceStore& store = journal_->store();
    if (store.readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    RetryStep step;
    step.attempt = attempt;
    step.classification = classifyFailure(failure);
    TaskId task;
    {
        auto tx = store.write();
        if (!tx.ok()) return tx.error();
        auto& w = *tx.value();
        auto a = w.attempt(attempt);
        if (!a.ok()) return a.error();
        if (!a.value()) return R::fail("ws.retry.not_found", "no attempt " + attempt.str());
        if (a.value()->state != DispatchState::Dispatched)
            return R::fail("ws.retry.state", "attempt " + attempt.str() + " is " + std::string(dispatchStateName(a.value()->state)) +
                                                 "; only a dispatched attempt can fail");
        task = a.value()->task;
        auto c = chainIn(w, attempt);
        if (!c.ok()) return c.error();
        step.attemptNumber = static_cast<int>(c.value().size());
        step.action = decideRetryAction(step.classification.cls, step.attemptNumber, limits_);
        if (step.action == RetryAction::Pause) step.pause = ai::decideFailover(failure, false);
        step.explanation = explanationFor(step.action, step.attemptNumber, limits_);
        Usage recorded = usage;
        if (step.classification.provenUnsent) recorded = Usage{true, 0, 0, 0};
        const UtcTime t = utcNow();
        const DispatchState target = step.action == RetryAction::Stop                                   ? DispatchState::Cancelled
                                   : step.action == RetryAction::AskPerson && !step.classification.incomplete ? DispatchState::Uncertain
                                                                                                         : DispatchState::Failed;
        if (auto s = w.transitionAttempt(attempt, DispatchState::Dispatched, target, recorded, std::nullopt, t); !s.ok()) return s.error();
        auto e = w.journalEntry(attempt);
        if (!e.ok()) return e.error();
        if (e.value()) {
            JournalEntry entry = *e.value();
            entry.responseState = step.classification.incomplete ? ResponseState::Incomplete
                                : target == DispatchState::Uncertain ? ResponseState::None
                                                                     : ResponseState::Complete;
            entry.updatedAt = t;
            if (auto s = w.updateJournalEntry(entry); !s.ok()) return s.error();
        }
        const std::string reason = std::string(retryActionName(step.action)) + ": " + failure.code.substr(0, 64);
        if (!keepTaskStatus_)
            if (auto s = w.setTaskStatus(task, taskStatusFor(step.action), reason, t); !s.ok()) return s.error();
        if (auto s = appendEvent(w, "attempt.retry_decision", attempt, decisionPayload(step, task, failure, limits_)); !s.ok()) return s.error();
        if (auto s = w.commit(); !s.ok()) return s.error();
    }
    if (step.action != RetryAction::RetryNow) return step;
    IntentInput in;
    in.task = task;
    in.reserveMicros = next.reserveMicros;
    in.billable = next.billable;
    in.requestDigest = next.requestDigest;
    in.budgetLimitMicros = next.budgetLimitMicros;
    in.retryOf = attempt;
    in.providerAttempt = next.providerAttempt;  // MG-494: linked reservation (charged once)
    auto intent = journal_->recordIntent(in);
    if (intent.ok()) {
        step.retryAttempt = intent.value().attempt;
        return step;
    }
    if (intent.error().code == "ws.journal.invalid" || intent.error().code == "ws.service.read_only") return intent.error();
    // Budget or persistence refusal: nothing more is sent; the task ends failed with the reason.
    step.action = RetryAction::BudgetRefused;
    step.explanation = explanationFor(step.action, step.attemptNumber, limits_);
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    const UtcTime t = utcNow();
    if (!keepTaskStatus_)
        if (auto s = w.setTaskStatus(task, TaskStatus::Failed, "retry refused: " + intent.error().code, t); !s.ok()) return s.error();
    Json j = Json::object();
    j["actor"] = "system";
    j["attempt"] = attempt.str();
    j["task"] = task.str();
    j["reason"] = intent.error().code == "ws.journal.budget" ? std::string("budget") : intent.error().code;
    if (auto s = appendEvent(w, "attempt.retry_refused", attempt, j.dump()); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return step;
}

Status RetryPolicy::checkRetryable(const AttemptId& attempt, const Actor& actor, int* number) {
    if (actor.kind != ActorKind::User) return Status::fail("ws.retry.not_permitted", "only the person can authorise a retry");
    if (auto s = validateRetryLimits(limits_); !s.ok()) return s;
    auto rd = journal_->store().read();
    if (!rd.ok()) return rd.error();
    auto a = rd.value()->attempt(attempt);
    if (!a.ok()) return a.error();
    if (!a.value()) return Status::fail("ws.retry.not_found", "no attempt " + attempt.str());
    auto succ = successorOf(*rd.value(), *a.value());
    if (!succ.ok()) return succ.error();
    if (succ.value()) return Status::fail("ws.retry.fork", "attempt " + attempt.str() + " was already retried by " + succ.value()->str());
    auto c = chainIn(*rd.value(), attempt);
    if (!c.ok()) return c.error();
    *number = static_cast<int>(c.value().size());
    if (*number >= limits_.maxAttempts)
        return Status::fail("ws.retry.exhausted", "the request was already tried " + std::to_string(*number) + " times (maximum " +
                                                      std::to_string(limits_.maxAttempts) + ")");
    return okStatus();
}

Result<AttemptId> RetryPolicy::explicitRetry(const AttemptId& attempt, const Actor& actor, const RetryRequest& next,
                                             bool acknowledgePossibleDuplicateCharge) {
    using R = Result<AttemptId>;
    int number = 0;
    if (auto s = checkRetryable(attempt, actor, &number); !s.ok()) return s.error();
    WorkspaceStore& store = journal_->store();
    std::optional<AttemptRecord> a;
    std::optional<JournalEntry> e;
    {
        auto rd = store.read();
        if (!rd.ok()) return rd.error();
        auto ar = rd.value()->attempt(attempt);
        if (!ar.ok()) return ar.error();
        a = ar.value();
        auto er = rd.value()->journalEntry(attempt);
        if (!er.ok()) return er.error();
        e = er.value();
    }
    const bool incomplete = a->state == DispatchState::Failed && e && e->responseState == ResponseState::Incomplete;
    if (a->state == DispatchState::Uncertain || incomplete) {
        // MG-341: the person's decision about a request whose outcome is unknown.
        ResolveOptions o;
        o.acknowledgePossibleDuplicateCharge = acknowledgePossibleDuplicateCharge;
        o.newRequestDigest = next.requestDigest;
        o.reserveMicros = next.reserveMicros;
        o.budgetLimitMicros = next.budgetLimitMicros;
        o.keepTaskStatus = keepTaskStatus_;
        auto r = journal_->resolve(attempt, Resolution::Retry, actor, o);
        if (!r.ok()) return r.error();
        if (!r.value().retryAttempt) return R::fail("ws.retry.state", "the decision did not create a retry");
        return *r.value().retryAttempt;
    }
    if (a->state != DispatchState::Failed)
        return R::fail("ws.retry.state", "attempt " + attempt.str() + " is " + std::string(dispatchStateName(a->state)) + "; it cannot be retried");
    IntentInput in;
    in.task = a->task;
    in.reserveMicros = next.reserveMicros;
    in.billable = next.billable;
    in.requestDigest = next.requestDigest;
    in.budgetLimitMicros = next.budgetLimitMicros;
    in.retryOf = attempt;
    auto intent = journal_->recordIntent(in);
    if (!intent.ok()) return intent.error();
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    if (!keepTaskStatus_)
        if (auto s = w.setTaskStatus(a->task, TaskStatus::Queued, "explicit retry, attempt " + std::to_string(number + 1), utcNow()); !s.ok())
            return s.error();
    Json j = Json::object();
    j["actor"] = actor.label();
    j["attempt"] = attempt.str();
    j["retry_attempt"] = intent.value().attempt.str();
    j["attempt_number"] = number + 1;
    if (auto s = appendEvent(w, "attempt.retry_explicit", attempt, j.dump()); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return intent.value().attempt;
}

Result<AttemptId> RetryPolicy::retryAfterPause(const AttemptId& paused, const ProviderAttemptId& ledgerAttempt, const Actor& actor,
                                               const std::string& requestDigest) {
    using R = Result<AttemptId>;
    int number = 0;
    if (auto s = checkRetryable(paused, actor, &number); !s.ok()) return s.error();
    WorkspaceStore& store = journal_->store();
    TaskId task;
    bool billable = true;
    {
        auto rd = store.read();
        if (!rd.ok()) return rd.error();
        auto a = rd.value()->attempt(paused);
        if (!a.ok()) return a.error();
        if (a.value()->state != DispatchState::Failed) return R::fail("ws.retry.state", "attempt " + paused.str() + " is not a paused failure");
        task = a.value()->task;
        auto e = rd.value()->journalEntry(paused);
        if (!e.ok()) return e.error();
        if (e.value()) billable = e.value()->billable;
        auto events = rd.value()->eventsFor(paused.str());
        if (!events.ok()) return events.error();
        bool wasPaused = false;
        for (const auto& ev : events.value()) {
            if (ev.kind != "attempt.retry_decision") continue;
            auto j = Json::parse(ev.payload);
            if (j.ok() && j.value()["action"].asString() == "pause") wasPaused = true;
        }
        if (!wasPaused) return R::fail("ws.retry.state", "attempt " + paused.str() + " was not paused");
    }
    IntentInput in;
    in.task = task;
    in.reserveMicros = 0;  // the ledger attempt holds the reservation: charged once
    in.billable = billable;
    in.requestDigest = requestDigest;
    in.retryOf = paused;
    in.providerAttempt = ledgerAttempt;
    auto intent = journal_->recordIntent(in);
    if (!intent.ok()) return intent.error();
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    if (!keepTaskStatus_)
        if (auto s = w.setTaskStatus(task, TaskStatus::Queued, "wait and retry, attempt " + std::to_string(number + 1), utcNow()); !s.ok())
            return s.error();
    Json j = Json::object();
    j["actor"] = actor.label();
    j["attempt"] = paused.str();
    j["retry_attempt"] = intent.value().attempt.str();
    j["provider_attempt"] = ledgerAttempt.str();
    j["attempt_number"] = number + 1;
    if (auto s = appendEvent(w, "attempt.retry_after_pause", paused, j.dump()); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return intent.value().attempt;
}

Result<RetryRun> runWithRetryPolicy(RetryPolicy& policy, ai::ModelProvider& provider, const ai::StructuredRequest& request,
                                    const IntentInput& first, const RetryRunOptions& options) {
    RetryRun run;
    const auto* link = options.ledger ? &*options.ledger : nullptr;
    if (link && (!link->port || !link->adopt))
        return Result<RetryRun>::fail("ws.retry.ledger", "a ledger link needs its budget port and the chain's adopt function");
    if (link && first.reserveMicros != 0)
        return Result<RetryRun>::fail("ws.journal.invalid", "a request linked to a provider ledger attempt keeps no reservation of its own");
    // MG-4314: a text that is too long is refused before an intent, a reservation or a send exists.
    if (const auto refusal = provider.refusalBeforeSend(request); refusal && refusal->code == ai::kPrivacyTextTooLong) {
        run.stoppedBy = Error{refusal->code, refusal->message};
        return run;
    }
    // MG-494: the ledger attempt that holds the money of the attempt about to be dispatched.
    std::optional<ProviderAttemptId> ledgerAttempt;
    AttemptId current;
    if (link) {
        auto linked = recordLinkedIntent(policy.journal(), *link->port, link->reservation, first);
        if (!linked.ok()) return linked.error();
        current = linked.value().intent.attempt;
        ledgerAttempt = linked.value().reservation.id;
    } else {
        auto intent = policy.journal().recordIntent(first);
        if (!intent.ok()) return intent.error();
        current = intent.value().attempt;
    }
    RetryRequest next;
    next.requestDigest = first.requestDigest;
    next.reserveMicros = first.reserveMicros;
    next.budgetLimitMicros = first.budgetLimitMicros;
    next.billable = first.billable;
    // Only for reservations that were never sent: a failed release keeps too much reserved, never too little.
    auto release = [&](const ProviderAttemptId& id) {
        (void)link->port->settle(id, Settlement{SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "retry.not_used"});
    };
    for (;;) {
        run.attempts.push_back(current);
        if (options.stop && options.stop->stop_requested()) {
            run.stoppedBy = Error{"orch.retry.cancelled", "the run was cancelled; the recorded request was not sent"};
            return run;
        }
        if (options.admit) {
            if (auto s = options.admit(); !s.ok()) {
                run.stoppedBy = s.error();
                return run;
            }
        }
        ai::StructuredResponse response;
        // MG-494: the chain uses this attempt's linked reservation instead of reserving again (arming only, no I/O; a
        // refusal happens before the dispatch mark, so nothing is recorded as sent).
        if (ledgerAttempt)
            if (auto s = link->adopt(*ledgerAttempt); !s.ok()) return s.error();
        auto sent = policy.journal().dispatch(current, [&](DispatchPermit permit) -> Status {
            if (auto s = permit.consume(); !s.ok()) return s;
            ++run.requestsSent;
            response = provider.send(request);
            return okStatus();
        });
        if (!sent.ok()) return sent.error();
        if (response.ok) {
            run.response = std::move(response);
            run.succeeded = current;
            return run;
        }
        Usage usage;
        if (response.usage.reported) {
            usage.known = true;
            usage.inputTokens = response.usage.inputTokens + response.usage.cacheCreationInputTokens + response.usage.cacheReadInputTokens;
            usage.outputTokens = response.usage.outputTokens;
        }
        // MG-494: the successor's money is reserved in the ledger first, so its intent can link it; a reservation that
        // the decision does not use is released at no charge. A refused reservation leaves the successor unlinked: the
        // chain's own budget layer then refuses to send it.
        next.providerAttempt.reset();
        if (link) {
            auto reserved = link->port->reserve(link->reservation);
            if (reserved.ok()) next.providerAttempt = reserved.value().id;
        }
        auto step = policy.onFailure(current, response.failure, usage, next);
        if (!step.ok()) {
            if (next.providerAttempt) release(*next.providerAttempt);
            return step.error();
        }
        run.steps.push_back(step.value());
        if (step.value().action != RetryAction::RetryNow || !step.value().retryAttempt) {
            if (next.providerAttempt) release(*next.providerAttempt);
            return run;
        }
        current = *step.value().retryAttempt;
        ledgerAttempt = next.providerAttempt;
    }
}

}  // namespace mg::ws
