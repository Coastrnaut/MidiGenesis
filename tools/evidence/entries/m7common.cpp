// Round 7 M7 entry helpers (m7common.h).
#include "m7common.h"

#include "canonjson.h"

namespace mgevidence::entries::m7 {

using mg::Json;

std::optional<std::string> keptBytes(const EntryInput& in, EntryOutput& out, const Json& ref) {
    if (!ref.isObject() || !ref["path"].isString()) return std::nullopt;
    const std::string rel = ref["path"].asString();
    const auto bytes = readBytes(in.runDir / pathFromUtf8(rel));
    if (!bytes) {
        out.technicalFailures.push(technicalFailure(rel, "kept_file.missing"));
        return std::nullopt;
    }
    if (!ref["sha256"].isString() || sha256(*bytes) != ref["sha256"].asString()) {
        out.technicalFailures.push(technicalFailure(rel, "kept_file.hash_mismatch"));
        return std::nullopt;
    }
    return bytes;
}

std::optional<Json> keptJson(const EntryInput& in, EntryOutput& out, const Json& ref) {
    const auto bytes = keptBytes(in, out, ref);
    if (!bytes) return std::nullopt;
    std::string why;
    auto doc = parseJson(*bytes, &why);
    if (!doc)
        throw EvidenceError(kExitValidation, "entry.validation.kept_file",
                            "kept file " + ref["path"].asString() + " is not JSON: " + why);
    return doc;
}

std::int64_t pyMod(std::int64_t a, std::int64_t b) {
    const std::int64_t r = a % b;
    return (r != 0 && ((r < 0) != (b < 0))) ? r + b : r;
}

Json exitJson(const m4::Call& c) { return c.timeout ? Json() : Json(c.code); }

bool callNamed(const EntryInput& in, const char* key) { return in.steps[key].isInt(); }

void refuseWithoutListing(const EntryInput& in, bool callsNamed) {
    if (callsNamed && !in.recorded->hasListing())
        throw EvidenceError(kExitRefused, "entry.refused.recorded.no_manifest",
                            "the run folder has no recorded-call listing");
}

std::optional<std::string> rootFile(const EntryInput& in, const std::string& rel) {
    if (!in.steps["root"].isString()) return std::nullopt;
    return readBytes(pathFromUtf8(in.steps["root"].asString()) / pathFromUtf8(rel));
}

}  // namespace mgevidence::entries::m7
