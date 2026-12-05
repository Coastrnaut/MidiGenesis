// mg_oracle_stats: independent statistics, ranking and small oracles (MG-863, R6-287). Standard C++20 only.
// Independence rule (MG-843): no product library, include directory, header or copied code.
//
//   mg_oracle_stats plan  <kind> <work> [--lab <dir>] [--only <song>]
//   mg_oracle_stats check <kind> <work> [--lab <dir>] [--only <song>] [--perturb <case>:<field>:<delta>]...
//       kind: calibration | ranking | study | validity | song-fit
//   mg_oracle_stats reference-song <bundle>
//   mg_oracle_stats math
//   mg_oracle_stats euclid <k,n> ...
//   mg_oracle_stats xoshiro [seed]
//
// `plan` writes <work>/plan.txt (product steps for the CMake driver); `check` compares the step outputs.
// Exit codes: 0 no mismatch, 1 mismatch or failed predicate, 2 usage error or unreadable input.
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "stats.h"

namespace {

int usage(const std::string& why) {
    std::cerr << "mg_oracle_stats: " << why << "\n"
              << "usage: mg_oracle_stats plan|check <calibration|ranking|study|validity|song-fit> <work> [--lab D] [--only S]"
                 " [--perturb case:field:delta]...\n"
              << "       mg_oracle_stats reference-song <bundle> | math | euclid <k,n>... | xoshiro [seed]\n";
    return 2;
}

oracle::Perturb parsePerturb(const std::string& spec) {
    const auto last = spec.rfind(':');
    const auto mid = last == std::string::npos || last == 0 ? std::string::npos : spec.rfind(':', last - 1);
    if (mid == std::string::npos) throw oracle::InputError("--perturb expects <case>:<field>:<delta>, got " + spec);
    oracle::Perturb p;
    p.caseLabel = spec.substr(0, mid);
    p.field = spec.substr(mid + 1, last - mid - 1);
    try {
        std::size_t used = 0;
        p.delta = std::stod(spec.substr(last + 1), &used);
        if (used != spec.size() - last - 1) throw std::invalid_argument("trailing");
    } catch (const std::exception&) {
        throw oracle::InputError("--perturb delta is not a number in " + spec);
    }
    return p;
}

int run(const std::vector<std::string>& a) {
    using namespace oracle;
    if (a.empty()) return usage("missing command");
    const std::string& command = a[0];
    const std::vector<std::string> rest(a.begin() + 1, a.end());
    if (command == "math") return rest.empty() ? mathReference() : usage("math takes no arguments");
    if (command == "euclid") return euclidReference(rest);
    if (command == "xoshiro") return rest.size() <= 1 ? xoshiroReference(rest) : usage("xoshiro takes at most one seed");
    if (command == "reference-song") return rest.size() == 1 ? referenceSong(rest[0]) : usage("reference-song needs <bundle>");
    if (command != "plan" && command != "check") return usage("unknown command " + command);
    if (rest.size() < 2) return usage(command + " needs <kind> <work>");
    const std::string& kind = rest[0];
    Options o;
    o.work = rest[1];
    for (std::size_t i = 2; i < rest.size(); ++i) {
        const std::string& opt = rest[i];
        if (i + 1 >= rest.size()) return usage("option " + opt + " needs a value");
        const std::string& val = rest[++i];
        if (opt == "--lab") o.lab = val;
        else if (opt == "--only") o.only = val;
        else if (opt == "--perturb" && command == "check") o.perturbs.push_back(parsePerturb(val));
        else return usage("unknown option " + opt);
    }
    if (command == "plan") {
        std::error_code ec;
        std::filesystem::create_directories(o.work, ec);
        std::vector<Step> steps;
        if (kind == "calibration") steps = planCalibration(o);
        else if (kind == "ranking") steps = planRanking(o);
        else if (kind == "study") steps = planStudy(o);
        else if (kind == "validity") steps = planValidity(o);
        else if (kind == "song-fit") steps = planSongFit(o);
        else return usage("unknown kind " + kind);
        writePlan(o.work, steps);
        std::cout << "mg_oracle_stats: " << steps.size() << " product steps planned for " << kind << std::endl;
        return 0;
    }
    if (kind == "calibration") return checkCalibration(o);
    if (kind == "ranking") return checkRanking(o);
    if (kind == "study") return checkStudy(o);
    if (kind == "validity") return checkValidity(o);
    if (kind == "song-fit") return checkSongFit(o);
    return usage("unknown kind " + kind);
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> a(argv + 1, argv + argc);
    try {
        return run(a);
    } catch (const oracle::InputError& e) {
        std::cout.flush();
        std::cerr << "mg_oracle_stats: " << e.what() << std::endl;
        return 2;
    } catch (const std::exception& e) {
        std::cout.flush();
        std::cerr << "mg_oracle_stats: unreadable product output: " << e.what() << std::endl;
        return 2;
    }
}
