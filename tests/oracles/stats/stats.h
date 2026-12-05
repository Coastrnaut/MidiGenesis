// Shared declarations of the independent statistics, ranking and small oracles (MG-863, R6-287).
// Standard C++20 only. Independence rule (MG-843): never include product headers or link product libraries here.
#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "../metric_family/json.h"

namespace oracle {

// Usage error or unreadable input: the oracle exits 2.
struct InputError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// One product step of a case plan: output file under the work folder (or "-" to discard) and the tool arguments.
struct Step {
    std::string out;
    std::vector<std::string> args;
};

// A planted change of one product value (parity test support): `<case>:<field>:<delta>`.
struct Perturb {
    std::string caseLabel;
    std::string field;
    double delta = 0.0;
};

struct Options {
    std::string work;
    std::string lab;
    std::string only;
    std::vector<Perturb> perturbs;
};

// Writes <work>/plan.txt: one line per step, TAB separated, `;` inside an argument encoded as %3B.
void writePlan(const std::string& work, const std::vector<Step>& steps);
// Reads a product output of the work folder; InputError naming the file when missing or unparsable.
JValue readOutput(const std::string& work, const std::string& name);
// Non-const member lookup; nullptr when missing.
JValue* member(JValue& v, const std::string& key);
// Applies the perturbations whose case label equals `label` to numeric members of `obj`; returns how many applied.
int applyPerturbs(const Options& o, const std::string& label, JValue& obj);
// Python-like rendering of a JSON value for defect lines.
std::string show(const JValue& v);

std::vector<Step> planCalibration(const Options& o);
std::vector<Step> planRanking(const Options& o);
std::vector<Step> planStudy(const Options& o);
std::vector<Step> planValidity(const Options& o);
std::vector<Step> planSongFit(const Options& o);
int checkCalibration(const Options& o);
int checkRanking(const Options& o);
int checkStudy(const Options& o);
int checkValidity(const Options& o);
int checkSongFit(const Options& o);
int referenceSong(const std::string& bundle);
int mathReference();
int euclidReference(const std::vector<std::string>& args);
int xoshiroReference(const std::vector<std::string>& args);

}  // namespace oracle
