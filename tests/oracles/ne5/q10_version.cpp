// NE5' Q10 frozen version record and version check (MG-1149 T026, T027; FR-008). The record is written only by
// `freeze`, with create-new semantics, and holds the MG-1148 endpoint identity hash and the sha256 of the rule and
// case files. Every `q10` and `set` run checks it before any song file is opened.
#include <chrono>
#include <cstdio>
#include <fstream>

#include "../fileformat/sha256.h"
#include "../metric_family/json.h"
#include "q10.h"

namespace ne5::q10 {

namespace {

// UTC "YYYY-MM-DDTHH:MM:SSZ" from the system clock (civil-from-days, standard C++ only).
std::string utcNow() {
    using namespace std::chrono;
    const std::int64_t secs = duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
    std::int64_t days = secs / 86400, rem = secs % 86400;
    if (rem < 0) {
        rem += 86400;
        --days;
    }
    days += 719468;
    const std::int64_t era = (days >= 0 ? days : days - 146096) / 146097;
    const std::int64_t doe = days - era * 146097;
    const std::int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const std::int64_t mp = (5 * doy + 2) / 153;
    const std::int64_t d = doy - (153 * mp + 2) / 5 + 1;
    const std::int64_t m = mp < 10 ? mp + 3 : mp - 9;
    const std::int64_t y = yoe + era * 400 + (m <= 2 ? 1 : 0);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%04lld-%02lld-%02lldT%02lld:%02lld:%02lldZ", static_cast<long long>(y),
                  static_cast<long long>(m), static_cast<long long>(d), static_cast<long long>(rem / 3600),
                  static_cast<long long>(rem % 3600 / 60), static_cast<long long>(rem % 60));
    return buf;
}

std::string mustRead(const std::string& path) {
    bool ok = false;
    std::string s = readFileOrEmpty(fs::path(path), ok);
    if (!ok) throw Q10Refusal("ne5.input.unreadable", path);
    return s;
}

Identity identityOrRefuse(const std::string& argv0) {
    try {
        return readIdentity(argv0);
    } catch (const Refusal& r) {
        throw Q10Refusal("ne5.input.unreadable", std::string("endpoint identity: ") + r.what());
    }
}

}  // namespace

Version checkVersion(const std::string& argv0, const std::string& frozen, const std::string& rule,
                     const std::string& cases) {
    bool ok = false;
    const std::string record = readFileOrEmpty(fs::path(frozen), ok);
    if (!ok) throw Q10Refusal("ne5.version.no_record", frozen);
    oracle::JValue j;
    try {
        j = oracle::parseJson(record);
        if (j.kind != oracle::JValue::Kind::Object || !j.has("endpoint_hash") || !j.has("rule_sha256") ||
            !j.has("cases_sha256"))
            throw std::runtime_error("fields missing");
    } catch (const std::exception& e) {
        throw Q10Refusal("ne5.version.no_record", frozen + " does not hold a frozen version record (" + e.what() + ")");
    }
    Version v;
    v.id = identityOrRefuse(argv0);
    v.recordSha = oracle::sha256Hex(record);
    if (v.id.endpointHash != j["endpoint_hash"].s())
        throw Q10Refusal("ne5.version.changed_binary",
                         "endpoint hash " + v.id.endpointHash + " != frozen " + j["endpoint_hash"].s());
    v.ruleSha = oracle::sha256Hex(mustRead(rule));
    if (v.ruleSha != j["rule_sha256"].s())
        throw Q10Refusal("ne5.version.changed_rule", fs::path(rule).filename().generic_string() + " sha256 " + v.ruleSha);
    v.casesSha = oracle::sha256Hex(mustRead(cases));
    if (v.casesSha != j["cases_sha256"].s())
        throw Q10Refusal("ne5.version.changed_cases",
                         fs::path(cases).filename().generic_string() + " sha256 " + v.casesSha);
    return v;
}

int freeze(const std::string& argv0, const std::string& rule, const std::string& cases, const std::string& out) {
    std::error_code ec;
    if (fs::exists(fs::path(out), ec)) throw Q10Refusal("ne5.freeze.exists", out);
    const Identity id = identityOrRefuse(argv0);
    const std::string ruleSha = oracle::sha256Hex(mustRead(rule));
    const std::string casesSha = oracle::sha256Hex(mustRead(cases));
    const std::string text =
        "{\n  \"cases_file\": " + jsonStr(fs::path(cases).filename().generic_string()) + ",\n  \"cases_sha256\": \"" +
        casesSha + "\",\n  \"endpoint_hash\": \"" + id.endpointHash + "\",\n  \"frozen_utc\": \"" + utcNow() +
        "\",\n  \"record_name\": " + jsonStr(fs::path(out).stem().generic_string()) + ",\n  \"rule_file\": " +
        jsonStr(fs::path(rule).filename().generic_string()) + ",\n  \"rule_sha256\": \"" + ruleSha +
        "\",\n  \"schema\": \"ne5.frozen_version.v1\"\n}\n";
    std::ofstream f(fs::path(out), std::ios::binary);
    f.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!f) throw std::runtime_error("cannot write " + out);
    return 0;
}

}  // namespace ne5::q10
