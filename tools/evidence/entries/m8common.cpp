// Round 7 M8 entry helpers (m8common.h).
#include "m8common.h"

#include "pyjson.h"

namespace mgevidence::entries::m8 {

using mg::Json;

bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        default: return v.size() != 0;
    }
}

const Json& orObject(const Json& v) {
    static const Json empty = Json::object();
    return truthy(v) ? v : empty;
}
const Json& orArray(const Json& v) {
    static const Json empty = Json::array();
    return truthy(v) ? v : empty;
}

bool pyEq(const Json& a, const Json& b) {
    auto num = [](const Json& x) { return x.isNumber() || x.isBool(); };
    auto val = [](const Json& x) { return x.isBool() ? (x.asBool() ? 1.0 : 0.0) : x.asDouble(); };
    if (num(a) && num(b)) {
        if (a.isInt() && b.isInt()) return a.asInt() == b.asInt();
        return val(a) == val(b);
    }
    return a == b;
}

Json object(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

Json notEstimable(const std::string& reason, Json coverage) {
    return object({{"outcome", Json("not_estimable")}, {"reason", Json(reason)}, {"coverage", std::move(coverage)}});
}

std::set<std::string> catalogIds(const m4::Reader& rd, const Json& callNumber) {
    std::set<std::string> have;
    const m4::Call c = rd.call(callNumber);
    if (c.ok() && c.env && c.env->isObject() && (*c.env)["result"].isObject()) {
        const Json& res = (*c.env)["result"];
        if (truthy(res))
            for (const auto& cmd : needArray(res, "commands", "result", c.path).asArray())
                have.insert(needString(cmd, "id", "result.commands[]", c.path).asString());
    }
    return have;
}

void writeRunText(const EntryInput& in, EntryOutput& out, const std::string& name, const std::string& text) {
    const fs::path p = in.runDir / pathFromUtf8(name);
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    if (!writeText(p, text)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write " + name);
    out.written[name] = Json(*fileSha256(p));
}

std::string join(const std::vector<std::string>& xs, const std::string& sep) {
    std::string s;
    for (std::size_t i = 0; i < xs.size(); ++i) s += (i ? sep : "") + xs[i];
    return s;
}

}  // namespace mgevidence::entries::m8
