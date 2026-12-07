// See transcript.h. Byte-level notes: the transcript is decoded as UTF-8 with every invalid byte replaced by U+FFFD
// (Python errors="replace"), split on LF only; a record is canonical when it equals its compact ASCII JSON with sorted
// keys (studio.py canonical). Patterns of the schema are matched with std::regex (ECMAScript); the schema's patterns
// use only constructs both engines read alike (classes, anchors, bounded repeats, negative lookahead).
#include "transcript.h"

#include "canonjson.h"
#include "cli.h"

#include <map>
#include <optional>
#include <regex>
#include <set>

namespace mgevidence {

namespace {

const char* kTranscriptSchema = "mg.r6.operator.transcript/1";
const std::string kZero(64, '0');
const std::set<std::string> kKinds = {"header", "child", "rejected", "verdict"};
const std::set<std::string> kTemplates = {"catalog", "version", "studio", "runner-dry-run", "runner"};
const std::set<std::string> kOutcomes = {"completed", "step_unexpected_exit", "verified", "chain_broken",
                                         "schema_invalid", "replayed", "replay_mismatch"};
const std::map<std::string, std::vector<std::string>> kRequired = {
    {"header", {"seq", "schema", "session", "wrapper_version", "plan_sha256", "build"}},
    {"child",
     {"seq", "verb", "template", "argv", "cwd", "exit", "stdout_sha256", "stdout_bytes", "stderr_sha256", "stderr_bytes"}},
    {"verdict", {"seq", "verb", "outcome", "step"}}};

const mg::Json* member(const mg::Json& o, const std::string& k) {
    if (!o.isObject()) return nullptr;
    const auto it = o.asObject().find(k);
    return it == o.asObject().end() ? nullptr : &it->second;
}
std::string str(const mg::Json* v) { return v && v->isString() ? v->asString() : std::string("\x01<none>"); }

// Python `value == n` for an int n: true for an equal int, float or bool (True == 1).
bool eqInt(const mg::Json* v, std::int64_t n) {
    if (!v) return false;
    if (v->isBool()) return (v->asBool() ? 1 : 0) == n;
    if (v->isInt()) return v->asInt() == n;
    if (v->type() == mg::Json::Type::Double) return v->asDouble() == static_cast<double>(n);
    return false;
}

// Python == between JSON values (numbers compare by value, bool equals 0/1).
bool pyEq(const mg::Json& a, const mg::Json& b) {
    auto num = [](const mg::Json& v, double& out) {
        if (v.isBool()) out = v.asBool() ? 1.0 : 0.0;
        else if (v.isInt()) out = static_cast<double>(v.asInt());
        else if (v.type() == mg::Json::Type::Double) out = v.asDouble();
        else return false;
        return true;
    };
    double x = 0, y = 0;
    if (num(a, x) && num(b, y)) return x == y;
    if (a.type() != b.type()) return false;
    if (a.isArray()) {
        if (a.asArray().size() != b.asArray().size()) return false;
        for (std::size_t i = 0; i < a.asArray().size(); ++i)
            if (!pyEq(a.asArray()[i], b.asArray()[i])) return false;
        return true;
    }
    if (a.isObject()) {
        if (a.asObject().size() != b.asObject().size()) return false;
        for (const auto& [k, v] : a.asObject()) {
            const auto* o = member(b, k);
            if (!o || !pyEq(v, *o)) return false;
        }
        return true;
    }
    return dumps(a, Form::Compact) == dumps(b, Form::Compact);
}

std::string decodeReplace(const std::string& in) {
    std::string out;
    std::size_t i = 0;
    const auto* s = reinterpret_cast<const unsigned char*>(in.data());
    while (i < in.size()) {
        const unsigned char c = s[i];
        std::size_t n = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 0;
        bool ok = n > 0 && i + n <= in.size();
        for (std::size_t k = 1; ok && k < n; ++k) ok = (s[i + k] & 0xC0) == 0x80;
        if (ok && n == 2 && c < 0xC2) ok = false;
        if (ok && n == 3) {
            const unsigned cp = ((c & 0x0Fu) << 12) | ((s[i + 1] & 0x3Fu) << 6) | (s[i + 2] & 0x3Fu);
            ok = cp >= 0x800 && (cp < 0xD800 || cp > 0xDFFF);
        }
        if (ok && n == 4) {
            const unsigned cp = ((c & 0x07u) << 18) | ((s[i + 1] & 0x3Fu) << 12) | ((s[i + 2] & 0x3Fu) << 6) | (s[i + 3] & 0x3Fu);
            ok = cp >= 0x10000 && cp <= 0x10FFFF;
        }
        if (ok) {
            out.append(in, i, n);
            i += n;
        } else {
            out += "\xEF\xBF\xBD";
            ++i;
        }
    }
    return out;
}

mg::Json broken(const mg::Json& step, const std::string& reason) {
    mg::Json o = mg::Json::object();
    o["outcome"] = mg::Json("chain_broken");
    o["step"] = step;
    o["reason"] = mg::Json(reason);
    return o;
}
mg::Json at(std::size_t n) { return mg::Json(static_cast<std::int64_t>(n)); }

bool typeOk(const std::string& t, const mg::Json& v) {
    if (t == "string") return v.isString();
    if (t == "integer") return v.isInt();
    if (t == "null") return v.isNull();
    if (t == "array") return v.isArray();
    if (t == "object") return v.isObject();
    if (t == "boolean") return v.isBool();
    throw EvidenceError(kExitValidation, "evidence.validation.schema", "transcript schema names an unknown type " + t);
}

using Problem = std::optional<std::pair<std::string, std::string>>;

std::string joinField(const std::string& path, const std::string& name) {
    std::string f = path + "." + name;
    while (!f.empty() && f.front() == '.') f.erase(0, 1);
    return f;
}

Problem valueProblem(const mg::Json& v, const mg::Json* sch, const mg::Json& root, const std::string& path) {
    if (const auto* ref = member(*sch, "$ref")) {
        const std::string r = ref->asString();
        const auto* def = member(root["$defs"], r.substr(r.rfind('/') + 1));
        if (!def) throw EvidenceError(kExitValidation, "evidence.validation.schema", "transcript schema $ref " + r + " unresolved");
        sch = def;
    }
    if (const auto* types = member(*sch, "type"); types && !(types->isString() && types->asString().empty())) {
        bool any = false;
        if (types->isString()) any = typeOk(types->asString(), v);
        else
            for (const auto& t : types->asArray()) any = any || typeOk(t.asString(), v);
        if (!any) return std::make_pair(std::string("type"), path);
    }
    if (const auto* c = member(*sch, "const"); c && !pyEq(v, *c)) return std::make_pair(std::string("const"), path);
    if (const auto* e = member(*sch, "enum")) {
        bool in = false;
        for (const auto& x : e->asArray()) in = in || pyEq(v, x);
        if (!in) return std::make_pair(std::string("enum"), path);
    }
    if (const auto* p = member(*sch, "pattern"); p && v.isString()) {
        static std::map<std::string, std::regex> cache;
        auto it = cache.find(p->asString());
        if (it == cache.end()) it = cache.emplace(p->asString(), std::regex(p->asString())).first;
        if (!std::regex_search(v.asString(), it->second)) return std::make_pair(std::string("pattern"), path);
    }
    if (const auto* m = member(*sch, "minimum"); m && v.isInt()) {
        const double lim = m->isInt() ? static_cast<double>(m->asInt()) : m->asDouble();
        if (static_cast<double>(v.asInt()) < lim) return std::make_pair(std::string("minimum"), path);
    }
    if (v.isObject()) {
        const auto* props = member(*sch, "properties");
        if (const auto* req = member(*sch, "required"))
            for (const auto& name : req->asArray())
                if (!member(v, name.asString())) return std::make_pair(std::string("required"), joinField(path, name.asString()));
        const auto* add = member(*sch, "additionalProperties");
        for (const auto& [name, item] : v.asObject()) {
            const std::string field = joinField(path, name);
            const auto* prop = props ? member(*props, name) : nullptr;
            if (!prop) {
                if (add && add->isBool() && !add->asBool()) return std::make_pair(std::string("additionalProperties"), field);
                if (add && add->isObject())
                    if (auto pr = valueProblem(item, add, root, field)) return pr;
                continue;
            }
            if (auto pr = valueProblem(item, prop, root, field)) return pr;
        }
    }
    if (const auto* items = member(*sch, "items"); items && v.isArray())
        for (std::size_t k = 0; k < v.asArray().size(); ++k)
            if (auto pr = valueProblem(v.asArray()[k], items, root, path + "[" + std::to_string(k) + "]")) return pr;
    return std::nullopt;
}

mg::Json verifyV0(const std::vector<std::string>& lines) {
    for (std::size_t n = 1; n <= lines.size(); ++n) {
        std::string why;
        const auto rec = parseJson(lines[n - 1], &why);
        if (!rec) return broken(at(n), "op.chain.not_json");
        const std::string kind = str(member(*rec, "kind"));
        const auto req = kRequired.find(kind);
        bool bad = !rec->isObject() || !eqInt(member(*rec, "seq"), static_cast<std::int64_t>(n)) || req == kRequired.end() ||
                   (n == 1) != (kind == "header");
        if (!bad)
            for (const auto& k : req->second) bad = bad || !member(*rec, k);
        if (!bad && kind == "child") bad = !kTemplates.count(str(member(*rec, "template")));
        if (!bad && kind == "verdict") bad = !kOutcomes.count(str(member(*rec, "outcome")));
        if (bad) return broken(at(n), "op.chain.malformed");
    }
    mg::Json o = mg::Json::object();
    o["outcome"] = mg::Json("verified");
    o["step"] = mg::Json();
    o["records"] = at(lines.size());
    return o;
}

}  // namespace

mg::Json verifyTranscript(const fs::path& dir, const fs::path& schemaFile, bool requireChain) {
    const auto raw = readBytes(dir / "transcript.jsonl");
    if (!raw) throw EvidenceError(kExitIo, "evidence.io.no_session", "session " + pathToUtf8(dir.filename()) + " does not exist");
    std::vector<std::string> lines;
    {
        const std::string text = decodeReplace(*raw);
        std::size_t start = 0;
        for (;;) {
            const std::size_t nl = text.find('\n', start);
            lines.push_back(text.substr(start, nl == std::string::npos ? std::string::npos : nl - start));
            if (nl == std::string::npos) break;
            start = nl + 1;
        }
        if (!lines.empty() && lines.back().empty()) lines.pop_back();
    }
    if (lines.empty()) return broken(mg::Json(), "op.chain.empty");
    std::string why;
    const auto first = parseJson(lines[0], &why);
    if (!first) return broken(at(1), "op.chain.not_json");
    if (!first->isObject() || (str(member(*first, "schema")) != kTranscriptSchema && !member(*first, "sha256"))) {
        if (requireChain) return broken(at(1), "op.chain.unchained");
        return verifyV0(lines);
    }
    const auto schemaRaw = readBytes(schemaFile);
    const auto schema = schemaRaw ? parseJson(*schemaRaw, &why) : std::nullopt;
    if (!schema) throw EvidenceError(kExitIo, "evidence.io.schema", "cannot read the transcript schema " + pathToUtf8(schemaFile.filename()));
    std::string prev = kZero;
    for (std::size_t n = 1; n <= lines.size(); ++n) {
        const std::string& line = lines[n - 1];
        const auto rec = parseJson(line, &why);
        if (!rec) return broken(at(n), "op.chain.not_json");
        const std::string kind = str(member(*rec, "kind"));
        if (!rec->isObject() || !eqInt(member(*rec, "seq"), static_cast<std::int64_t>(n)) || (n == 1) != (kind == "header") ||
            !kKinds.count(kind))
            return broken(at(n), "op.chain.malformed");
        std::string canon;
        try {
            canon = dumps(*rec, Form::CompactAscii);
        } catch (const CanonError&) {
            return broken(at(n), "op.chain.not_canonical");
        }
        if (canon != line) return broken(at(n), "op.chain.not_canonical");
        mg::Json body = mg::Json::object();
        for (const auto& [k, v] : rec->asObject())
            if (k != "sha256") body[k] = v;
        if (sha256(dumps(body, Form::CompactAscii)) != str(member(*rec, "sha256"))) return broken(at(n), "op.chain.record_hash");
        if (str(member(*rec, "prev_sha256")) != prev) return broken(at(n), "op.chain.prev_link");
        Problem problem;
        const auto* def = member((*schema)["$defs"], kind);
        if (!def) problem = std::make_pair(std::string("kind"), std::string("kind"));
        else problem = valueProblem(*rec, def, *schema, "");
        if (problem) {
            mg::Json o = mg::Json::object();
            o["outcome"] = mg::Json("schema_invalid");
            o["step"] = at(n);
            o["reason"] = mg::Json("op.schema." + problem->first);
            o["field"] = mg::Json(problem->second);
            return o;
        }
        prev = str(member(*rec, "sha256"));
    }
    std::error_code ec;
    const auto head = fs::is_regular_file(dir / "chain-head.txt", ec) ? readBytes(dir / "chain-head.txt") : std::nullopt;
    std::string h = head ? *head : std::string();
    for (char& c : h)
        if (static_cast<unsigned char>(c) >= 0x80) c = '?';  // ascii errors="replace" gives U+FFFD: never a hex digit
    const auto b = h.find_first_not_of(" \t\r\n\f\v");
    h = b == std::string::npos ? std::string() : h.substr(b, h.find_last_not_of(" \t\r\n\f\v") - b + 1);
    if (!head || h != prev) return broken(at(lines.size()), "op.chain.head");
    mg::Json o = mg::Json::object();
    o["outcome"] = mg::Json("verified");
    o["step"] = mg::Json();
    o["records"] = at(lines.size());
    o["head"] = mg::Json(prev);
    return o;
}

}  // namespace mgevidence
