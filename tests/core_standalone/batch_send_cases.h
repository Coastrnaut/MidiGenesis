#pragma once
// MG-1330: the mock route and the planted batch shared by the batch tests. Nothing here can reach a provider.
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/batch_send.h"

namespace mg::test::batch {

// A planted statement, not a provider's.
inline ai::RetentionDisclosure retention() {
    ai::RetentionDisclosure d;
    d.summary = "The mock keeps a batch for 3 days.";
    d.sourceUrl = "https://example.invalid/retention";
    d.checkedOn = "2026-01-02";
    return d;
}

// Answers as told and counts what it received.
class MockRoute : public ai::BatchRoute {
public:
    ai::BatchSubmitReply submit(const std::vector<ai::BatchItem>& items) override {
        ++submissions;
        received = items;
        if (whileSubmitting) whileSubmitting();
        return reply;
    }
    ai::BatchResultsReply results(const std::string&) override { return answer; }
    ai::BatchStopReply cancel(const std::string&) override {
        ++cancels;
        return stopReply;
    }
    ai::RetentionDisclosure retention() const override { return kept; }
    std::string destination() const override { return address; }

    ai::BatchSubmitReply reply{ai::BatchSubmitReply::Outcome::Accepted, "batch-1", ""};
    ai::BatchResultsReply answer{true, false, {}, "working"};
    ai::BatchStopReply stopReply{ai::BatchStopReply::Outcome::Accepted, ""};
    std::vector<ai::BatchItem> received;
    ai::RetentionDisclosure kept = batch::retention();
    std::string address = "mock://one";
    int submissions = 0, cancels = 0;
    std::function<void()> whileSubmitting;
};

// Gives back replies recorded earlier, by request fingerprint. A request without a recording gets no result.
class ReplayRoute : public ai::BatchRoute {
public:
    ai::BatchSubmitReply submit(const std::vector<ai::BatchItem>& items) override {
        for (auto i = items.rbegin(); i != items.rend(); ++i)
            if (auto r = recorded.find(ai::batchFingerprint(i->request)); r != recorded.end()) found.push_back({i->name, r->second});
        return {ai::BatchSubmitReply::Outcome::Accepted, "replay-1", ""};
    }
    ai::BatchResultsReply results(const std::string&) override { return {true, true, found, ""}; }
    ai::BatchStopReply cancel(const std::string&) override { return {ai::BatchStopReply::Outcome::Refused, "a replay has ended"}; }
    ai::RetentionDisclosure retention() const override { return batch::retention(); }

    std::map<std::string, ai::StructuredResponse> recorded;
    std::vector<ai::BatchResult> found;
};

inline ai::BatchItem item(const std::string& name, const std::string& text) {
    ai::BatchItem i;
    i.request.content = ai::SongContent::noSong();
    i.name = name;
    i.request.model = "m";
    i.request.system = "Stable instructions.";
    i.request.turns = {{"user", text, {}, {}, {}}};
    i.request.maxTokens = 100;
    return i;
}

inline ai::StructuredResponse answer(const std::string& text, std::int64_t in = 40, std::int64_t out = 20) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.model = "m";
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.inputTokens = in;
    r.usage.outputTokens = out;
    r.usage.reported = true;
    return r;
}

inline ai::PriceTable prices() {
    ai::PriceTable t;
    (void)t.set({"m", 3.0, 15.0, 3.75, 0.30, "USD"});
    return t;
}

inline ai::BatchConditions ready() {
    ai::BatchConditions c;
    c.optedIn = c.consentRecorded = true;
    c.limits.maxRequests = 10;
    c.limits.maxInputTokens = 10000;
    c.limits.maxOutputTokens = 1000;
    c.limits.maxTotalTokens = 11000;
    c.limits.maxCost = 1.0;
    return c;
}

}  // namespace mg::test::batch
