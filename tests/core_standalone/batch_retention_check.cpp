// MG-3801 (CAP-0044) Qt-free check backlog.cap_0044.ac08_batch_offer_states_retention: a batch offer states how long the
// provider keeps the data, with the source and the check date; without one of the three there is no offer to accept.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "batch_send_cases.h"

namespace {
using namespace mg::ai;
using namespace mg::test::batch;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

BatchSender senderFor(MockRoute& route, BudgetLedger& ledger) {
    return BatchSender(route, [](const std::string&) { return ready(); }, prices(), PrivacyPolicy{}, [](const BatchRecord&) { return mg::okStatus(); }, ledger);
}
}  // namespace

MG_TEST_MAIN(batch_retention_check) {
    const std::vector<BatchItem> items{item("a", "x")};
    {  // US4 scenario 1, with the statement the Claude route gives.
        MockRoute route;
        route.kept = claudeBatchRetention();
        BudgetLedger ledger;
        BatchSender sender = senderFor(route, ledger);
        const BatchOffer o = sender.offer(items);
        const std::string text = o.text();
        check(o.allowed && o.id != 0, "an offer with the statement is made");
        check(text.find("up to 29 days") != std::string::npos, "the offer states the time: " + text);
        check(text.find("does not delete") != std::string::npos, "the offer says that nothing is deleted there");
        check(text.find("Source: https://platform.claude.com/docs/en/build-with-claude/batch-processing, checked 2026-12-21.") != std::string::npos,
              "the offer states source and date");
        check(sender.accept(o.id) && sender.send(o.id, items).ok && route.submissions == 1, "an accepted offer is sent");
    }
    // US4 scenario 2: each of the three left out once, and all of them.
    for (int leftOut = 0; leftOut < 4; ++leftOut) {
        MockRoute route;
        if (leftOut == 0 || leftOut == 3) route.kept.summary.clear();
        if (leftOut == 1 || leftOut == 3) route.kept.sourceUrl.clear();
        if (leftOut == 2 || leftOut == 3) route.kept.checkedOn.clear();
        BudgetLedger ledger;
        BatchSender sender = senderFor(route, ledger);
        const BatchOffer o = sender.offer(items);
        const std::string which = "case " + std::to_string(leftOut) + ": ";
        check(!o.allowed && o.id == 0 && o.code == kBatchRetentionMissingCode, which + "the offer is refused");
        for (int id = 0; id < 3; ++id) check(!sender.accept(id), which + "nothing can be accepted");
        check(!sender.send(1, items).ok && route.submissions == 0, which + "nothing is sent");
    }
    if (failures == 0) std::printf("batch_retention_check: OK\n");
    return failures == 0 ? 0 : 1;
}
