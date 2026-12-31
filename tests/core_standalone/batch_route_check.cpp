// MG-1330 (CAP-0044) Qt-free check backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout: a batch is offered and sent
// only with the person's opt-in, recorded consent and a passed check of every limit; one accepted offer leads to at most
// one submission; results are matched by name and booked. Mock and replay routes only: nothing can be sent.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/ai/audit.h"
#include "batch_send_cases.h"
#include "midigenesis/ai/batch_route.h"

namespace {
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

BatchRouteInput ready() {
    BatchRouteInput in;
    in.optedIn = true;
    in.consentRecorded = true;
    in.limits.maxRequests = 10;
    in.limits.maxInputTokens = 10000;
    in.limits.maxOutputTokens = 4000;
    in.limits.maxTotalTokens = 12000;
    in.limits.maxCost = 1.0;
    in.spent.requestsSent = 3;
    in.spent.inputTokens = 3000;
    in.spent.outputTokens = 900;
    in.spent.knownCost = 0.40;
    in.estimate.inputTokens = 1200;
    in.estimate.outputTokens = 1024;
    in.estimate.cost.known = true;
    in.estimate.cost.amount = 0.05;
    in.estimate.cost.currency = "USD";
    in.uncachedAdds = in.estimate.cost;
    return in;
}

void expectRefused(const BatchRouteInput& in, const char* code, const std::string& what, const std::string& dim = {}) {
    const auto d = decideBatchRoute(in);
    check(!d.allowed, what + ": refused");
    check(d.code == code, what + ": code " + d.code);
    check(d.message.find("nothing was sent") != std::string::npos, what + ": says nothing was sent");
    if (!dim.empty()) check(d.message.find(dim) != std::string::npos, what + ": names " + dim);
}

namespace batch = mg::test::batch;

// A sender with its mock route, conditions and saved records in one place.
struct Bench {
    batch::MockRoute route;
    BatchConditions now = batch::ready();
    BudgetLedger ledger;
    std::vector<BatchRecord> saved;
    bool saveWorks = true;
    int submissionsAtFirstSave = -1;
    BatchSender sender{route,
                       [this](const std::string&) {
                           auto c = now;
                           c.spent = ledger.totals();
                           return c;
                       },
                       batch::prices(), PrivacyPolicy{},
                       [this](const BatchRecord& r) -> mg::Status {
                           if (!saveWorks) return mg::Status::fail("disk", "full");
                           if (saved.empty()) submissionsAtFirstSave = route.submissions;
                           saved.push_back(r);
                           return mg::okStatus();
                       },
                       ledger};
    std::vector<BatchItem> items{batch::item("a", "Write bar 1."), batch::item("b", "Write bar 2."), batch::item("c", "Write bar 3.")};

    int accepted() {
        const auto o = sender.offer(items);
        sender.accept(o.id);
        return o.id;
    }
};

void offers() {
    // 1-4: each missing condition, for the three requests together.
    Bench b;
    b.now.optedIn = false;
    check(b.sender.offer(b.items).code == kBatchNotOptedInCode, "US2-1 offer without opt-in");
    b.now = batch::ready();
    b.now.consentRecorded = false;
    check(b.sender.offer(b.items).code == kBatchConsentMissingCode, "US2-2 offer without consent");
    b.now = batch::ready();
    b.now.limits.maxRequests = 2;
    const auto over = b.sender.offer(b.items);
    check(over.code == kBatchOverCapCode && over.message.find("requests") != std::string::npos, "US2-3 three requests over a limit of two");
    b.now = batch::ready();
    b.now.limits.maxOutputTokens = 299;
    check(b.sender.offer(b.items).code == kBatchOverCapCode, "US2-3 the outputs are added up");
    b.now = batch::ready();
    auto unpriced = b.items;
    for (auto& i : unpriced) i.request.model = "no-price";
    check(b.sender.offer(unpriced).code == kBatchCapUncheckedCode, "US2-4 cost limit and unknown cost");
    // The offer states its amounts.
    const auto o = b.sender.offer(b.items);
    check(o.allowed && o.checked.requests == 3 && o.checked.estimate.outputTokens == 300, "offer amounts");
    const std::string text = o.text();
    for (const char* part : {"3 requests", "at most", "as if nothing were cached", "allowance", "24 hours"})
        check(text.find(part) != std::string::npos, std::string("offer states: ") + part);
    // Not one batch.
    check(b.sender.offer({}).code == kBatchInvalidCode, "empty batch");
    check(b.sender.offer(std::vector<BatchItem>(101, b.items[0])).code == kBatchInvalidCode, "101 requests");
    auto bad = b.items;
    bad[1].name = "a";
    check(b.sender.offer(bad).code == kBatchInvalidCode, "repeated name");
    bad = b.items;
    bad[1].name = "";
    check(b.sender.offer(bad).code == kBatchInvalidCode, "empty name");
    bad = b.items;
    bad[1].request.model = "other";
    check(b.sender.offer(bad).code == kBatchInvalidCode, "mixed models");
    check(b.route.submissions == 0, "no offer contacts the route");
}

void sends() {
    {  // 5: one submission, filtered, after the record was saved.
        Bench b;
        b.items[0].request.turns[0].text = "Write bar 1. Contact me at planted@example.com";
        const auto r = b.sender.send(b.accepted(), b.items);
        check(r.ok && b.route.submissions == 1 && b.route.received.size() == 3, "US2-5 one submission with every request");
        check(b.route.received.size() == 3 && b.route.received[2].name == "c", "US2-5 names kept");
        check(!b.route.received.empty() && b.route.received[0].request.turns[0].text.find("planted@example.com") == std::string::npos,
              "US2-5 personal data removed");
        check(b.submissionsAtFirstSave == 0, "US2-5 saved before the submission");
        check(b.saved.size() == 2 && b.saved[0].state == BatchState::Saved && b.saved[1].state == BatchState::Submitted, "US2-5 record states");
        check(!b.saved.empty() && b.saved[0].toJson().dump().find("Write bar") == std::string::npos, "US2-5 the record holds no text");
    }
    {  // 6: not accepted, changed.
        Bench b;
        const auto o = b.sender.offer(b.items);
        check(b.sender.send(o.id, b.items).code == kBatchNotAcceptedCode, "US2-6 nobody accepted");
        check(!b.sender.accept(99) && b.sender.send(99, b.items).code == kBatchNotAcceptedCode, "US2-6 unknown offer");
        b.sender.accept(o.id);
        auto changed = b.items;
        changed[2].request.turns[0].text = "Write bar 4.";
        check(b.sender.send(o.id, changed).code == kBatchOfferChangedCode, "US2-6 changed request");
        changed = b.items;
        changed.pop_back();
        check(b.sender.send(o.id, changed).code == kBatchOfferChangedCode, "US2-6 fewer requests");
        check(b.route.submissions == 0, "US2-6 route untouched");
    }
    {  // 7: conditions change between the offer and the send.
        Bench b;
        const int id = b.accepted();
        b.now.consentRecorded = false;
        check(b.sender.send(id, b.items).code == kBatchConsentMissingCode, "US2-7 consent withdrawn");
        b.now = batch::ready();
        b.now.optedIn = false;
        check(b.sender.send(id, b.items).code == kBatchNotOptedInCode, "US2-7 opt-in withdrawn");
        b.now = batch::ready();
        b.now.limits.maxRequests = 2;
        check(b.sender.send(id, b.items).code == kBatchOverCapCode, "US2-7 limit reached");
        check(b.route.submissions == 0, "US2-7 route untouched");
    }
    {  // 8: the record cannot be saved.
        Bench b;
        const int id = b.accepted();
        b.saveWorks = false;
        check(b.sender.send(id, b.items).code == kBatchNotSavedCode && b.route.submissions == 0, "US2-8 not saved, not sent");
    }
    {  // 9: unknown outcome, and any second use of an offer.
        Bench b;
        b.route.reply = {BatchSubmitReply::Outcome::Unknown, "", "connection lost"};
        const int id = b.accepted();
        check(b.sender.send(id, b.items).code == kBatchUncertainCode, "US2-9 unknown outcome reported");
        check(b.sender.send(id, b.items).code == kBatchUncertainCode && b.route.submissions == 1, "US2-9 never resent");
        check(b.ledger.totals().requestsSent == 3 && b.ledger.totals().outputTokens == 300, "US2-9 booked at the worst case");
        Bench used;
        const int again = used.accepted();
        check(used.sender.send(again, used.items).ok, "first use");
        check(used.sender.send(again, used.items).code == kBatchOfferUsedCode && used.route.submissions == 1, "one submission per offer");
        Bench refused;
        refused.route.reply = {BatchSubmitReply::Outcome::Refused, "", "no"};
        const int no = refused.accepted();
        check(refused.sender.send(no, refused.items).code == kBatchRefusedCode && refused.ledger.attempts().empty(), "a refused batch costs nothing");
    }
    {  // A submitted batch counts in later checks until it is booked.
        Bench b;
        b.now.limits.maxRequests = 5;
        check(b.sender.send(b.accepted(), b.items).ok, "first batch");
        check(b.sender.offer(b.items).code == kBatchOverCapCode, "FR-021 open batch counted");
    }
}

void collects() {
    {  // 10: any order, one failed, one missing.
        Bench b;
        check(b.sender.send(b.accepted(), b.items).ok, "sent");
        check(b.sender.collect("batch-1").pending && b.ledger.attempts().empty(), "still working: nothing booked");
        StructuredResponse failed;
        failed.failure = makeFailure(FailureKind::ServerError, "http.500", "error", 500);
        failed.failure.knownFree = true;  // MG-5240: as the route marks it at Claude's own address
        b.route.answer = {true, true, {{"b", failed}, {"a", batch::answer("bar one")}}, ""};
        const auto c = b.sender.collect("batch-1");
        check(c.ok && c.items.size() == 3, "US2-10 collected");
        if (c.items.size() == 3) {
            check(c.items[0].name == "a" && c.items[0].response.ok && c.items[0].response.text == "bar one", "US2-10 a");
            check(!c.items[1].response.ok && !c.items[1].missing, "US2-10 b failed");
            check(c.items[2].missing, "US2-10 c missing");
        }
        const auto& at = b.ledger.attempts();
        check(at.size() == 3 && at[0].usageReported && at[0].chargedInput == 40 && at[1].chargedInput == 0 && at[2].chargedOutput == 100,
              "FR-015 reported, not billed, worst case");
        check(b.saved.back().state == BatchState::Finished && b.sender.collect("batch-1").code == kBatchUnknownCode, "closed after collecting");
    }
    for (const char* extra : {"zzz", "a"}) {  // 11: unknown or repeated name.
        Bench b;
        check(b.sender.send(b.accepted(), b.items).ok, "sent");
        b.route.answer = {true, true, {{"a", batch::answer("one")}, {extra, batch::answer("two")}}, ""};
        const auto c = b.sender.collect("batch-1");
        check(!c.ok && c.code == kBatchResultsMismatchCode && c.items.empty() && b.ledger.attempts().empty(), std::string("US2-11 ") + extra);
    }
    {  // Cancelled: nothing resent, what is missing is booked at the worst case. MG-4316: only when the provider has ended it.
        Bench b;
        check(b.sender.send(b.accepted(), b.items).ok, "sent");
        auto c = b.sender.cancel("batch-1");
        check(b.route.cancels == 1 && b.route.submissions == 1 && c.pending && !c.closed && c.items.empty() && b.ledger.attempts().empty(),
              "a stop that was only accepted closes and books nothing");
        b.route.answer = {true, true, {}, ""};
        c = b.sender.collect("batch-1");
        check(b.route.submissions == 1 && c.items.size() == 3 && b.ledger.totals().outputTokens == 300, "cancelled batch");
        check(b.saved.back().state == BatchState::Cancelled, "cancelled state");
    }
    {  // Replay: recorded answers come back to their own requests; an untrusted reply is denied.
        const std::vector<BatchItem> items{batch::item("x", "One."), batch::item("y", "Two."), batch::item("z", "Three.")};
        batch::ReplayRoute replay;
        replay.recorded[batchFingerprint(items[0].request)] = batch::answer("first");
        replay.recorded[batchFingerprint(items[1].request)] = batch::answer(std::string(300 * 1024, 'x'));
        BudgetLedger ledger;
        BatchSender sender(replay, [](const std::string&) { return batch::ready(); }, batch::prices(), PrivacyPolicy{},
                           [](const BatchRecord&) { return mg::okStatus(); }, ledger);
        const auto o = sender.offer(items);
        sender.accept(o.id);
        check(sender.send(o.id, items).ok, "replay sent");
        const auto c = sender.collect("replay-1");
        check(c.ok && c.items.size() == 3 && c.items[0].response.text == "first" && c.items[2].missing, "replayed answers");
        check(c.items.size() == 3 && !c.items[1].response.ok && c.items[1].response.text.empty(), "FR-014 oversized reply denied");
        check(ledger.attempts().size() == 3 && ledger.attempts()[1].usageReported, "a denied reply is still booked");
    }
}

// MG-4948: a record that could not be written is named, kept and written later; until then nothing new is sent.
void unsavedRecords() {
    for (const bool stop : {true, false}) {
        const std::string what = stop ? "stopped: " : "collected: ";
        Bench b;
        check(b.sender.send(b.accepted(), b.items).ok && b.sender.unsavedRecords().empty(), what + "sent and recorded");
        const std::string key = b.sender.recordKey("batch-1");
        b.route.answer = {true, true, {{"a", batch::answer("one")}, {"b", batch::answer("two")}, {"c", batch::answer("three")}}, ""};
        const int waiting = b.accepted();  // accepted before the failure
        b.saveWorks = false;
        const auto c = stop ? b.sender.cancel("batch-1") : b.sender.collect("batch-1");
        check(c.ok && c.items.size() == 3 && c.unsavedRecord == key, what + "the results are there and the record is named");
        check(b.route.cancels == (stop ? 1 : 0), what + "the provider is asked to stop although the write fails");
        check(b.sender.unsavedRecords() == std::vector<std::string>{key} && !b.sender.saveAgain(), what + "kept while writing fails");
        const auto booked = b.ledger.attempts().size();
        const auto o = b.sender.offer(b.items);
        check(!o.allowed && o.code == kBatchRecordUnsavedCode && o.text().find("nothing was sent") != std::string::npos, what + "no offer");
        check(b.sender.send(waiting, b.items).code == kBatchRecordUnsavedCode && b.route.submissions == 1, what + "no new batch");
        // A restart now: the file still says "submitted". The batch is open again and never sent again.
        check(b.saved.back().state == BatchState::Submitted, what + "the file holds the older state");
        Bench later;
        check(later.sender.resume(b.saved.back()) == BatchState::Submitted && later.sender.openBatches().size() == 1 && later.route.submissions == 0,
              what + "open after a restart, not sent");
        b.saveWorks = true;
        const std::size_t before = b.saved.size();
        check(b.sender.saveAgain() && b.saved.size() == before + 1, what + "written once");
        check(b.saved.back().key == key && b.saved.back().state == (stop ? BatchState::Cancelled : BatchState::Finished), what + "with its newest state");
        check(b.sender.saveAgain() && b.saved.size() == before + 1, what + "nothing left to write");
        check(b.ledger.attempts().size() == booked && booked == 3 && b.route.submissions == 1, what + "booked once, sent once");
        b.route.reply.batchId = "batch-2";
        check(b.sender.send(waiting, b.items).ok, what + "the accepted offer was not used up");
    }
    {  // The record can't be updated just after sending: it holds the provider's name, so it is kept too.
        batch::MockRoute route;
        BudgetLedger ledger;
        std::vector<BatchRecord> saved;
        int writes = 0;
        bool works = true;
        BatchSender sender(route, [](const std::string&) { return batch::ready(); }, batch::prices(), PrivacyPolicy{},
                           [&](const BatchRecord& r) -> mg::Status {
                               if (++writes > 1 && !works) return mg::Status::fail("disk", "full");
                               saved.push_back(r);
                               return mg::okStatus();
                           },
                           ledger);
        const std::vector<BatchItem> items{batch::item("a", "One.")};
        const auto o = sender.offer(items);
        sender.accept(o.id);
        works = false;
        check(sender.send(o.id, items).ok && sender.unsavedRecords().size() == 1 && saved.size() == 1, "after sending: kept");
        route.answer = {true, true, {{"a", batch::answer("one")}}, ""};  // MG-4316: only an ended batch is closed
        (void)sender.cancel("batch-1");  // the newer state replaces the older
        check(sender.unsavedRecords().size() == 1, "after sending: one record, one state");
        works = true;
        check(sender.saveAgain() && saved.size() == 2 && saved.back().state == BatchState::Cancelled && saved.back().batchId == "batch-1",
              "after sending: only the newest state is written");
        check(BatchRecord::fromJson(saved.back().toJson()).ok(), "after sending: a closed record can be read again");
    }
    {  // MG-4948 with MG-4316: the disk works again when Stop is accepted. The older unsaved state is not written over the mark.
        batch::MockRoute route;  // still working after the stop
        BudgetLedger ledger;
        std::vector<BatchRecord> saved;
        bool works = true;
        BatchSender sender(route, [](const std::string&) { return batch::ready(); }, batch::prices(), PrivacyPolicy{},
                           [&](const BatchRecord& r) -> mg::Status {
                               if (!works) return mg::Status::fail("disk", "full");
                               saved.push_back(r);
                               if (r.state == BatchState::Saved) works = false;  // the record is on the disk, its next state is not
                               return mg::okStatus();
                           },
                           ledger);
        const std::vector<BatchItem> items{batch::item("a", "One.")};
        const auto o = sender.offer(items);
        sender.accept(o.id);
        check(sender.send(o.id, items).ok && sender.unsavedRecords().size() == 1, "stop after a failed save: sent, not recorded");
        const std::string key = sender.recordKey("batch-1");
        auto c = sender.cancel("batch-1");
        check(!c.closed && !c.stopAccepted.empty() && c.recordUnsaved && c.unsavedRecord == key, "stop after a failed save: the open batch's record is named");
        works = true;
        c = sender.cancel("batch-1");
        check(!c.closed && !c.recordUnsaved && c.unsavedRecord.empty() && sender.unsavedRecords().empty(), "stop after a failed save: saved now");
        check(!saved.back().stopAccepted.empty() && saved.back().stopAccepted == sender.stopAccepted("batch-1"), "stop after a failed save: with the mark");
    }
    {  // The same, and the disk works again before the first Stop.
        batch::MockRoute route;
        BudgetLedger ledger;
        std::vector<BatchRecord> saved;
        bool works = true;
        BatchSender sender(route, [](const std::string&) { return batch::ready(); }, batch::prices(), PrivacyPolicy{},
                           [&](const BatchRecord& r) -> mg::Status {
                               if (!works) return mg::Status::fail("disk", "full");
                               saved.push_back(r);
                               return mg::okStatus();
                           },
                           ledger);
        const std::vector<BatchItem> items{batch::item("a", "One.")};
        const auto o = sender.offer(items);
        sender.accept(o.id);
        route.whileSubmitting = [&] { works = false; };
        check(sender.send(o.id, items).ok && sender.unsavedRecords().size() == 1 && saved.size() == 1, "first stop after a failed save: sent, not recorded");
        works = true;
        const auto c = sender.cancel("batch-1");
        check(!c.closed && !c.recordUnsaved && sender.unsavedRecords().empty(), "first stop after a failed save: saved");
        check(saved.back().state == BatchState::Submitted && !saved.back().stopAccepted.empty(), "first stop after a failed save: the mark is the last thing written");
    }
}

// MG-4316: what a stop does to the record (data-model.md): what the provider answered to the stop, and what it says of the batch.
void stops() {
    using mg::Json;
    using mg::JsonObject;
    using Outcome = BatchStopReply::Outcome;
    enum class At { Working, WorkingStopBegun, Ended, EndedStopBegun, Mismatch, NoAnswer };
    struct Row {
        const char* what;
        Outcome stop;
        At at;
        std::optional<BatchState> closed;  // empty: stays open
        bool marked;                       // the open record says that a stop was accepted
    };
    const Row rows[] = {
        {"accepted, ended", Outcome::Accepted, At::Ended, BatchState::Cancelled, false},
        {"accepted, working", Outcome::Accepted, At::Working, std::nullopt, true},
        {"accepted, state not known", Outcome::Accepted, At::NoAnswer, std::nullopt, true},
        {"accepted, results do not match", Outcome::Accepted, At::Mismatch, std::nullopt, true},
        {"refused, ended", Outcome::Refused, At::Ended, BatchState::Finished, false},
        {"refused, working", Outcome::Refused, At::Working, std::nullopt, false},
        {"refused, stop begun elsewhere", Outcome::Refused, At::EndedStopBegun, BatchState::Cancelled, false},
        {"not sent, state not known", Outcome::NotSent, At::NoAnswer, std::nullopt, false},
        {"not sent, ended", Outcome::NotSent, At::Ended, BatchState::Finished, false},
        {"unknown, working", Outcome::Unknown, At::Working, std::nullopt, false},
        {"unknown, stopping", Outcome::Unknown, At::WorkingStopBegun, std::nullopt, false},
        {"unknown, ended after a begun stop", Outcome::Unknown, At::EndedStopBegun, BatchState::Cancelled, false},
        {"unknown, results do not match", Outcome::Unknown, At::Mismatch, std::nullopt, false},
    };
    for (const Row& row : rows) {
        const std::string what = std::string("MG-4316 ") + row.what;
        Bench b;
        check(b.sender.send(b.accepted(), b.items).ok, "sent");
        const std::string before = b.saved.back().toJson().dump();
        const auto savedBefore = b.saved.size();
        b.route.stopReply = {row.stop, row.stop == Outcome::Accepted ? "" : "because"};
        BatchResultsReply& a = b.route.answer;
        a.ok = row.at != At::NoAnswer;
        a.finished = row.at == At::Ended || row.at == At::EndedStopBegun || row.at == At::Mismatch;
        a.stopBegun = row.at == At::WorkingStopBegun || row.at == At::EndedStopBegun;
        if (a.finished) a.results = {{row.at == At::Mismatch ? "zzz" : "a", batch::answer("kept")}};
        const auto c = b.sender.cancel("batch-1");
        check(b.route.cancels == 1 && b.route.submissions == 1, what + ": one stop, nothing sent again");
        check(c.stop && c.stop->outcome == row.stop, what + ": the answer is handed on");
        check(!c.recordUnsaved && c.unsavedRecord.empty(), what + ": saved");
        check(c.closed == row.closed, what + ": closed as the provider says");
        const BatchRecord& last = b.saved.back();
        if (row.closed) {
            check(b.sender.openBatches().empty() && last.state == *row.closed && last.stopAccepted.empty(), what + ": closed record");
            check(BatchRecord::fromJson(last.toJson()).ok(), what + ": the closed record can be read again");
            check(c.items.size() == 3 && c.items[0].response.text == "kept" && c.items[1].missing, what + ": every answer is kept");
            check(b.ledger.attempts().size() == 3 && b.ledger.totals().outputTokens == 220, what + ": booked, the missing ones at the worst case");
            const bool outcomes = last.requests[0].outcome == std::optional<std::string>("answered") && last.requests[1].outcome == std::optional<std::string>("cancelled");
            check(outcomes == (*row.closed == BatchState::Cancelled), what + ": outcomes only of a stopped batch");
        } else {
            check(b.sender.openBatches().size() == 1 && c.items.empty() && b.ledger.attempts().empty() && b.sender.openWorst().requestsSent == 3,
                  what + ": open, counted, nothing booked");
            check(b.sender.stopAccepted("batch-1").empty() != row.marked && c.stopAccepted == b.sender.stopAccepted("batch-1"), what + ": the mark");
            check(row.marked ? b.saved.size() == savedBefore + 1 && !last.stopAccepted.empty() : last.toJson().dump() == before, what + ": the record");
        }
    }
    {  // A second press keeps the first time; a record that cannot be saved is said.
        Bench b;
        check(b.sender.send(b.accepted(), b.items).ok, "sent");
        (void)b.sender.cancel("batch-1");
        const std::string first = b.sender.stopAccepted("batch-1");
        const auto saves = b.saved.size();
        b.route.stopReply = {Outcome::Refused, "no"};
        const auto c = b.sender.cancel("batch-1");
        check(!first.empty() && c.stopAccepted == first && b.saved.size() == saves, "MG-4316 the first accepted stop stays");
        // The record: read back as written; another form or another state is not read.
        const Json good = b.saved.back().toJson();
        const auto back = BatchRecord::fromJson(good);
        check(back.ok() && back.value().stopAccepted == first && back.value().toJson().dump() == good.dump(), "MG-4316 the mark is read back");
        for (const char* wrong : {"", "yesterday", "2026-12-23 14:05:00", "2026-12-23T14:05:00", "2026-12-23T14:05:0xZ"}) {
            JsonObject o = good.asObject();
            o["stop_accepted"] = Json(std::string(wrong));
            check(!BatchRecord::fromJson(Json(o)).ok(), std::string("MG-4316 not a time: ") + wrong);
        }
        JsonObject o = good.asObject();
        o["state"] = Json(std::string("finished"));
        check(!BatchRecord::fromJson(Json(o)).ok(), "MG-4316 the mark belongs to a submitted batch");
    }
}
}  // namespace

MG_TEST_MAIN(batch_route_check) {
    // 1-2: no opt-in, then no consent.
    auto in = ready();
    in.optedIn = false;
    expectRefused(in, kBatchNotOptedInCode, "no opt-in");
    in = ready();
    in.consentRecorded = false;
    expectRefused(in, kBatchConsentMissingCode, "no consent");
    // 3: each cap dimension.
    in = ready();
    in.spent.requestsSent = 10;
    expectRefused(in, kBatchOverCapCode, "requests", "requests");
    in = ready();
    in.estimate.inputTokens = 7001;
    expectRefused(in, kBatchOverCapCode, "input", "input_tokens");
    in = ready();
    in.estimate.outputTokens = 3101;
    expectRefused(in, kBatchOverCapCode, "output", "output_tokens");
    in = ready();
    in.limits.maxTotalTokens = 6000;
    expectRefused(in, kBatchOverCapCode, "total", "total_tokens");
    in = ready();
    in.estimate.cost.amount = 0.61;
    expectRefused(in, kBatchOverCapCode, "cost", "cost");
    // 4: a cost cap without a known cost is not skipped.
    in = ready();
    in.estimate.cost.known = false;
    expectRefused(in, kBatchCapUncheckedCode, "unknown cost");
    in = ready();
    in.spent.unknownCostAttempts = 1;
    expectRefused(in, kBatchCapUncheckedCode, "unknown spent cost");
    // 5: all present and within every cap.
    auto d = decideBatchRoute(ready());
    check(d.allowed && d.code.empty() && d.capChecked, "allowed with the cap check run");
    // Unlimited limits pass with the check recorded as run; an unknown cost does not matter without a cost cap.
    in = ready();
    in.limits = BudgetLimits{};
    in.estimate.cost.known = false;
    d = decideBatchRoute(in);
    check(d.allowed && d.capChecked, "unlimited limits");
    // The allowance: the counter plus this batch against the cost limit; requests that could not be counted refuse.
    in = ready();
    in.uncachedBooked.amount = 0.96;
    expectRefused(in, kBatchOverAllowanceCode, "allowance");
    in = ready();
    in.uncachedBooked.notCounted = 1;
    expectRefused(in, kBatchCapUncheckedCode, "uncounted request");
    offers();
    sends();
    collects();
    unsavedRecords();
    stops();
    // The cache-prefix option is hashed only when set.
    StructuredRequest r;
    r.model = "m";
    r.system = "stable";
    r.turns = {{"user", "hi", {}, {}}};
    const std::string off = requestHash(r);
    r.cachePrefix = true;
    const std::string on = requestHash(r);
    check(off != on, "cache prefix recorded in the request hash");
    r.cachePrefix = false;
    check(requestHash(r) == off, "option-off hash unchanged");
    if (failures != 0) return 1;
    std::printf("batch_route_check: OK\n");
    return 0;
}
