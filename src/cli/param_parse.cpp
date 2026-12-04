// MG-653 (R6-015) shared CLI parameter parser (see param_parse.h). Original implementation.
#include "param_parse.h"

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <set>

namespace mg::cli {

std::optional<double> parseNumber(const std::string& text) {
    if (text.empty()) return std::nullopt;
    // Only plain decimal syntax: sign, digits, point, exponent (no spaces, hex, inf or nan words).
    for (char c : text)
        if (!((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+' || c == 'e' || c == 'E')) return std::nullopt;
    errno = 0;
    char* end = nullptr;
    const double v = std::strtod(text.c_str(), &end);
    if (end != text.c_str() + text.size() || errno == ERANGE || !std::isfinite(v)) return std::nullopt;
    return v;
}

std::variant<std::vector<ParamItem>, ParseFailure> parseParamItems(const std::string& list) {
    std::vector<ParamItem> out;
    std::set<std::string> seen;
    std::size_t pos = 0;
    while (true) {
        const std::size_t comma = list.find(',', pos);
        const std::string item = list.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
        const auto eq = item.find('=');
        if (eq == std::string::npos || eq == 0 || eq + 1 == item.size())
            return ParseFailure{kExitUsage, "--param item '" + item + "' must be NAME=VALUE"};
        ParamItem p{item.substr(0, eq), item.substr(eq + 1)};
        auto v = parseNumber(p.text);
        if (!v) return ParseFailure{kExitUsage, "--param item '" + item + "' needs a complete finite number, got '" + p.text + "'"};
        if (!seen.insert(p.name).second) return ParseFailure{kExitUsage, "--param item '" + item + "' repeats parameter '" + p.name + "' (duplicate)"};
        p.value = *v;
        out.push_back(p);
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
    return out;
}

std::string numberText(double v) {
    char buf[64];
    for (int prec = 1; prec <= 17; ++prec) {
        std::snprintf(buf, sizeof buf, "%.*g", prec, v);
        if (std::strtod(buf, nullptr) == v) break;
    }
    return buf;
}

void warn(const std::string& code, const std::string& message) { std::cerr << "warning: [" << code << "] " << message << "\n"; }

std::variant<ParamEntry, ParseFailure> resolveParam(const gen::ParamSpec& spec, const ParamItem& item, bool strict) {
    ParamEntry e{"param", item.name, item.text, item.value, item.value, "as_given", ""};
    if (item.value < spec.min || item.value > spec.max)
        return ParseFailure{kExitValidation, "[registry.param_range] parameter '" + item.name + "' = " + item.text + " is outside " + numberText(spec.min) +
                                                 ".." + numberText(spec.max)};
    if ((spec.integer || spec.truncated) && item.value != std::floor(item.value)) {
        e.effective = std::floor(item.value);
        e.action = "rounded";
        e.code = "cli.param_rounded";
        const std::string msg = "parameter '" + item.name + "' = " + item.text + " is not a whole number; using " + numberText(e.effective);
        if (strict) return ParseFailure{kExitValidation, "[cli.param_rounded] " + msg + " (refused by --strict)"};
        warn(e.code, msg);
    }
    return e;
}

std::variant<long long, ParseFailure> wholeOption(const std::string& option, const std::string& text, bool strict, std::vector<ParamEntry>* record) {
    auto v = parseNumber(text);
    if (!v || std::fabs(*v) > 9.0e15) return ParseFailure{kExitUsage, "--" + option + " needs a whole number, got '" + text + "'"};
    ParamEntry e{"option", option, text, *v, std::floor(*v), "as_given", ""};
    if (*v != std::floor(*v)) {
        e.action = "rounded";
        e.code = "cli.option_rounded";
        const std::string msg = "option '--" + option + "' = " + text + " is not a whole number; using " + numberText(e.effective);
        if (strict) return ParseFailure{kExitValidation, "[cli.option_rounded] " + msg + " (refused by --strict)"};
        warn(e.code, msg);
    }
    if (record) record->push_back(e);
    return static_cast<long long>(e.effective);
}

namespace {
// Whole numbers are written as JSON integers (2, not 2.0) so the record reads like the command line.
Json num(double v) {
    if (v == std::floor(v) && std::fabs(v) < 9.0e15) return Json(static_cast<std::int64_t>(v));
    return Json(v);
}
}  // namespace

Json ParamRecord::toJson() const {
    Json j = Json::object();
    j["schema"] = Json(std::string("midigenesis.param_record"));
    j["version"] = Json(static_cast<std::int64_t>(1));
    j["strategy"] = Json(strategy);
    j["strategy_version"] = Json(static_cast<std::int64_t>(strategyVersion));
    j["seed"] = Json(static_cast<std::int64_t>(seed));
    j["strict"] = Json(strict);
    j["fingerprint"] = Json(fingerprint);
    Json arr = Json::array();
    for (const auto& e : entries) {
        Json x = Json::object();
        x["kind"] = Json(e.kind);
        x["name"] = Json(e.name);
        x["requested_text"] = Json(e.requestedText);
        x["requested"] = num(e.requested);
        x["effective"] = num(e.effective);
        x["action"] = Json(e.action);
        x["code"] = Json(e.code);
        arr.push(x);
    }
    j["entries"] = arr;
    return j;
}

}  // namespace mg::cli
