// MG-3927 evidence.bundle_schema_shapes: tools/evidence/record-schemas.json evidence-bundle.schema.json is a oneOf of six
// shapes. One real output of each command (bundle write, verify, compare; lineage write, query, check), made by
// mg_evidence on the lineage fixture run (tests/r6/paper/lineage/fixtures), matches exactly one shape; {"hello":1} and
// a bundle write record without content_root match none, nor does a planted lineage query answer with an extra field or
// with `complete` as text; an incomplete answer (missing "x", empty chain) matches one. The checker below covers only the
// keywords that schema uses ($ref to #/$defs, type, const, enum, required, properties, additionalProperties false, items, pattern, minimum) and
// fails on any other keyword, so a schema edit that adds one is seen.
//   mg_core_tests bundle_schema_shapes --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "../../r6/paper/lineage/lineage_common.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <regex>
#include <set>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;

struct Checker {
    const JsonValue& root;
    std::string unknown;  // the first keyword the checker does not know

    const JsonValue& resolve(const JsonValue& s) const {
        const auto* r = s.find("$ref");
        if (!r) return s;
        const std::string prefix = "#/$defs/";
        const auto* defs = root.find("$defs");
        const auto* d = defs && r->text.rfind(prefix, 0) == 0 ? defs->find(r->text.substr(prefix.size())) : nullptr;
        if (!d) throw std::runtime_error("unresolved $ref " + r->text);
        return resolve(*d);
    }
    static bool isType(const JsonValue& v, const std::string& t) {
        using K = JsonValue::Kind;
        if (t == "object") return v.kind == K::Object;
        if (t == "array") return v.kind == K::Array;
        if (t == "string") return v.kind == K::String;
        if (t == "boolean") return v.kind == K::Bool;
        if (t == "null") return v.kind == K::Null;
        if (t == "number") return v.kind == K::Number;
        if (t == "integer") return v.kind == K::Number && v.text.find_first_of(".eE") == std::string::npos;
        return false;
    }
    bool matches(const JsonValue& v, const JsonValue& schemaIn) {
        const JsonValue& s = resolve(schemaIn);
        static const std::set<std::string> known = {"$schema", "$id", "$ref", "$defs", "title", "description", "oneOf", "type",
                                                    "const", "enum", "required", "properties", "additionalProperties", "items",
                                                    "pattern", "minimum"};
        for (const auto& [k, _] : s.members)
            if (!known.count(k) && unknown.empty()) unknown = k;
        if (const auto* t = s.find("type")) {
            bool any = false;
            if (t->kind == JsonValue::Kind::String) any = isType(v, t->text);
            for (const auto& x : t->items) any = any || isType(v, x.text);
            if (!any) return false;
        }
        if (const auto* c = s.find("const"); c && mgh::canonical(*c) != mgh::canonical(v)) return false;
        if (const auto* e = s.find("enum")) {
            bool in = false;
            for (const auto& x : e->items) in = in || mgh::canonical(x) == mgh::canonical(v);
            if (!in) return false;
        }
        if (const auto* m = s.find("minimum"); m && v.kind == JsonValue::Kind::Number && std::stod(v.text) < std::stod(m->text))
            return false;
        if (const auto* p = s.find("pattern"); p && v.kind == JsonValue::Kind::String && !std::regex_search(v.text, std::regex(p->text)))
            return false;
        if (v.kind == JsonValue::Kind::Object) {
            if (const auto* r = s.find("required"))
                for (const auto& k : r->items)
                    if (!v.find(k.text)) return false;
            const auto* props = s.find("properties");
            for (const auto& [k, x] : v.members) {
                const JsonValue* ps = props ? props->find(k) : nullptr;
                if (ps && !matches(x, *ps)) return false;
                if (!ps) {
                    const auto* ap = s.find("additionalProperties");
                    if (ap && ap->kind == JsonValue::Kind::Bool && !ap->boolean) return false;
                }
            }
        }
        if (v.kind == JsonValue::Kind::Array)
            if (const auto* it = s.find("items"))
                for (const auto& x : v.items)
                    if (!matches(x, *it)) return false;
        if (const auto* one = s.find("oneOf")) {
            int n = 0;
            for (const auto& alt : one->items) n += matches(v, alt) ? 1 : 0;
            if (n != 1) return false;
        }
        return true;
    }
    // How many of the top-level oneOf shapes `v` matches.
    int shapes(const JsonValue& v) {
        int n = 0;
        for (const auto& alt : root.find("oneOf")->items) n += matches(v, alt) ? 1 : 0;
        return n;
    }
};

}  // namespace

MG_TEST_MAIN_ARGS(bundle_schema_shapes, int argc, char** argv) {
    mgh::Report rep("bundle_schema_shapes");
    const hb::Bins bins = hb::parseBins(argc, argv);
    mgtest::ScopedTempDir dir("mg3927-");
    const fs::path tmp = dir.path();
    std::string err = !bins.error.empty() ? bins.error : !dir.ok() ? std::string("no scratch folder") : std::string();
    if (err.empty()) err = lin::makeRun(bins, tmp);
    if (!rep.check(err.empty(), "BSS-000", "usage, scratch folder or bundled fixture run: " + err)) return rep.finish();
    const JsonValue all = lin::readJson(bins.source / "tools/evidence/record-schemas.json");
    const JsonValue* schema = all.find("evidence-bundle.schema.json");
    if (!rep.check(schema && schema->find("oneOf") && schema->find("oneOf")->items.size() == 6, "BSS-001",
                   "evidence-bundle.schema.json with six oneOf shapes"))
        return rep.finish();
    Checker ck{*schema, {}};
    const fs::path d = tmp / "run";
    const std::string bundle = (d / "bundle.zip").string(), tables = lin::tablesList(bins).string();
    const std::vector<std::pair<std::string, std::vector<std::string>>> commands = {
        {"bundle write", {"bundle", "write", d.string(), "--out", (tmp / "again.zip").string()}},
        {"bundle verify", {"bundle", "verify", bundle}},
        {"bundle compare", {"bundle", "compare", "--reference", bundle, "--candidate", (tmp / "again.zip").string(), "--report-dir",
                            (tmp / "cleanroom").string()}},
        {"lineage write", {"lineage", "write", bundle, "--tables", tables}},
        {"lineage query", {"lineage", "query", "T2", "--lineage", (d / "lineage").string()}},
        {"lineage check", {"lineage", "check", bundle, "--lineage", (d / "lineage").string()}}};
    for (const auto& [name, args] : commands) {
        const auto r = lin::run(bins, args);
        if (!rep.check(r.code() == 0 && r.doc.kind == JsonValue::Kind::Object, "BSS-010", name + " ran: " + r.brief())) continue;
        const int n = ck.shapes(r.doc);
        rep.check(n == 1, "BSS-011", name + " matches " + std::to_string(n) + " shapes (want 1): " + mgh::canonical(r.doc).substr(0, 400));
    }
    rep.check(ck.shapes(mgh::parseJson(R"({"hello": 1})")) == 0, "BSS-020", R"({"hello":1} matches a shape)");
    const JsonValue noRoot = mgh::parseJson(R"({"schema": "midigenesis.r6.bundle_manifest.v1", "outcome": "bundled", "run_id": "r",
        "files": 3, "environment_root": "0000000000000000000000000000000000000000000000000000000000000000"})");
    rep.check(ck.shapes(noRoot) == 0, "BSS-021", "a bundle write record without content_root matches a shape");
    const auto answer = [&](const char* text) { return ck.shapes(mgh::parseJson(text)); };  // planted lineage query answers
    rep.check(answer(R"({"id": "T2", "complete": true, "missing": null, "chain": [], "note": "x"})") == 0, "BSS-022",
              "a lineage query answer with an extra field matches a shape");
    const int notFound = answer(R"({"id": "T2", "complete": false, "missing": "x", "chain": []})");
    rep.check(notFound == 1, "BSS-023", "an incomplete lineage query answer matches " + std::to_string(notFound) + " shapes (want 1)");
    rep.check(answer(R"({"id": "T2", "complete": "true", "missing": null, "chain": []})") == 0, "BSS-024",
              "a lineage query answer with complete as text matches a shape");
    rep.check(ck.unknown.empty(), "BSS-030", "the schema uses a keyword this checker does not know: " + ck.unknown);
    return rep.finish();
}
