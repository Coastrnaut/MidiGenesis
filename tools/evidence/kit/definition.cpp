// MG-1042: the strict reader of mg.kit.definition/1, the two catalog readers, canonical form and the field table.
//
// Order of checks inside one definition (FR-002 "first fault in document order"):
//   1. the whole document: size, encoding, parse (path "$"); the root must be an object;
//   2. the version gate: `draft`/`migration` present -> draft; `schema` missing -> missing_field, not the supported
//      string -> version_unknown (no other field is read under an unknown version);
//   3. every object's keys in the order of the input bytes (unknown_field, then the value's own checks, nested objects
//      depth first); when an object closes: its missing required fields (field table order), then its cross-field
//      rules (arm: operation in the catalog; brief_set: in the catalog; root: analysis.primary in checks, then the
//      mode/budget rule).
#include "kit.h"

#include "canonjson.h"
#include "error_map.h"
#include "files.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/simple_id.h"
#include "midigenesis/core/text.h"

#include <algorithm>
#include <functional>

namespace mgevidence::kit {

void refuse(const std::string& code, const std::string& path, const std::string& message) {
    throw EvidenceError(kExitValidation, "evidence.kit." + code, (path.empty() ? std::string("$") : path) + ": " + message);
}

std::vector<std::string>& openTrace() {
    static std::vector<std::string> t;
    return t;
}

std::string toolVersion() { return std::string(kToolVersion) + " " + kKitVersion; }

std::string lfSha256(const std::string& bytes) { return sha256(crlfToLf(bytes)); }

namespace {

std::string child(const std::string& path, const std::string& key) { return path.empty() ? key : path + "." + key; }
std::string index(const std::string& path, std::size_t i) { return path + "[" + std::to_string(i) + "]"; }

// Records the key order of every object of a JSON text that already parsed. Keys are decoded by the same parser.
class KeyOrder {
public:
    KeyOrder(std::string_view s, std::map<std::string, std::vector<std::string>>& out) : s_(s), out_(out) {}
    void run() { value(""); }

private:
    std::string_view s_;
    std::map<std::string, std::vector<std::string>>& out_;
    std::size_t p_ = 0;

    void ws() { while (p_ < s_.size() && (s_[p_] == ' ' || s_[p_] == '\n' || s_[p_] == '\r' || s_[p_] == '\t')) ++p_; }
    std::string str() {
        const std::size_t start = p_++;
        while (p_ < s_.size() && s_[p_] != '"') p_ += (s_[p_] == '\\') ? 2 : 1;
        ++p_;
        auto r = mg::Json::parse(s_.substr(start, p_ - start));
        return r.ok() ? r.value().asString() : std::string();
    }
    void value(const std::string& path) {
        ws();
        if (p_ >= s_.size()) return;
        const char c = s_[p_];
        if (c == '{') {
            ++p_;
            auto& keys = out_[path];
            ws();
            if (p_ < s_.size() && s_[p_] == '}') { ++p_; return; }
            while (p_ < s_.size()) {
                ws();
                const std::string key = str();
                keys.push_back(key);
                ws();
                ++p_;  // ':'
                value(child(path, key));
                ws();
                if (p_ < s_.size() && s_[p_] == ',') { ++p_; continue; }
                ++p_;  // '}'
                return;
            }
        } else if (c == '[') {
            ++p_;
            ws();
            if (p_ < s_.size() && s_[p_] == ']') { ++p_; return; }
            for (std::size_t i = 0; p_ < s_.size(); ++i) {
                value(index(path, i));
                ws();
                if (p_ < s_.size() && s_[p_] == ',') { ++p_; continue; }
                ++p_;  // ']'
                return;
            }
        } else if (c == '"') {
            str();
        } else {
            while (p_ < s_.size() && s_[p_] != ',' && s_[p_] != '}' && s_[p_] != ']' && s_[p_] != ' ' && s_[p_] != '\n' &&
                   s_[p_] != '\r' && s_[p_] != '\t')
                ++p_;
        }
    }
};

std::string canonicalPath(const std::string& file) {
    std::error_code ec;
    auto p = std::filesystem::absolute(pathFromUtf8(file), ec);
    if (ec) p = pathFromUtf8(file);
    return pathToUtf8(p.lexically_normal());
}

std::size_t codePoints(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s) n += (c & 0xC0) != 0x80;
    return n;
}

}  // namespace

Input readInput(const std::string& file, std::size_t maxBytes) {
    openTrace().push_back(canonicalPath(file));
    auto r = mg::platform::readLimited(pathFromUtf8(file), maxBytes);
    if (!r.ok()) {
        if (r.error().code == "io.too_large")
            refuse("too_large", "$", file + " is larger than " + std::to_string(maxBytes) + " bytes");
        throw fromHelperError(r.error());
    }
    Input in;
    in.file = file;
    in.bytes = std::move(r).value();
    if (in.bytes.size() >= 3 && static_cast<unsigned char>(in.bytes[0]) == 0xEF &&
        static_cast<unsigned char>(in.bytes[1]) == 0xBB && static_cast<unsigned char>(in.bytes[2]) == 0xBF)
        refuse("encoding", "$", file + " starts with a byte-order mark");
    if (!mg::text::isValidUtf8(in.bytes)) refuse("encoding", "$", file + " is not valid UTF-8");
    mg::Json::Limits lim;
    lim.maxBytes = maxBytes;
    lim.maxDepth = kMaxDepth;
    lim.strictIntegers = true;
    lim.strictUtf8 = true;
    auto parsed = mg::Json::parse(in.bytes, lim);
    if (!parsed.ok()) {
        const auto& e = parsed.error();
        const std::string what = file + ": " + e.message;
        if (e.code == "json.duplicate_key") refuse("duplicate_key", "$", what);
        if (e.code == "json.too_deep" || e.code == "json.too_large" || e.code == "json.too_many") refuse("too_large", "$", what);
        if (e.code == "json.utf8") refuse("encoding", "$", what);
        if (e.code == "json.int_range") refuse("range", "$", what);
        refuse("type", "$", file + " is not JSON: " + e.message);
    }
    in.doc = std::move(parsed).value();
    KeyOrder(in.bytes, in.keyOrder).run();
    return in;
}

void requireSimpleId(const mg::Json& v, const std::string& path) {
    if (!v.isString()) refuse("type", path, "must be a string id");
    const std::string s = v.asString();
    if (mg::ids::hasPathSyntax(s)) refuse("path", path, "ids are simple ids, never paths");
    if (!mg::ids::isSimpleName(s)) refuse("range", path, "must be 1-64 characters of a-z, 0-9, -, _, . starting with a letter or digit");
}

namespace {

// ------------------------------------------------------------------------------------------------- field table
struct Field {
    std::string name, type;
    bool required;
    std::string bounds;
    std::vector<std::string> enums;
};
struct Object {
    std::string name;
    std::vector<Field> fields;
};

const std::vector<std::string> kModes = {"offline_development", "mock", "replay", "dry_run", "local_model", "paid"};
const std::vector<std::string> kZeroBudgetModes = {"offline_development", "mock", "replay", "dry_run"};

const std::vector<Object>& table() {
    static const std::vector<Object> t = {
        {"definition",
         {{"schema", "string", true, "exactly mg.kit.definition/1", {kDefinitionSchema}},
          {"id", "simple_id", true, "1-64 characters a-z 0-9 - _ ., first a letter or digit, no ..", {}},
          {"question", "string", true, "1-500 characters", {}},
          {"brief_set", "object:brief_set", true, "listed in the brief-set catalog", {}},
          {"seeds", "list:integer", true, "1-1024 items, each 0-4294967295, unique", {}},
          {"design", "object:design", true, "", {}},
          {"arms", "list:object:arm", true, "2-16 items, ids unique", {}},
          {"checks", "list:simple_id", true, "0-64 items, unique", {}},
          {"analysis", "object:analysis", true, "", {}},
          {"outputs", "object:outputs", true, "", {}},
          {"requested_mode", "string", true, "", kModes},
          {"requested_budget_usd", "decimal_string", true,
           "0 or a decimal with at most 6 decimals; 0 in offline_development, mock, replay, dry_run", {}}}},
        {"brief_set",
         {{"id", "simple_id", true, "1-64 characters", {}}, {"version", "integer", true, "1-2147483647", {}}}},
        {"design",
         {{"unit", "string", true, "", {"brief", "brief_seed"}}, {"pairing", "string", true, "", {"brief_seed", "brief", "none"}}}},
        {"arm",
         {{"id", "simple_id", true, "unique within arms", {}},
          {"operation", "simple_id", true, "with version, listed in the operation catalog", {}},
          {"version", "integer", true, "1-2147483647", {}},
          {"params", "params", true, "at most 32 simple-id keys; string 1-256 characters, integer, boolean or a list (0-256 items) of those", {}}}},
        {"analysis",
         {{"primary", "simple_id", true, "one of checks", {}}, {"method", "simple_id", true, "", {}}}},
        {"outputs", {{"midi", "boolean", true, "", {}}, {"blind_packet", "boolean", true, "", {}}}},
    };
    return t;
}

const Object& spec(const std::string& name) {
    for (const auto& o : table())
        if (o.name == name) return o;
    throw std::logic_error("kit: no object " + name);
}

// --------------------------------------------------------------------------------------------- scalar checks
void requireString(const mg::Json& v, const std::string& path, std::size_t maxChars) {
    if (!v.isString()) refuse("type", path, "must be a string");
    const auto n = codePoints(v.asString());
    if (n < 1 || n > maxChars) refuse("range", path, "must be 1-" + std::to_string(maxChars) + " characters");
}

std::int64_t requireInt(const mg::Json& v, const std::string& path, std::int64_t lo, std::int64_t hi) {
    if (!v.isInt()) refuse("type", path, "must be an integer");
    const std::int64_t x = v.asIntExact().value();
    if (x < lo || x > hi) refuse("range", path, "must be " + std::to_string(lo) + "-" + std::to_string(hi));
    return x;
}

void requireEnum(const mg::Json& v, const std::string& path, const std::vector<std::string>& values) {
    if (!v.isString()) refuse("type", path, "must be a string");
    if (std::find(values.begin(), values.end(), v.asString()) == values.end()) {
        std::string list;
        for (const auto& x : values) list += (list.empty() ? "" : ", ") + x;
        refuse("range", path, "must be one of " + list);
    }
}

// Exact decimal string, at most 6 decimals, as integer micro-USD.
std::int64_t requireMoney(const mg::Json& v, const std::string& path) {
    if (!v.isString()) refuse("type", path, "money is a decimal string, never a number");
    const std::string s = v.asString();
    const auto dot = s.find('.');
    const std::string whole = s.substr(0, dot), frac = dot == std::string::npos ? std::string() : s.substr(dot + 1);
    auto digits = [](const std::string& x) { return !x.empty() && std::all_of(x.begin(), x.end(), [](char c) { return c >= '0' && c <= '9'; }); };
    if (!digits(whole) || (dot != std::string::npos && !digits(frac)) || frac.size() > 6 || whole.size() > 9 ||
        (whole.size() > 1 && whole[0] == '0'))
        refuse("range", path, "must be 0 or a decimal with at most 6 decimals");
    std::int64_t micro = std::stoll(whole) * 1000000;
    std::string f = frac;
    f.resize(6, '0');
    return micro + std::stoll(f);
}

// ------------------------------------------------------------------------------------------- object walker
class Reader {
public:
    Reader(const Input& in, const Catalogs& cat) : in_(in), cat_(cat) {}

    void root() {
        const mg::Json& d = in_.doc;
        if (!d.isObject()) refuse("type", "$", "a definition is a JSON object");
        if (d.contains("draft") || d.contains("migration"))
            refuse("draft", "draft", "a migration draft is refused until a person resolves the migration block and removes it");
        if (!d.contains("schema")) refuse("missing_field", "schema", "the schema version is required (supported: " + std::string(kDefinitionSchema) + ")");
        if (!d["schema"].isString() || d["schema"].asString() != kDefinitionSchema)
            refuse("version_unknown", "schema", "unsupported version; the supported version is " + std::string(kDefinitionSchema));
        object("", "definition", d);
        // cross-field rules at the root's close
        const auto& checks = d["checks"].asArray();
        const std::string primary = d["analysis"]["primary"].asString();
        if (std::none_of(checks.begin(), checks.end(), [&](const mg::Json& c) { return c.asString() == primary; }))
            refuse("range", "analysis.primary", "must be one of checks");
        const std::string mode = d["requested_mode"].asString();
        if (std::find(kZeroBudgetModes.begin(), kZeroBudgetModes.end(), mode) != kZeroBudgetModes.end() && budgetMicro_ != 0)
            refuse("mode_budget", "requested_budget_usd", "mode " + mode + " requires budget 0 (a definition never authorizes spending)");
    }

private:
    const Input& in_;
    const Catalogs& cat_;
    std::int64_t budgetMicro_ = 0;
    std::set<std::string> armIds_;

    const std::vector<std::string>& keys(const std::string& path) {
        static const std::vector<std::string> none;
        auto it = in_.keyOrder.find(path);
        return it == in_.keyOrder.end() ? none : it->second;
    }

    void object(const std::string& path, const std::string& name, const mg::Json& v) {
        if (!v.isObject()) refuse("type", path, "must be an object");
        const Object& o = spec(name);
        for (const auto& k : keys(path)) {
            const auto f = std::find_if(o.fields.begin(), o.fields.end(), [&](const Field& x) { return x.name == k; });
            if (f == o.fields.end()) refuse("unknown_field", child(path, k), "is not a field of " + name);
            field(child(path, k), name, *f, v[k]);
        }
        for (const auto& f : o.fields)
            if (f.required && !v.contains(f.name)) refuse("missing_field", child(path, f.name), "is required");
        if (name == "arm") {
            const std::string op = v["operation"].asString();
            const std::int64_t ver = v["version"].asInt();
            if (!cat_.hasOperation(op, ver))
                refuse("operation_unknown", path, "operation " + op + " version " + std::to_string(ver) + " is not in the operation catalog");
        }
        if (name == "brief_set") {
            const std::string id = v["id"].asString();
            const std::int64_t ver = v["version"].asInt();
            if (!cat_.hasBriefSet(id, ver))
                refuse("brief_set_unknown", path, "brief set " + id + " version " + std::to_string(ver) + " is not in the brief-set catalog");
        }
    }

    void field(const std::string& path, const std::string& owner, const Field& f, const mg::Json& v) {
        if (f.name == "schema" && owner == "definition") return;  // checked by the version gate
        if (f.type == "simple_id") {
            requireSimpleId(v, path);
            if (owner == "arm" && f.name == "id" && !armIds_.insert(v.asString()).second)
                refuse("duplicate_id", path, "arm id " + v.asString() + " is repeated");
            return;
        }
        if (f.type == "integer") return (void)requireInt(v, path, 1, 2147483647);
        if (f.type == "boolean") {
            if (!v.isBool()) refuse("type", path, "must be true or false");
            return;
        }
        if (f.type == "decimal_string") {
            budgetMicro_ = requireMoney(v, path);
            return;
        }
        if (f.type == "string") {
            if (!f.enums.empty()) return requireEnum(v, path, f.enums);
            return requireString(v, path, f.name == "question" ? 500 : 256);
        }
        if (f.type.rfind("object:", 0) == 0) return object(path, f.type.substr(7), v);
        if (f.type == "params") return params(path, v);
        if (f.name == "seeds") return seeds(path, v);
        if (f.name == "arms") return arms(path, v);
        if (f.name == "checks") return checks(path, v);
        throw std::logic_error("kit: no rule for " + path);
    }

    const mg::JsonArray& list(const std::string& path, const mg::Json& v, std::size_t lo, std::size_t hi) {
        if (!v.isArray()) refuse("type", path, "must be a list");
        const auto& a = v.asArray();
        if (a.size() < lo || a.size() > hi) refuse("range", path, "must hold " + std::to_string(lo) + "-" + std::to_string(hi) + " items");
        return a;
    }

    void seeds(const std::string& path, const mg::Json& v) {
        const auto& a = list(path, v, 1, 1024);
        std::set<std::int64_t> seen;
        for (std::size_t i = 0; i < a.size(); ++i) {
            const auto s = requireInt(a[i], index(path, i), 0, 4294967295LL);
            if (!seen.insert(s).second) refuse("duplicate_id", index(path, i), "seed " + std::to_string(s) + " is repeated");
        }
    }

    void arms(const std::string& path, const mg::Json& v) {
        const auto& a = list(path, v, 2, 16);
        for (std::size_t i = 0; i < a.size(); ++i) {
            const std::string p = index(path, i);
            if (!a[i].isObject()) refuse("type", p, "an arm is an object");
            object(p, "arm", a[i]);
        }
    }

    void checks(const std::string& path, const mg::Json& v) {
        const auto& a = list(path, v, 0, 64);
        std::set<std::string> seen;
        for (std::size_t i = 0; i < a.size(); ++i) {
            requireSimpleId(a[i], index(path, i));
            if (!seen.insert(a[i].asString()).second) refuse("duplicate_id", index(path, i), "check " + a[i].asString() + " is repeated");
        }
    }

    void scalarParam(const std::string& path, const mg::Json& v) {
        if (v.isString()) return requireString(v, path, 256);
        if (v.isInt() || v.isBool()) return;
        refuse("type", path, "a parameter is a string, an integer, a boolean or a list of those");
    }

    void params(const std::string& path, const mg::Json& v) {
        if (!v.isObject()) refuse("type", path, "must be an object");
        if (v.asObject().size() > 32) refuse("range", path, "at most 32 parameters");
        for (const auto& k : keys(path)) {
            const std::string p = child(path, k);
            requireSimpleId(mg::Json(k), p);
            const mg::Json& x = v[k];
            if (x.isArray()) {
                const auto& a = list(p, x, 0, 256);
                for (std::size_t i = 0; i < a.size(); ++i) {
                    if (a[i].isArray() || a[i].isObject()) refuse("type", index(p, i), "lists hold scalars only");
                    scalarParam(index(p, i), a[i]);
                }
            } else {
                scalarParam(p, x);
            }
        }
    }
};

// ------------------------------------------------------------------------------------------------ catalogs
void exactKeys(const Input& in, const std::string& path, const mg::Json& v, const std::vector<std::string>& fields) {
    if (!v.isObject()) refuse("type", path, "must be an object (" + in.file + ")");
    auto it = in.keyOrder.find(path);
    if (it != in.keyOrder.end())
        for (const auto& k : it->second)
            if (std::find(fields.begin(), fields.end(), k) == fields.end()) refuse("unknown_field", child(path, k), "is not a field (" + in.file + ")");
    for (const auto& f : fields)
        if (!v.contains(f)) refuse("missing_field", child(path, f), "is required (" + in.file + ")");
}

const mg::JsonArray& catalogList(const Input& in, const std::string& schema, const std::string& listName) {
    exactKeys(in, "", in.doc, {"schema", listName});
    if (in.doc["schema"].asString() != schema) refuse("version_unknown", "schema", "the catalog version must be " + schema + " (" + in.file + ")");
    if (!in.doc[listName].isArray()) refuse("type", listName, "must be a list (" + in.file + ")");
    return in.doc[listName].asArray();
}

}  // namespace

bool Catalogs::hasOperation(const std::string& id, std::int64_t v) const {
    return std::find(operations.begin(), operations.end(), std::make_pair(id, v)) != operations.end();
}
bool Catalogs::hasBriefSet(const std::string& id, std::int64_t v) const {
    return std::find(briefSets.begin(), briefSets.end(), std::make_pair(id, v)) != briefSets.end();
}

std::string Catalogs::briefSetHash(const std::string& id, std::int64_t v) const {
    for (std::size_t i = 0; i < briefSets.size(); ++i)
        if (briefSets[i] == std::make_pair(id, v)) return briefSetHashes[i];
    return {};
}

Catalogs loadCatalogs(const std::string& operationsFile, const std::string& briefSetsFile) {
    Catalogs c;
    const Input ops = readInput(operationsFile);
    const auto& oa = catalogList(ops, kOperationsSchema, "operations");
    for (std::size_t i = 0; i < oa.size(); ++i) {
        const std::string p = index("operations", i);
        exactKeys(ops, p, oa[i], {"id", "version"});
        requireSimpleId(oa[i]["id"], child(p, "id"));
        const auto v = requireInt(oa[i]["version"], child(p, "version"), 1, 2147483647);
        auto pr = std::make_pair(oa[i]["id"].asString(), v);
        if (c.hasOperation(pr.first, pr.second)) refuse("duplicate_id", p, "operation " + pr.first + " version " + std::to_string(v) + " is repeated (" + operationsFile + ")");
        c.operations.push_back(pr);
    }
    const Input briefs = readInput(briefSetsFile);
    const auto& ba = catalogList(briefs, kBriefSetsSchema, "brief_sets");
    for (std::size_t i = 0; i < ba.size(); ++i) {
        const std::string p = index("brief_sets", i);
        exactKeys(briefs, p, ba[i], {"id", "version", "sha256"});
        requireSimpleId(ba[i]["id"], child(p, "id"));
        const auto v = requireInt(ba[i]["version"], child(p, "version"), 1, 2147483647);
        if (!ba[i]["sha256"].isString() || !mg::ids::isLowerHex(ba[i]["sha256"].asString(), 64))
            refuse("range", child(p, "sha256"), "must be 64 lower-case hex (" + briefSetsFile + ")");
        auto pr = std::make_pair(ba[i]["id"].asString(), v);
        if (c.hasBriefSet(pr.first, pr.second)) refuse("duplicate_id", p, "brief set " + pr.first + " version " + std::to_string(v) + " is repeated (" + briefSetsFile + ")");
        c.briefSets.push_back(pr);
        c.briefSetHashes.push_back(ba[i]["sha256"].asString());
    }
    c.operationsSha256 = lfSha256(ops.bytes);
    c.briefSetsSha256 = lfSha256(briefs.bytes);
    return c;
}

Definition validateDefinition(const Input& in, const Catalogs& cat) {
    Reader(in, cat).root();
    Definition d;
    d.file = in.file;
    d.doc = in.doc;
    d.id = in.doc["id"].asString();
    d.canonical = dumps(in.doc, Form::Compact) + "\n";
    d.sha256 = sha256(d.canonical);
    return d;
}

mg::Json describe() {
    mg::Json objects = mg::Json::object();
    for (const auto& o : table()) {
        mg::Json fields = mg::Json::array();
        for (const auto& f : o.fields) {
            mg::Json row = mg::Json::object();
            row["field"] = f.name;
            row["type"] = f.type;
            row["required"] = f.required;
            row["bounds"] = f.bounds;
            mg::Json e = mg::Json::array();
            for (const auto& x : f.enums) e.push(x);
            row["enum"] = e;
            fields.push(row);
        }
        objects[o.name] = fields;
    }
    mg::Json r = mg::Json::object();
    r["schema"] = "mg.kit.describe/1";
    r["definition_schema"] = kDefinitionSchema;
    r["objects"] = objects;
    return r;
}

}  // namespace mgevidence::kit
