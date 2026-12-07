// Recorded studio inputs of a run folder (recorded.h).
#include "recorded.h"

#include "canonjson.h"

#include <algorithm>
#include <cstdio>

namespace mgevidence::entries {

namespace {

std::string callPath(std::int64_t call) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "recorded/call-%04lld.json", static_cast<long long>(call));
    return buf;
}

}  // namespace

RecordedInputs::RecordedInputs(fs::path runDir, std::string runId) : runDir_(std::move(runDir)), runId_(std::move(runId)) {
    const auto bytes = readBytes(runDir_ / pathFromUtf8(kRecordedIndex));
    if (!bytes) return;
    std::vector<mg::Json> out;
    std::size_t start = 0;
    const std::string& s = *bytes;
    while (start <= s.size()) {
        std::size_t end = s.find('\n', start);
        if (end == std::string::npos) end = s.size();
        std::string ln = s.substr(start, end - start);
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        bool blank = std::all_of(ln.begin(), ln.end(), [](char c) { return c == ' ' || c == '\t'; });
        if (!blank) {
            auto j = parseJson(ln);
            out.push_back(j ? *j : mg::Json());
        }
        if (end == s.size()) break;
        start = end + 1;
    }
    listing_ = std::move(out);
}

const std::vector<mg::Json>& RecordedInputs::lines() const {
    static const std::vector<mg::Json> none;
    return listing_ ? *listing_ : none;
}

const mg::Json* RecordedInputs::lineOfCall(std::int64_t call) const {
    const mg::Json* best = nullptr;
    for (const auto& ln : lines()) {
        if (!ln.isObject() || !ln["call"].isInt() || ln["call"].asInt() != call) continue;
        if (!best || ln["seq"].asInt() >= (*best)["seq"].asInt()) best = &ln;
    }
    return best;
}

RecordedRead RecordedInputs::readPath(const std::string& path) const {
    RecordedRead r;
    r.path = path;
    if (!listing_) {
        r.reason = "recorded.no_manifest";
        return r;
    }
    const mg::Json* line = nullptr;
    for (const auto& ln : *listing_)
        if (ln.isObject() && ln["path"].isString() && ln["path"].asString() == path) {
            line = &ln;
            break;
        }
    if (!line) {
        r.reason = "recorded.unlisted";
        return r;
    }
    if (!(*line)["run_id"].isString() || (*line)["run_id"].asString() != runId_) {
        r.reason = "recorded.other_run";
        return r;
    }
    const auto bytes = readBytes(runDir_ / pathFromUtf8(path));
    if (!bytes) {
        r.reason = "recorded.missing";
        return r;
    }
    if (sha256(*bytes) != (*line)["sha256"].asString()) {
        r.reason = "recorded.hash_mismatch";
        return r;
    }
    r.bytes = *bytes;
    return r;
}

RecordedRead RecordedInputs::readCall(std::int64_t call) const {
    const mg::Json* line = lineOfCall(call);
    return readPath(line && (*line)["path"].isString() ? (*line)["path"].asString() : callPath(call));
}

RecordedInputs::Envelope RecordedInputs::envelopeOfCall(std::int64_t call) const {
    Envelope e;
    const RecordedRead r = readCall(call);
    e.path = r.path;
    if (!r.bytes) {
        e.refused = r.reason;
        return e;
    }
    const mg::Json* line = lineOfCall(call);
    e.exit = line ? (*line)["exit"] : mg::Json();
    const std::string& b = *r.bytes;
    const bool blank = std::all_of(b.begin(), b.end(), [](char c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t'; });
    if (!blank)
        if (auto j = parseJson(b)) e.envelope = *j;
    return e;
}

mg::Json callLogDifference(const std::vector<mg::Json>& expected, const std::vector<mg::Json>& listing) {
    auto key = [](const mg::Json& c) {
        mg::JsonObject o;
        for (const char* k : {"program", "config", "argv"}) o[k] = c[k];
        return mg::Json(std::move(o));
    };
    std::vector<mg::Json> want, got;
    for (const auto& c : expected) want.push_back(key(c));
    for (const auto& c : listing) got.push_back(key(c));
    auto inRange = [](const std::vector<mg::Json>& v, std::size_t from, std::size_t to, const mg::Json& x) {
        for (std::size_t k = from; k < to && k < v.size(); ++k)
            if (v[k] == x) return true;
        return false;
    };
    const std::size_t n = std::max(want.size(), got.size());
    for (std::size_t i = 0; i < n; ++i) {
        const bool hw = i < want.size(), hg = i < got.size();
        if (hw && hg && want[i] == got[i]) continue;
        std::string kind;
        if (!hw || (hg && inRange(got, i + 1, got.size(), want[i]) && !inRange(want, i + 1, want.size(), got[i])))
            kind = "extra";
        else if (!hg || (!inRange(got, 0, i, got[i]) && inRange(want, i + 1, want.size(), got[i]) &&
                         !inRange(got, i + 1, got.size(), want[i])))
            kind = "missing";
        else if (inRange(got, i + 1, got.size(), want[i]) && inRange(want, i + 1, want.size(), got[i]))
            kind = "reordered";
        else
            kind = "changed";
        mg::JsonObject d;
        d["position"] = static_cast<std::int64_t>(i);
        d["kind"] = kind;
        d["expected"] = hw ? want[i] : mg::Json();
        d["actual"] = hg ? got[i] : mg::Json();
        return mg::Json(std::move(d));
    }
    return mg::Json();
}

mg::Json technicalFailure(const std::string& path, const std::string& reason) {
    mg::JsonObject o;
    o["kind"] = "technical_failure";
    o["source"] = "recorded_input";
    o["path"] = path;
    o["reason"] = reason;
    return mg::Json(std::move(o));
}

}  // namespace mgevidence::entries
