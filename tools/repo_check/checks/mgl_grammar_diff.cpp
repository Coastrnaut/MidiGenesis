// mgl-grammar-diff (CTest governance.r6_mgl_grammar_diff, MG-727, R6-171): MGL grammar changes are classified and a
// structural change needs a grammar revision bump. Contract: docs/mgl/grammar/versioning.md.
//   mg_repo_check mgl-grammar-diff [--manifest P] [--grammar P]   check the committed grammar against its frozen copy
//   mg_repo_check mgl-grammar-diff --old A --new B                print the classified changes between two grammars
// Classes (spec FR-006): breaking = something removed, narrowed or reinterpreted (removed production, alternative,
// enumerated value, keyword, punctuation, terminal or start symbol; changed terminal pattern or production kind; added or
// changed limit; added keyword, which reserves a word); additive = added production, alternative, enumerated value,
// punctuation, terminal or start symbol, or an alternative extended only by optional/repeated groups; editorial =
// notes, sentences, contexts, codes, follow lists, AST names, examples and other descriptive fields.
// Run-mode defects (exit 1): no frozen copy for the committed grammar revision; a structural change against that copy
// (changed without a revision bump); a frozen copy whose SHA-256 differs from its record; a recorded classification
// that differs from the computed one; a breaking change that keeps the language major version.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>

#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

struct Change {
    std::string cls;  // additive | breaking | editorial
    std::string where;
    std::string what;
};

// Top-level split of an EBNF right-hand side (outside quotes and brackets).
std::vector<std::string> splitTop(std::string_view rhs, char sep) {
    std::vector<std::string> out;
    std::string cur;
    int depth = 0;
    char quote = 0;
    for (char ch : rhs) {
        if (quote) {
            if (ch == quote) quote = 0;
            cur += ch;
            continue;
        }
        if (ch == '"' || ch == '\'') quote = ch;
        else if (ch == '[' || ch == '{' || ch == '(') ++depth;
        else if (ch == ']' || ch == '}' || ch == ')') --depth;
        if (ch == sep && depth == 0) {
            out.push_back(trim(cur));
            cur.clear();
            continue;
        }
        cur += ch;
    }
    out.push_back(trim(cur));
    return out;
}

std::string collapse(std::string_view s) {
    std::string out;
    bool space = false;
    for (char ch : s) {
        if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
            space = !out.empty();
            continue;
        }
        if (space) out += ' ';
        space = false;
        out += ch;
    }
    return out;
}

// Elements of one alternative (split at top-level commas), with the top-level [ ] / { } groups taken apart.
struct Shape {
    std::vector<std::string> core;    // elements that are not optional/repeated groups
    std::multiset<std::string> groups;  // optional/repeated groups
};

Shape shapeOf(const std::string& alternative) {
    Shape s;
    for (const auto& el : splitTop(alternative, ',')) {
        const std::string e = collapse(el);
        if (e.empty()) continue;
        if ((e.front() == '[' && e.back() == ']') || (e.front() == '{' && e.back() == '}')) s.groups.insert(e);
        else s.core.push_back(e);
    }
    return s;
}

// True when `added` is `removed` with extra optional/repeated groups only (every old group kept).
bool extends(const std::string& removed, const std::string& added) {
    const Shape a = shapeOf(removed), b = shapeOf(added);
    if (a.core != b.core || b.groups.size() <= a.groups.size()) return false;
    return std::includes(b.groups.begin(), b.groups.end(), a.groups.begin(), a.groups.end());
}

std::set<std::string> stringSet(const Json& arr) {
    std::set<std::string> s;
    if (arr.isArray())
        for (const auto& v : arr.asArray()) s.insert(v.asString());
    return s;
}

std::map<std::string, Json> byName(const Json& arr) {
    std::map<std::string, Json> m;
    if (arr.isArray())
        for (const auto& v : arr.asArray()) m[v["name"].asString()] = v;
    return m;
}

void setDiff(std::vector<Change>& out, const std::set<std::string>& a, const std::set<std::string>& b, const std::string& what,
             const char* removedCls, const char* addedCls, const std::string& addedWhy) {
    for (const auto& x : a)
        if (!b.count(x)) out.push_back({removedCls, what, "'" + x + "' removed"});
    for (const auto& x : b)
        if (!a.count(x)) out.push_back({addedCls, what, "'" + x + "' added" + addedWhy});
}

void editorialFields(std::vector<Change>& out, const Json& a, const Json& b, const std::string& where,
                     const std::set<std::string>& structural) {
    std::set<std::string> keys;
    for (const auto& [k, v] : a.asObject()) keys.insert(k);
    for (const auto& [k, v] : b.asObject()) keys.insert(k);
    for (const auto& k : keys)
        if (!structural.count(k) && !(a[k] == b[k])) out.push_back({"editorial", where, "field " + k + " changed"});
}

std::vector<Change> classify(const Json& oldG, const Json& newG) {
    std::vector<Change> out;
    setDiff(out, stringSet(oldG["keywords"]), stringSet(newG["keywords"]), "keywords", "breaking", "breaking",
            " (reserves a word that was an Identifier)");
    setDiff(out, stringSet(oldG["punctuation"]), stringSet(newG["punctuation"]), "punctuation", "breaking", "additive", "");
    setDiff(out, stringSet(oldG["start"]), stringSet(newG["start"]), "start", "breaking", "additive", "");
    const auto ot = byName(oldG["terminals"]), nt = byName(newG["terminals"]);
    for (const auto& [name, t] : ot) {
        const auto it = nt.find(name);
        if (it == nt.end()) {
            out.push_back({"breaking", "terminal " + name, "removed"});
            continue;
        }
        if (!(t["pattern"] == it->second["pattern"]))
            out.push_back({"breaking", "terminal " + name, "pattern changed from " + t["pattern"].asString() + " to " +
                                                               it->second["pattern"].asString()});
        editorialFields(out, t, it->second, "terminal " + name, {"name", "pattern"});
    }
    for (const auto& [name, t] : nt)
        if (!ot.count(name)) out.push_back({"additive", "terminal " + name, "added"});
    const auto op = byName(oldG["productions"]), np = byName(newG["productions"]);
    for (const auto& [name, p] : op) {
        const auto it = np.find(name);
        const std::string where = "production " + name;
        if (it == np.end()) {
            out.push_back({"breaking", where, "removed"});
            continue;
        }
        const Json& q = it->second;
        if (!(p["kind"] == q["kind"]))
            out.push_back({"breaking", where, "kind changed from " + p["kind"].asString() + " to " + q["kind"].asString()});
        std::set<std::string> oa, na;
        for (const auto& a : splitTop(p["rhs"].asString(), '|')) oa.insert(collapse(a));
        for (const auto& a : splitTop(q["rhs"].asString(), '|')) na.insert(collapse(a));
        std::set<std::string> added;
        for (const auto& a : na)
            if (!oa.count(a)) added.insert(a);
        for (const auto& r : oa) {
            if (na.count(r)) continue;
            const auto ext = std::find_if(added.begin(), added.end(), [&](const std::string& a) { return extends(r, a); });
            if (ext != added.end()) {
                out.push_back({"additive", where, "alternative " + r + " extended to " + *ext});
                added.erase(ext);
            } else {
                out.push_back({"breaking", where,
                               (r.size() > 1 && r.front() == '\'' ? "enumerated value " : "alternative ") + r + " removed"});
            }
        }
        for (const auto& a : added)
            out.push_back({"additive", where, (a.size() > 1 && a.front() == '\'' ? "enumerated value " : "alternative ") + a +
                                                  " added"});
        const Json ol = p["limits"].isObject() ? p["limits"] : Json::object();
        const Json nl = q["limits"].isObject() ? q["limits"] : Json::object();
        for (const auto& [k, v] : nl.asObject()) {
            if (!ol.contains(k)) out.push_back({"breaking", where, "limit " + k + " added"});
            else if (!(ol[k] == v)) out.push_back({"breaking", where, "limit " + k + " changed"});
        }
        for (const auto& [k, v] : ol.asObject())
            if (!nl.contains(k)) out.push_back({"additive", where, "limit " + k + " removed"});
        editorialFields(out, p, q, where, {"name", "kind", "rhs", "limits"});
    }
    for (const auto& [name, p] : np)
        if (!op.count(name)) out.push_back({"additive", "production " + name, "added"});
    editorialFields(out, oldG, newG, "grammar",
                    {"keywords", "punctuation", "start", "terminals", "productions", "revision", "table_sha256", "language",
                     "grammar"});
    return out;
}

std::string overall(const std::vector<Change>& cs) {
    std::string r = "none";
    for (const auto& c : cs) {
        if (c.cls == "breaking") return "breaking";
        if (c.cls == "additive") r = "additive";
        else if (r == "none") r = "editorial";
    }
    return r;
}

std::string argValue(const Context& ctx, std::string_view name) {
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == name) return ctx.args[i + 1];
    return {};
}

fs::path resolve(const Context& ctx, const std::string& p, const char* fallback) {
    const fs::path q = pathFromUtf8(p.empty() ? std::string(fallback) : p);
    return q.is_absolute() ? q : ctx.root / q;
}

int diffMode(const Context& ctx) {
    std::string err;
    const auto a = readJson(resolve(ctx, argValue(ctx, "--old"), ""), &err);
    const auto b = a ? readJson(resolve(ctx, argValue(ctx, "--new"), ""), &err) : std::nullopt;
    if (!a || !b) {
        std::cout << "mgl-grammar-diff: " << err << "\n";
        return kExitError;
    }
    const auto cs = classify(*a, *b);
    for (const auto& c : cs) std::cout << c.cls << " " << c.where << ": " << c.what << "\n";
    std::cout << "classification: " << overall(cs) << "\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (!argValue(ctx, "--old").empty() || !argValue(ctx, "--new").empty()) return diffMode(ctx);
    const fs::path manifestPath = resolve(ctx, argValue(ctx, "--manifest"), "tests/r6/mgl/versions/manifest.json");
    const fs::path grammarPath = resolve(ctx, argValue(ctx, "--grammar"), "docs/mgl/grammar/mgl-1.grammar.json");
    std::string err;
    const auto manifest = readJson(manifestPath, &err);
    const auto grammar = manifest ? readJson(grammarPath, &err) : std::nullopt;
    if (!manifest || !grammar) {
        std::cout << "mgl-grammar-diff: " << err << "\n";
        return kExitError;
    }
    const std::string mLabel = relPosix(ctx.root, manifestPath), gLabel = relPosix(ctx.root, grammarPath);
    Reporter rep;
    std::vector<std::pair<long long, Json>> records;
    if ((*manifest)["grammar"].isArray())
        for (const auto& r : (*manifest)["grammar"].asArray()) records.emplace_back(r["revision"].asInt(-1), r);
    std::sort(records.begin(), records.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    std::map<long long, Json> snapshots;
    const fs::path base = manifestPath.parent_path();
    for (const auto& [rev, r] : records) {
        const fs::path sp = base / pathFromUtf8(r["snapshot"].asString());
        const auto bytes = readText(sp);
        const auto snap = bytes ? readJson(sp, &err) : std::nullopt;
        if (!snap) {
            rep.defect(mLabel, 1, "grammar revision " + std::to_string(rev) + ": frozen copy " + r["snapshot"].asString() +
                                      " cannot be read");
            continue;
        }
        if (mg::sha256Hex(*bytes) != r["snapshot_sha256"].asString())
            rep.defect(mLabel, 1, "grammar revision " + std::to_string(rev) + ": frozen copy SHA-256 differs from its record");
        if ((*snap)["revision"].asInt(-1) != rev)
            rep.defect(mLabel, 1, "grammar revision " + std::to_string(rev) + ": frozen copy says revision " +
                                      std::to_string((*snap)["revision"].asInt(-1)));
        if (!snapshots.empty()) {
            const auto& [prevRev, prev] = *snapshots.rbegin();
            const auto cs = classify(prev, *snap);
            const std::string cls = overall(cs);
            const std::string recorded = r["classification"].asString();
            if (cls != recorded && !(cls == "editorial" && recorded == "additive"))
                rep.defect(mLabel, 1, "grammar revision " + std::to_string(rev) + ": recorded classification " + recorded +
                                          " but the change from revision " + std::to_string(prevRev) + " is " + cls);
            if (cls == "breaking" && prev["language"] == (*snap)["language"])
                rep.defect(mLabel, 1, "grammar revision " + std::to_string(rev) +
                                          ": a breaking change keeps the language major version " + prev["language"].asString() +
                                          " (needs a new major and a migration step)");
        } else if (r["classification"].asString() != "initial") {
            rep.defect(mLabel, 1, "grammar revision " + std::to_string(rev) + ": the first record must be 'initial'");
        }
        snapshots[rev] = *snap;
    }
    const long long current = (*grammar)["revision"].asInt(-1);
    std::size_t editorial = 0, structural = 0;
    const auto it = snapshots.find(current);
    if (!records.empty() && current < records.back().first)
        rep.defect(gLabel, 1, "grammar revision " + std::to_string(current) + " is older than the newest record " +
                                  std::to_string(records.back().first));
    if (it == snapshots.end()) {
        rep.defect(gLabel, 1, "grammar revision " + std::to_string(current) +
                                  " has no frozen copy: freeze it under tests/r6/mgl/versions/grammar/ and record its "
                                  "classification in the manifest");
    } else {
        for (const auto& c : classify(it->second, *grammar)) {
            if (c.cls == "editorial") {
                ++editorial;
                continue;
            }
            ++structural;
            rep.defect(gLabel, 1, "changed without a revision bump: " + c.cls + " " + c.where + ": " + c.what);
        }
    }
    if (rep.count() == 0)
        std::cout << "mgl grammar diff: OK revisions=" << records.size() << " structural=" << structural
                  << " editorial=" << editorial << "\n";
    else
        std::cout << "mgl grammar diff: FAIL\n";
    return rep.finish();
}

// ---- self-test (planted grammars; nothing planted is committed) ----

const char* kBase = R"({"grammar": "t", "language": "MGL 1", "revision": 1, "keywords": ["A", "B"], "punctuation": ["{", "}"],
"start": ["doc"], "terminals": [{"name": "Integer", "pattern": "[0-9]+", "examples": ["1"]}],
"productions": [
 {"name": "doc", "kind": "start", "rhs": "\"A\" , Integer , [ \"B\" ]", "note": "a doc", "limits": {}},
 {"name": "mode", "kind": "value", "rhs": "'SNAP' | 'TRANSPOSE'", "note": "modes", "limits": {}}]})";

Json base() { return Json::parse(kBase).value(); }

Json& production(Json& g, const std::string& name) {
    for (auto& p : g["productions"].mutArray())
        if (p["name"].asString() == name) return p;
    return g;
}

bool has(const std::vector<Change>& cs, const std::string& cls, const std::string& needle) {
    return std::any_of(cs.begin(), cs.end(), [&](const Change& c) {
        return c.cls == cls && (c.where + ": " + c.what).find(needle) != std::string::npos;
    });
}

Outcome runTree(const Json& current, const std::vector<std::pair<Json, std::string>>& records) {
    TempTree t("mgl_grammar_diff");
    Json recs = Json::array();
    for (const auto& [g, cls] : records) {
        const std::string rev = std::to_string(g["revision"].asInt());
        const std::string text = g.dump(2) + "\n";
        t.write("tests/r6/mgl/versions/grammar/r" + rev + ".json", text);
        Json r = Json::object();
        r["revision"] = g["revision"].asInt();
        r["snapshot"] = "grammar/r" + rev + ".json";
        r["snapshot_sha256"] = mg::sha256Hex(text);
        r["classification"] = cls;
        r["language"] = g["language"].asString();
        recs.push(r);
    }
    Json m = Json::object();
    m["grammar"] = recs;
    t.write("tests/r6/mgl/versions/manifest.json", m.dump(2) + "\n");
    t.write("docs/mgl/grammar/mgl-1.grammar.json", current.dump(2) + "\n");
    Context k;
    k.root = t.root();
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    {
        Json g = base();
        production(g, "mode")["rhs"] = "'SNAP'";
        const auto cs = classify(base(), g);
        c.expect("removed-enum-value-breaking", overall(cs) == "breaking" && has(cs, "breaking", "enumerated value 'TRANSPOSE' removed"),
                 "removing an enumerated value is breaking");
    }
    {
        Json g = base();
        Json p = Json::object();
        p["name"] = "extra";
        p["kind"] = "value";
        p["rhs"] = "Integer";
        g["productions"].push(p);
        const auto cs = classify(base(), g);
        c.expect("added-production-additive", overall(cs) == "additive" && has(cs, "additive", "production extra: added"),
                 "adding a production is additive");
    }
    {
        Json g = base();
        production(g, "mode")["rhs"] = "'SNAP' | 'TRANSPOSE' | 'HOLD'";
        c.expect("added-enum-value-additive", overall(classify(base(), g)) == "additive", "adding an enumerated value is additive");
    }
    {
        Json g = base();
        production(g, "doc")["rhs"] = "\"A\" , Integer , [ \"B\" ] , { \"{\" }";
        const auto cs = classify(base(), g);
        c.expect("optional-extension-additive", overall(cs) == "additive" && has(cs, "additive", "extended"),
                 "an alternative extended by a repeated group is additive");
    }
    {
        Json g = base();
        production(g, "doc")["rhs"] = "\"A\" , Integer";
        c.expect("dropped-optional-breaking", overall(classify(base(), g)) == "breaking", "dropping an optional part is breaking");
    }
    {
        Json g = base();
        g["keywords"].push(Json("C"));
        c.expect("added-keyword-breaking", has(classify(base(), g), "breaking", "'C' added"), "a new keyword reserves a word");
    }
    {
        Json g = base();
        production(g, "doc")["limits"]["A"] = "once_per_document";
        c.expect("added-limit-breaking", overall(classify(base(), g)) == "breaking", "a new limit can refuse valid documents");
    }
    {
        Json g = base();
        production(g, "mode")["note"] = "the follow modes";
        g["terminals"].mutArray()[0]["examples"] = Json(JsonArray{Json("2")});
        c.expect("note-change-editorial", overall(classify(base(), g)) == "editorial", "notes and examples are editorial");
    }
    {
        const auto o = runTree(base(), {{base(), "initial"}});
        c.expect("clean-tree-passes", o.exit == kExitOk && o.contains("mgl grammar diff: OK revisions=1 structural=0"),
                 "an unchanged grammar passes");
    }
    {
        Json g = base();
        production(g, "mode")["note"] = "changed";
        const auto o = runTree(g, {{base(), "initial"}});
        c.expect("editorial-without-bump-passes", o.exit == kExitOk && o.contains("editorial=1"), "editorial changes need no bump");
    }
    {
        Json g = base();
        production(g, "mode")["rhs"] = "'SNAP'";
        const auto o = runTree(g, {{base(), "initial"}});
        c.expect("change-without-bump-fails", o.exit == kExitDefects && o.contains("changed without a revision bump: breaking"),
                 "a structural change without a bump fails");
    }
    {
        Json g = base();
        g["revision"] = 2;
        const auto o = runTree(g, {{base(), "initial"}});
        c.expect("missing-frozen-copy-fails", o.exit == kExitDefects && o.contains("grammar revision 2 has no frozen copy"),
                 "a bumped revision needs a frozen copy");
    }
    {
        Json g = base();
        g["revision"] = 2;
        production(g, "mode")["rhs"] = "'SNAP'";
        const auto o = runTree(g, {{base(), "initial"}, {g, "additive"}});
        c.expect("wrong-classification-fails",
                 o.exit == kExitDefects && o.contains("recorded classification additive but the change from revision 1 is breaking"),
                 "a recorded classification must match");
        c.expect("breaking-same-major-fails", o.contains("keeps the language major version"),
                 "a breaking change needs a new major");
    }
    {
        Json g = base();
        g["revision"] = 2;
        Json p = Json::object();
        p["name"] = "extra";
        p["kind"] = "value";
        p["rhs"] = "Integer";
        g["productions"].push(p);
        const auto o = runTree(g, {{base(), "initial"}, {g, "additive"}});
        c.expect("recorded-additive-bump-passes", o.exit == kExitOk && o.contains("revisions=2"), "a recorded additive bump passes");
    }
}

}  // namespace

MG_REPO_CHECK(mgl_grammar_diff, "mgl-grammar-diff", "MG-727: MGL grammar changes classified; revision bump enforced", run,
              selfTest);

}  // namespace mg::repo_check
