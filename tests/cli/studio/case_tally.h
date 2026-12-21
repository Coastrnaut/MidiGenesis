// MG-3821: the count of cases a test really ran, compared with the count its inputs require. A case left out to save time
// fails the test and is named. Used by the kill census and the catalog sufficiency check.
#pragma once

#include <string>
#include <vector>

namespace mg::testing {

class CaseTally {
public:
    void add(std::string kind, long long required, long long run) { rows_.push_back({std::move(kind), required, run}); }

    // One line per kind whose counts differ ("line kills: ran 29 of 30"). A tally that requires nothing is a problem too.
    std::vector<std::string> problems() const {
        std::vector<std::string> out;
        long long required = 0;
        for (const Row& r : rows_) {
            required += r.required;
            if (r.run != r.required) out.push_back(r.kind + ": ran " + std::to_string(r.run) + " of " + std::to_string(r.required));
        }
        if (required < 1) out.push_back("the tally requires no case");
        return out;
    }

    // Shows that the rule works on this very tally: with one case taken away it must report one problem more.
    bool noticesSkippedCase() const {
        CaseTally skipped = *this;
        for (Row& r : skipped.rows_)
            if (r.required > 0 && r.run == r.required) {
                --r.run;
                return skipped.problems().size() == problems().size() + 1;
            }
        return false;
    }

private:
    struct Row {
        std::string kind;
        long long required = 0, run = 0;
    };
    std::vector<Row> rows_;
};

}  // namespace mg::testing
