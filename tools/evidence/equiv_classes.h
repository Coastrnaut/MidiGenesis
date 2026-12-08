// MG-907's value classes and cause file, shared by `mg_evidence equiv compare` (Track C) and `mg_evidence reproduce
// --track` (MG-954 Part 2), so both class every value the same way (research rulings D1-D2: the class is decided by the
// last object key on the field path). Moved unchanged out of equiv_compare.cpp (MG-954 T003); valueClassName() and
// readCausesFile() name the same decisions for the track document.
#pragma once

#include "canonjson.h"
#include "cli.h"
#include "files.h"
#include "midigenesis/core/json.h"

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence::equivclass {

inline constexpr double kRatioTol = 1e-9;
inline constexpr double kLogExpTol = 1e-7;
inline constexpr double kStatisticFactor = 10.0;

inline const std::set<std::string>& statisticKeys() {
    static const std::set<std::string> keys = {"estimate", "interval", "lo", "hi", "p", "p_raw", "hl", "mde"};
    return keys;
}

inline const std::set<std::string>& allowedCauses() {
    static const std::set<std::string> causes = {"library_unspecified", "toolchain_version", "input_drift"};
    return causes;
}

inline std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

inline bool hasPart(const std::string& hay, const char* needle) { return hay.find(needle) != std::string::npos; }

inline bool logExpKey(const std::string& k) {
    return hasPart(k, "log") || hasPart(k, "exp") || hasPart(k, "entropy") || hasPart(k, "information") ||
           hasPart(k, "tension") || hasPart(k, "fit");
}

// research D1-D2: the tolerance of a float pair at a field whose last object key is `key` (0: exact).
inline double tolerance(const std::string& key, double a, double b) {
    const std::string k = lowerAscii(key);
    const bool logExp = logExpKey(k);
    const bool ratio =
        hasPart(k, "corr") || hasPart(k, "rate") || hasPart(k, "ratio") || (a >= 0 && a <= 1 && b >= 0 && b <= 1);
    if (statisticKeys().count(k)) return (logExp ? kLogExpTol : kRatioTol) * kStatisticFactor;
    if (logExp) return kLogExpTol;
    if (ratio) return kRatioTol;
    return 0.0;
}

// The reproduction-rules.md section 2 class name of the same decision as tolerance() (statistic, log_exp,
// correlation, ratio, or float_unclassed when tolerance() gives 0).
inline std::string valueClassName(const std::string& key, double a, double b) {
    const std::string k = lowerAscii(key);
    if (statisticKeys().count(k)) return "statistic";
    if (logExpKey(k)) return "log_exp";
    if (hasPart(k, "corr")) return "correlation";
    if (tolerance(key, a, b) > 0) return "ratio";
    return "float_unclassed";
}

// One entry of an mg.evidence.equiv.causes/1 file.
struct CauseEntry {
    std::string file, path, cause, note;
};

// Reads an mg.evidence.equiv.causes/1 file; EvidenceError 5 evidence.validation.causes when it is malformed or names a
// cause outside library_unspecified, toolchain_version and input_drift (float_order is assigned by the tool).
inline std::vector<CauseEntry> readCausesFile(const fs::path& file) {
    std::vector<CauseEntry> out;
    if (file.empty()) return out;
    auto bad = [&](const std::string& m) {
        return EvidenceError(kExitValidation, "evidence.validation.causes", pathToUtf8(file) + ": " + m);
    };
    std::string why;
    const auto bytes = readBytes(file);
    if (!bytes) throw bad("cannot read");
    const auto v = parseJson(*bytes, &why);
    if (!v) throw bad(why);
    if (!v->isObject() || (*v)["schema"].asString() != "mg.evidence.equiv.causes/1" || !(*v)["causes"].isArray())
        throw bad("expected {schema: mg.evidence.equiv.causes/1, causes: [...]}");
    for (const auto& c : (*v)["causes"].asArray()) {
        if (!c.isObject() || !c["file"].isString() || !c["path"].isString() || !c["cause"].isString())
            throw bad("each cause needs string file, path and cause");
        if (!allowedCauses().count(c["cause"].asString()))
            throw bad("cause " + c["cause"].asString() +
                      " is not one of library_unspecified, toolchain_version, input_drift (float_order is assigned by the tool)");
        out.push_back({c["file"].asString(), c["path"].asString(), c["cause"].asString(),
                       c.contains("note") && c["note"].isString() ? c["note"].asString() : std::string()});
    }
    return out;
}

// MG-907's form: (file, path) -> cause, the last entry winning.
inline std::map<std::pair<std::string, std::string>, std::string> loadCauses(const fs::path& file) {
    std::map<std::pair<std::string, std::string>, std::string> out;
    for (const auto& c : readCausesFile(file)) out[{c.file, c.path}] = c.cause;
    return out;
}

}  // namespace mgevidence::equivclass
