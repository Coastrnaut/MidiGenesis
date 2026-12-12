// MG-1150: run parameters mg.ne6_params/1 (data-model.md), strict JSON parse; unknown or mistyped fields refused.
#include "ne6.h"

#include "midigenesis/core/json.h"

#include <fstream>
#include <iterator>
#include <set>

namespace mgevidence::ne6 {

namespace {

[[noreturn]] void bad(const std::string& why) { throw Refusal("ne6.params_invalid", why); }

std::int64_t micros(const mg::Json& doc, const char* key, bool required, std::int64_t def) {
    if (!doc.contains(key)) {
        if (required) bad(std::string("missing field ") + key);
        return def;
    }
    auto v = doc[key].asIntExact();
    if (!v.ok()) bad(std::string(key) + " must be an integer");
    if (v.value() < 0) bad(std::string(key) + " must be >= 0");
    return v.value();
}

}  // namespace

Params readParams(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw Refusal("ne6.input_unreadable", "cannot read params " + file.generic_string());
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto parsed = mg::Json::parseStrict(text);
    if (!parsed.ok()) bad("not strict JSON: " + parsed.error().message);
    const mg::Json& doc = parsed.value();
    if (!doc.isObject()) bad("top level must be an object");
    static const std::set<std::string> known = {"schema", "pot", "U_micros", "U_dev_micros", "s",
                                                "V_micros", "verified_headroom_micros", "journal_path"};
    for (const auto& [k, v] : doc.asObject()) {
        (void)v;
        if (!known.count(k)) bad("unknown field " + k);
    }
    if (doc["schema"].asString() != "mg.ne6_params/1") bad("schema must be mg.ne6_params/1");
    Params p;
    if (!doc["pot"].isString() || doc["pot"].asString().empty()) bad("pot must be a non-empty string");
    p.pot = doc["pot"].asString();
    if (!doc["journal_path"].isString() || doc["journal_path"].asString().empty())
        bad("journal_path must be a non-empty string");
    // A relative journal path is read beside the parameter file (MG-1079 amendment 003 wiring), never from the
    // process's working folder.
    {
        const std::filesystem::path jp = std::filesystem::path(doc["journal_path"].asString());
        p.journalPath = (jp.is_absolute() ? jp : file.parent_path() / jp).generic_string();
    }
    p.uMicros = micros(doc, "U_micros", true, 0);
    p.uDevMicros = micros(doc, "U_dev_micros", true, 0);
    p.s = micros(doc, "s", false, 8);
    if (p.s < 1 || p.s > 1000) bad("s must be 1..1000");
    p.vMicros = micros(doc, "V_micros", true, 0);
    p.verifiedHeadroomMicros = micros(doc, "verified_headroom_micros", true, 0);
    return p;
}

}  // namespace mgevidence::ne6
