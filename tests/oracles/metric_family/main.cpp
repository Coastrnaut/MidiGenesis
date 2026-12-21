// mg_oracle_metric_family: independent C++ oracle for the round-2 metric families (MG-843, R6-267).
//   mg_oracle_metric_family plan <work> [fixture ...]
//   mg_oracle_metric_family check <work> [--perturb <fixture>:<metric>:<delta>]... [--flip-unknown <fixture>:<metric>]...
//   mg_oracle_metric_family hand <song.json>   (MG-1926: family values of one planted song, compared by hand)
// Exit codes: 0 no mismatch, 1 mismatches, 2 usage error or unreadable input (the message names the file).
// Independence rule: standard library only; no product library, include directory, header or copied code
// (enforced by governance.oracle_independence).
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "checks.h"

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.size() == 2 && args[0] == "hand") {
        try {
            return oracle::runHand(args[1]);
        } catch (const std::exception& e) {
            std::cerr << "metric_family_oracle: " << e.what() << "\n";
            return 2;
        }
    }
    if (args.size() < 2 || (args[0] != "plan" && args[0] != "check")) {
        std::cerr << "usage: mg_oracle_metric_family plan <work> [fixture ...] | check <work> [--perturb F:M:D] [--flip-unknown F:M]"
                     " | hand <song.json>\n";
        return 2;
    }
    std::vector<std::string> rest(args.begin() + 2, args.end());
    try {
        return args[0] == "plan" ? oracle::runPlan(args[1], rest) : oracle::runCheck(args[1], rest);
    } catch (const std::exception& e) {
        std::cerr << "metric_family_oracle: " << e.what() << "\n";
        return 2;
    }
}
