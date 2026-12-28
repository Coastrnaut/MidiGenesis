// MG-1329 FR-012 and FR-013 (Qt-free, backlog.cap_0043.us4_batch_answer_other_model): a batch answer from another model than the one asked for is
// paid for, so it is kept and used; the batch record names the model that answered; nothing is sent again; the budget books
// the higher of the two prices, or the worst case when the other price is not known (MG-4969). Mock route only: nothing can be sent.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "batch_send_cases.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/model_names.h"

namespace {
using namespace mg::ai;
namespace batch = mg::test::batch;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

// One sent batch of the requests a, b and c for model "m" (3 and 15 USD per million tokens).
struct Bench {
    batch::MockRoute route;
    BudgetLedger ledger;
    PriceTable prices = batch::prices();
    std::vector<BatchRecord> saved;
    std::vector<BatchItem> items{batch::item("a", "One."), batch::item("b", "Two."), batch::item("c", "Three.")};
    BatchSender sender;

    Bench() : Bench(batch::prices()) {}
    explicit Bench(PriceTable t)
        : prices(std::move(t)),
          sender(route, [](const std::string&) { return batch::ready(); }, prices, PrivacyPolicy{},
                 [this](const BatchRecord& r) -> mg::Status {
                     saved.push_back(r);
                     return mg::okStatus();
                 },
                 ledger) {
        const auto o = sender.offer(items);
        sender.accept(o.id);
        check(sender.send(o.id, items).ok, "sent");
    }
    void answers(const std::string& a, const std::string& b, const std::string& c) {
        route.answer = {true, true, {{"a", from(a)}, {"b", from(b)}, {"c", from(c)}}, ""};
    }
    static StructuredResponse from(const std::string& model) {
        StructuredResponse r = batch::answer("text of " + (model.empty() ? std::string("nobody") : model), 1000000, 100000);
        r.model = model;
        return r;
    }
};

void keptAndNamed() {
    Bench b;
    b.answers("other", "", "m");
    const auto c = b.sender.collect("batch-1");
    check(c.ok && c.items.size() == 3 && c.model == "m", "collected");
    if (c.items.size() != 3) return;
    check(c.items[0].response.ok && c.items[0].response.text == "text of other", "another model's answer is kept");
    check(c.items[0].servedModel == std::string("other"), "and named");
    check(c.items[1].response.ok && c.items[1].response.text == "text of nobody" && c.items[1].servedModel == std::string(), "no model: kept, not named as 'm'");
    check(c.items[2].response.ok && !c.items[2].servedModel, "the model asked for: no note");
    const mg::Json rec = b.saved.back().toJson();
    check(rec["state"].asString() == "finished" && rec["model"].asString() == "m", "the record is finished and keeps the model asked for");
    mg::JsonArray list = rec["requests"].asArray();
    check(list.size() == 3 && list[0]["served_model"].asString() == "other", "record: other");
    check(list.size() == 3 && list[1].contains("served_model") && list[1]["served_model"].asString().empty(), "record: not reported");
    check(list.size() == 3 && !list[2].contains("served_model"), "record: no field for the model asked for");
    const auto again = BatchRecord::fromJson(rec);
    check(again.ok() && again.value().toJson().dump() == rec.dump(), "the record reads back unchanged");
    mg::Json broken = rec;
    list[0]["served_model"] = mg::Json(7);
    broken["requests"] = mg::Json(list);
    check(!BatchRecord::fromJson(broken).ok(), "a served model that is no text is refused");
    check(b.route.submissions == 1 && b.sender.collect("batch-1").code == kBatchUnknownCode && b.route.submissions == 1, "one submission, never a second");
    // Later batches are not stopped by it.
    b.route.reply.batchId = "batch-2";
    BatchItem next = batch::item("d", "Four.");
    const auto o = b.sender.offer({next});
    // The large planted token counts used up the limits of the bench, so only a stop for the model is looked for.
    check(o.message.find("other") == std::string::npos, "no stop because of the other model");
}

void stoppedBatch() {
    Bench b;
    b.answers("other", "m", "m");
    b.route.answer.results.pop_back();  // c had no answer yet
    const auto c = b.sender.cancel("batch-1");
    check(c.items.size() == 3 && c.items[0].servedModel == std::string("other") && c.items[2].missing && !c.items[2].servedModel, "stopped batch: named");
    check(b.saved.back().requests[0].outcome == std::string("answered") && b.saved.back().requests[0].servedModel == std::string("other"),
          "stopped batch: recorded beside the outcome");
}

void failedAnswersGetNoNote() {
    Bench b;
    StructuredResponse failed;
    failed.failure = makeFailure(FailureKind::ServerError, "http.500", "error", 500);
    b.route.answer = {true, true, {{"a", failed}, {"b", Bench::from("m")}, {"c", Bench::from("m")}}, ""};
    const auto c = b.sender.collect("batch-1");
    check(c.items.size() == 3 && !c.items[0].response.ok && !c.items[0].servedModel, "a failed request names no model");
}

double bookedFirst(const char* model, const PriceTable& prices, std::string* reason) {
    Bench b(prices);
    b.answers(model, "m", "m");
    (void)b.sender.collect("batch-1");
    const auto& at = b.ledger.attempts();
    if (at.size() != 3) return -1;
    *reason = at[0].cost.reason;
    return at[0].cost.known ? at[0].cost.amount : -2;
}

void higherPriceIsBooked() {
    PriceTable t = batch::prices();
    (void)t.set({"dear", 10.0, 50.0, 12.5, 1.0, "USD"});
    (void)t.set({"cheap", 1.0, 5.0, 1.25, 0.1, "USD"});
    std::string why;
    const auto near = [](double a, double b) { return std::fabs(a - b) < 1e-9; };
    check(near(bookedFirst("m", t, &why), 4.5) && why.find("another model") == std::string::npos, "the model asked for: its price");
    check(near(bookedFirst("dear", t, &why), 15.0) && why.find("higher price") != std::string::npos, "a dearer model: its price");
    check(near(bookedFirst("cheap", t, &why), 4.5), "a cheaper model: never less than the price asked for");
    check(near(bookedFirst("unpriced", t, &why), 4.5) && why.find("cost unknown") == 0, "MG-4969: no price: the worst case, never less than the price asked for, and it says so");
}

void wording() {
    const std::string other = otherModelText("other", "m"), none = otherModelText("", "m");
    check(other.find("'other' answered") != std::string::npos && other.find("'m'") != std::string::npos, "both names");
    check(none.find("does not say which model") != std::string::npos && none.find("answered") == std::string::npos, "not reported");
    for (const auto& t : {other, none})
        check(t.find("kept") != std::string::npos && t.find("Nothing was sent again") != std::string::npos, "kept, not sent again");
    check(clipModelName(std::string(127, 'a') + "\xC3\xA9").size() == 127 && clipModelName("abc") == "abc", "a long name is cut at a character");
}
}  // namespace

MG_TEST_MAIN(batch_other_model_check) {
    keptAndNamed();
    stoppedBatch();
    failedAnswersGetNoNote();
    higherPriceIsBooked();
    wording();
    if (failures != 0) return 1;
    std::printf("batch_other_model_check: OK\n");
    return 0;
}
