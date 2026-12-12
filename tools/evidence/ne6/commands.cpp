// MG-1150: `mg_evidence ne6 check-order` and `mg_evidence ne6 run` (contracts/ne6-cli.md). A raw command: it prints
// its own lines; a refusal is "error <code>: <message>" on stderr with exit 7, a usage error exit 2 (MG-1023 table).
#include "../cli.h"
#include "../commands.h"
#include "ne6.h"

#include <sstream>

namespace mgevidence::ne6 {

int runDriver(const std::vector<std::string>& words, std::string& out);  // driver.cpp

namespace {

int checkOrder(const std::vector<std::string>& words, std::string& out) {
    std::string order, sealed;
    for (std::size_t i = 0; i < words.size(); ++i) {
        if (i + 1 >= words.size()) throw Refusal("ne6.usage", "option " + words[i] + " needs a value");
        if (words[i] == "--order") order = words[++i];
        else if (words[i] == "--sealed-sha256") sealed = words[++i];
        else throw Refusal("ne6.usage", "unknown option " + words[i]);
    }
    if (order.empty() || sealed.empty()) throw Refusal("ne6.usage", "check-order needs --order and --sealed-sha256");
    const Order o = readOrder(order, sealed);
    const Params defaults;  // block size per kind only (s = 8 for dev unless the run's params say otherwise)
    const int per = pairsPerBlock(o.stream, defaults);
    const std::size_t blocks = o.stream == "verification" ? 1 : (o.pairs.size() + per - 1) / per;
    std::ostringstream s;
    s << "order ok stream=" << o.stream << " pairs=" << o.pairs.size() << " blocks=" << blocks << "\n";
    for (const auto& p : o.pairs) s << "pair " << p.no << " " << p.briefId << " " << p.orientation << "\n";
    out = s.str();
    return 0;
}

}  // namespace

int runNe6(const std::vector<std::string>& words, std::string& out, std::string& err) {
    try {
        if (words.empty()) throw Refusal("ne6.usage", "usage: ne6 check-order | ne6 run | ne6 stop (contracts/ne6-cli.md)");
        const std::vector<std::string> rest(words.begin() + 1, words.end());
        if (words[0] == "check-order") return checkOrder(rest, out);
        if (words[0] == "run") return runDriver(rest, out);
        if (words[0] == "stop") {  // MG-1151: stop only the recorded children of a run
            if (rest.size() != 2 || rest[0] != "--record") throw Refusal("ne6.usage", "stop needs --record DIR");
            stopRecordedChildren(rest[1], &out);
            return 0;
        }
        throw Refusal("ne6.usage", "unknown ne6 verb " + words[0]);
    } catch (const Refusal& r) {
        out.clear();
        err = "error " + r.code + ": " + r.what() + "\n";
        if (r.code == "ne6.halt.journal_replay") return 5;  // study-level halt (MG-1151, MG-1023 table)
        return r.code == "ne6.usage" ? kExitUsage : kExitRefused;
    } catch (const std::exception& e) {
        out.clear();
        err = "error ne6.internal: " + std::string(e.what()) + "\n";
        return kExitInternal;
    }
}

}  // namespace mgevidence::ne6

namespace mgevidence {

Command ne6Command() {
    Command c;
    c.name = "ne6";
    c.summary = "NE6' zero-send pair driver: sealed order, fresh workspace per cell, block reservation (MG-1150)";
    c.schema = "mg.ne6/1";
    c.usage = "check-order --order FILE --sealed-sha256 HEX | run --order FILE --sealed-sha256 HEX --params FILE "
              "--record DIR --adapter mock [--quiet-flag FILE] [--protected-roots FILE] [--dry-run] [--resume] "
              "--cell-command PROGRAM [ARGS...] | stop --record DIR";
    c.maxPositional = 64;
    c.run = [](const Args&) -> Outcome { throw EvidenceError(kExitInternal, "evidence.internal", "ne6 is a raw command"); };
    c.raw = ne6::runNe6;
    return c;
}

}  // namespace mgevidence
