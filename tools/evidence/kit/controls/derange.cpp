// MG-1103 the seeded derangement for N2 (research R1) and the `kit controls` command (generate | compare).
#include "controls.h"

#include "../run/run.h"

namespace mgevidence::kit::ctl {

Derangement derange(std::uint64_t seed, std::size_t n) {
    if (n < 2) refuse7("derangement_impossible", "N2 needs at least 2 dev briefs; " + std::to_string(n) + " given");
    for (int t = 0; t < kMaxDerangementTries; ++t) {
        OrderGen g(seed, static_cast<std::uint64_t>(t));
        const auto p = armOrder(g, n);
        bool fixed = false;
        for (std::size_t i = 0; i < n && !fixed; ++i) fixed = p[i] == i;
        if (!fixed) return Derangement{p, t + 1};
    }
    refuse7("derangement_failed", "no permutation without a fixed point in " + std::to_string(kMaxDerangementTries) + " tries");
}

Command controlsCommand() {
    Command c;
    c.name = "kit controls";
    c.summary = "MG-1103: generate the 0 USD controls N1-N4, P1, P2 (P3 parked) or compare product and oracle values "
                "with research's expectation files";
    c.schema = "mg.kit.controls/1";
    c.usage = "generate --briefs DIR --seed N --out DIR [--expect DIR] [--expect-commit REV] | "
              "compare --controls DIR --expect DIR --product DIR --oracle DIR --out FILE";
    c.valueOptions = {"briefs", "seed", "out", "expect", "expect-commit", "controls", "product", "oracle"};
    c.minPositional = 1;
    c.maxPositional = 1;
    c.run = [](const Args& a) {
        const std::string sub = a.positional[0];
        mg::Json r = mg::Json::object();
        if (sub == "generate") runGenerate(a, r);
        else if (sub == "compare") runCompare(a, r);
        else throw EvidenceError(kExitUsage, "evidence.usage.argument", "kit controls takes generate or compare, not " + sub);
        return Outcome::ok(r);
    };
    return c;
}

std::vector<Command> controlCommands() { return {controlsCommand()}; }

}  // namespace mgevidence::kit::ctl
