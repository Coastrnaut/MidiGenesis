// interface-index (CTest governance.interface_index, governance.interface_index_selftest; MG-3694): one generated index
// of the product's public interfaces with their owning MG id, spec path and support state. It joins the existing
// registries, never the programs themselves: the committed studio action audit (MG-694: legacy midigenesis and
// midigenesis_ws commands, IA actions and dialogs, MCP tools), the CLI-GUI parity map (MG-732: studio commands), the
// chart CLI/MCP parity map (MG-3634: review stdio tools and CLI-only routes, captured by
// tests/governance/interface_index/interface_index.cmake into --inputs), the mg.match/1 matcher registry (MG-3676) and
// the quoted "mg.<name>/<n>" schema literals of src/ and include/ (there is no other schema registry). The one
// hand-edited input is tests/governance/interface_index/map.json (owners derivation cannot find, schema families and
// read-only or unsupported entries). Contract: specs/3694-mg-3694-interface-index/contracts/interface-index.md.
//   mg_repo_check interface-index [--root DIR] --inputs DIR [--write] [--self-test]
// Check mode prints INDEX/OWNER/MAP defect lines and one summary line; --write rewrites the index first. Reads files
// only, starts no process, opens no connection; never walks a path whose name contains "holdout".
#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/midi/match.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* kAudit = "tests/resources/generated/reference/cli/studio-action-audit.json";
const char* kParityMap = "tests/cli/studio/parity/parity-map.json";
const char* kIaCatalogue = "resources/ux/ia-catalogue.json";
const char* kMap = "tests/governance/interface_index/map.json";
const char* kLedger = ".autonomy/ledger.json";
const char* kIndex = "tests/resources/generated/reference/interfaces/interface-index.json";
const char* kIndexSchema = "mg.interface.index/1";
const char* kMapSchema = "mg.interface.index.map/1";
constexpr std::size_t kHeadBytes = 400;

struct Inputs {
    Json audit, parityMap, chartParity, map;
    std::string iaFeature;                                     // the IA catalogue's feature field
    std::map<std::string, std::string> ledgerSpec;             // MG id -> spec_path ("" when the row has none)
    std::vector<std::string> specFolders;                      // folder names under specs/
    std::map<std::string, std::vector<std::string>> schemaFiles;  // schema id -> defining files (include/ first)
    std::map<std::string, std::string> fileHeads;              // file -> its first kHeadBytes bytes
    std::map<std::string, std::string> spanOwner;              // code span key -> spec folder of lowest number
    std::vector<std::string> matchers;                         // mg.match/1 modes
};

struct Row {
    std::string kind, program, name, registry, owner, specPath, ownerSource, support = "supported", reason;
    std::string key() const { return kind + " " + (program.empty() ? "" : program + " ") + name; }
};

struct Index {
    std::vector<Row> rows;
    std::vector<std::string> defects;
    Json json;
};

bool hasHoldout(const std::string& s) { return asciiLower(s).find("holdout") != std::string::npos; }

std::string firstMgId(std::string_view text) {
    for (std::size_t p = text.find("MG-"); p != std::string_view::npos; p = text.find("MG-", p + 1)) {
        std::size_t e = p + 3;
        while (e < text.size() && std::isdigit(static_cast<unsigned char>(text[e]))) ++e;
        if (e == p + 3) continue;
        if (e < text.size() && text[e] >= 'a' && text[e] <= 'z' &&
            (e + 1 >= text.size() || !std::isalnum(static_cast<unsigned char>(text[e + 1]))))
            ++e;
        return std::string(text.substr(p, e - p));
    }
    return {};
}

// "NNN-mg-XXX-slug" -> {NNN, "MG-XXX"}; {-1, ""} for other folders.
std::pair<long, std::string> specFolderId(const std::string& folder) {
    std::size_t i = 0;
    while (i < folder.size() && std::isdigit(static_cast<unsigned char>(folder[i]))) ++i;
    if (i == 0 || folder.compare(i, 4, "-mg-") != 0) return {-1, {}};
    std::size_t j = i + 4, k = j;
    while (k < folder.size() && std::isalnum(static_cast<unsigned char>(folder[k]))) ++k;
    if (k == j) return {-1, {}};
    std::string id = folder.substr(j, k - j);
    for (auto& ch : id) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return {std::stol(folder.substr(0, i)), "MG-" + id};
}

// Every single-backtick code span of a Markdown text (spans never cross a line; fenced blocks skipped).
std::vector<std::string> codeSpans(std::string_view text) {
    std::vector<std::string> out;
    bool fence = false;
    for (const auto& line : splitLines(text)) {
        const std::string t = trim(line);
        if (t.rfind("```", 0) == 0) {
            fence = !fence;
            continue;
        }
        if (fence) continue;
        for (std::size_t p = line.find('`'); p != std::string::npos;) {
            if (p + 1 < line.size() && line[p + 1] == '`') {  // `` delimiters: skip the run
                p = line.find('`', line.find_first_not_of('`', p));
                continue;
            }
            const std::size_t e = line.find('`', p + 1);
            if (e == std::string::npos) break;
            out.push_back(trim(line.substr(p + 1, e - p - 1)));
            p = line.find('`', e + 1);
        }
    }
    return out;
}

// Keys of one span: the whole text and its leading word runs (one to six words).
std::vector<std::string> spanKeys(const std::string& span) {
    std::vector<std::string> keys{span};
    std::size_t words = 0;
    for (std::size_t p = span.find(' '); p != std::string::npos && words < 6; p = span.find(' ', p + 1), ++words)
        keys.push_back(span.substr(0, p));
    return keys;
}

void addSpans(Inputs& in, const std::string& folder, std::string_view text) {
    const auto [num, id] = specFolderId(folder);
    if (num < 0) return;
    for (const auto& s : codeSpans(text)) {
        if (s.empty()) continue;
        for (const auto& k : spanKeys(s)) {
            auto it = in.spanOwner.find(k);
            if (it == in.spanOwner.end()) {
                in.spanOwner.emplace(k, folder);
                continue;
            }
            const auto [old, oldId] = specFolderId(it->second);
            if (num < old || (num == old && folder < it->second)) it->second = folder;
        }
    }
}

// Quoted "mg.<a-z0-9_.>/<digits>" literals.
std::vector<std::string> schemaLiterals(std::string_view text) {
    std::vector<std::string> out;
    for (std::size_t p = text.find("\"mg."); p != std::string_view::npos; p = text.find("\"mg.", p + 1)) {
        std::size_t e = p + 4;
        while (e < text.size() && (std::islower(static_cast<unsigned char>(text[e])) ||
                                   std::isdigit(static_cast<unsigned char>(text[e])) || text[e] == '_' || text[e] == '.'))
            ++e;
        if (e == p + 4 || e >= text.size() || text[e] != '/' || text[e - 1] == '.') continue;
        std::size_t d = e + 1;
        while (d < text.size() && std::isdigit(static_cast<unsigned char>(text[d]))) ++d;
        if (d == e + 1 || d >= text.size() || text[d] != '"') continue;
        out.push_back(std::string(text.substr(p + 1, d - p - 1)));
    }
    return out;
}

void addSource(Inputs& in, const std::string& rel, std::string_view text) {
    in.fileHeads[rel] = std::string(text.substr(0, std::min(text.size(), kHeadBytes)));
    for (const auto& s : schemaLiterals(text)) {
        auto& files = in.schemaFiles[s];
        if (std::find(files.begin(), files.end(), rel) == files.end()) files.push_back(rel);
    }
}

void sortSchemaFiles(Inputs& in) {
    for (auto& [id, files] : in.schemaFiles)
        std::sort(files.begin(), files.end(), [](const std::string& a, const std::string& b) {
            const bool ia = a.rfind("include/", 0) == 0, ib = b.rfind("include/", 0) == 0;
            return ia != ib ? ia : a < b;
        });
}

std::vector<std::string> registryMatchers() {
    std::vector<std::string> out;
    for (int i = 0; i < 64; ++i) {
        const std::string n = midi::modeName(static_cast<midi::MatchMode>(i));
        if (std::find(out.begin(), out.end(), n) != out.end()) break;
        auto m = midi::matcherOf(n, 1);
        if (!m.ok() || static_cast<int>(m.value().mode) != i) break;
        out.push_back(n);
    }
    return out;
}

std::string longestFamily(const Json& families, const std::string& id) {
    std::string best, kind = "schema";
    if (families.isObject())
        for (const auto& [prefix, k] : families.asObject())
            if (id.rfind(prefix, 0) == 0 && prefix.size() > best.size()) {
                best = prefix;
                kind = k.asString();
            }
    return kind;
}

class Builder {
public:
    explicit Builder(const Inputs& in) : in_(in) {}

    Index build() {
        collect();
        std::sort(rows_.begin(), rows_.end(), [](const Row& a, const Row& b) {
            return std::tie(a.kind, a.program, a.name) < std::tie(b.kind, b.program, b.name);
        });
        std::set<std::string> keys;
        for (const auto& r : rows_)
            if (!keys.insert(r.key()).second) defects_.push_back("INDEX duplicate " + r.key());
        applyMap(keys);
        for (auto& r : rows_) resolve(r);
        Index ix;
        ix.rows = rows_;
        ix.json = toJson();
        std::sort(defects_.begin(), defects_.end());
        ix.defects = defects_;
        return ix;
    }

private:
    const Inputs& in_;
    std::vector<Row> rows_;
    std::vector<std::string> defects_;
    std::map<std::string, std::string> implFile_;  // row key -> implementing file (studio commands)
    std::map<std::string, std::string> regOwner_;  // row key -> owner from its registry record
    std::map<std::string, std::string> mapOwner_;

    void add(Row r, std::string implFile = {}, std::string regOwner = {}) {
        if (!implFile.empty()) implFile_[r.key()] = implFile;
        if (!regOwner.empty()) regOwner_[r.key()] = regOwner;
        rows_.push_back(std::move(r));
    }

    void collect() {
        for (const auto& l : in_.audit["legacy"].asArray())
            add({"cli", l["program"].asString(), l["command"].asString(), "audit"});
        for (const auto& i : in_.audit["ia"].asArray())
            add({"ia", "", i["id"].asString(), "audit"}, {}, in_.iaFeature);
        std::set<std::string> mainTools;
        for (const auto& m : in_.audit["mcp"].asArray()) {
            mainTools.insert(m["tool"].asString());
            add({"mcp", "main", m["tool"].asString(), "audit"});
        }
        if (in_.parityMap["commands"].isObject())
            for (const auto& [name, c] : in_.parityMap["commands"].asObject()) {
                std::string file;
                if (c["cli"].isArray() && c["cli"].size() > 0) file = c["cli"].asArray().front()["file"].asString();
                add({"studio", "", name, "parity-map"}, file);
            }
        std::set<std::string> stdioTools;
        for (const auto& p : in_.chartParity["rows"].asArray()) {
            const std::string tool = p["tool"].asString(), server = p["server"].asString();
            if (p["status"].asString() == "cli-only") {
                Row r{"mcp-route", "", p["cli"].asString(), "chart-parity"};
                r.support = "unsupported";
                r.reason = "no MCP tool: " + p["note"].asString();
                add(r, {}, firstMgId(p["note"].asString()));
            } else if (server == "review-stdio" && !tool.empty() && !mainTools.count(tool) && stdioTools.insert(tool).second) {
                add({"mcp", "review-stdio", tool, "chart-parity"});
            }
        }
        for (const auto& [id, files] : in_.schemaFiles)
            add({longestFamily(in_.map["families"], id), "", id, "source"});
        for (const auto& m : in_.matchers) add({"matcher", "", std::string(midi::kMatchSchema) + " " + m, "matcher"});
    }

    void applyMap(const std::set<std::string>& keys) {
        if (in_.map["owners"].isObject())
            for (const auto& [k, v] : in_.map["owners"].asObject()) {
                if (!keys.count(k)) defects_.push_back("MAP unknown owners " + k);
                mapOwner_[k] = v.asString();
            }
        if (in_.map["support"].isObject())
            for (const auto& [k, v] : in_.map["support"].asObject()) {
                if (!keys.count(k)) {
                    defects_.push_back("MAP unknown support " + k);
                    continue;
                }
                const std::string s = v["support"].asString();
                if (s != "read-only" && s != "unsupported") defects_.push_back("MAP bad support " + k);
                for (auto& r : rows_)
                    if (r.key() == k) {
                        r.support = s;
                        r.reason = v["reason"].asString();
                    }
            }
    }

    std::string specOwner(const std::vector<std::string>& names) const {
        for (const auto& n : names)
            if (auto it = in_.spanOwner.find(n); it != in_.spanOwner.end()) return specFolderId(it->second).second;
        return {};
    }

    std::string headerOwner(const std::string& file) const {
        auto it = in_.fileHeads.find(file);
        return it == in_.fileHeads.end() ? std::string() : firstMgId(it->second);
    }

    void resolve(Row& r) {
        const std::string k = r.key();
        auto set = [&](std::string owner, const char* source) {
            if (owner.empty() || !r.owner.empty()) return;
            r.owner = std::move(owner);
            r.ownerSource = source;
        };
        if (auto it = mapOwner_.find(k); it != mapOwner_.end()) set(it->second, "map");
        if (auto it = regOwner_.find(k); it != regOwner_.end()) set(it->second, "registry");
        const bool schemaLike = r.registry == "source" || r.kind == "matcher";
        if (schemaLike) {
            const std::string id = r.kind == "matcher" ? std::string(midi::kMatchSchema) : r.name;
            if (auto it = in_.schemaFiles.find(id); it != in_.schemaFiles.end())
                for (const auto& f : it->second) set(headerOwner(f), "source-header");
            set(specOwner({id}), "spec");
        } else if (r.kind == "cli") {
            set(specOwner({r.program + " " + r.name}), "spec");
            set(specOwner({r.name}), "spec");
        } else if (r.kind == "studio") {
            set(specOwner({"midigenesis_ws studio " + r.name, "studio " + r.name}), "spec");
            if (auto it = implFile_.find(k); it != implFile_.end()) set(headerOwner(it->second), "source-header");
            set(specOwner({r.name}), "spec");
        } else if (r.kind == "mcp-route") {
            set(specOwner({r.name}), "spec");
            const auto sp = r.name.find(' ');
            if (sp != std::string::npos) set(specOwner({r.name.substr(sp + 1)}), "spec");
        } else {
            set(specOwner({r.name}), "spec");
        }
        if (r.owner.empty()) {
            defects_.push_back("OWNER unresolved " + k);
            return;
        }
        auto it = in_.ledgerSpec.find(r.owner);
        // A split id named in a source header (MG-1079b) that the ledger records under its base id.
        if (it == in_.ledgerSpec.end() && r.ownerSource != "map" && !r.owner.empty() &&
            std::islower(static_cast<unsigned char>(r.owner.back()))) {
            if (auto b = in_.ledgerSpec.find(r.owner.substr(0, r.owner.size() - 1)); b != in_.ledgerSpec.end()) {
                r.owner.pop_back();
                it = b;
            }
        }
        if (it == in_.ledgerSpec.end()) {
            defects_.push_back("OWNER unknown " + k + " (" + r.owner + " is not in the ledger)");
            return;
        }
        r.specPath = it->second;
        if (r.specPath.empty())
            for (const auto& f : in_.specFolders)
                if (specFolderId(f).second == r.owner) {
                    r.specPath = "specs/" + f;
                    break;
                }
        if (r.specPath.empty()) defects_.push_back("OWNER unknown " + k + " (" + r.owner + " has no spec path)");
    }

    Json toJson() const {
        Json rows = Json::array();
        std::map<std::string, std::int64_t> counts;
        for (const auto& r : rows_) {
            ++counts[r.kind];
            JsonObject o{{"kind", Json(r.kind)}, {"name", Json(r.name)}, {"registry", Json(r.registry)},
                         {"owner", Json(r.owner)}, {"spec_path", Json(r.specPath)}, {"owner_source", Json(r.ownerSource)},
                         {"support", Json(r.support)}};
            if (!r.program.empty()) o["program"] = Json(r.program);
            if (!r.reason.empty()) o["reason"] = Json(r.reason);
            rows.push(Json(std::move(o)));
        }
        JsonObject c;
        for (const auto& [k, n] : counts) c[k] = Json(n);
        return Json(JsonObject{{"schema", Json(kIndexSchema)},
                               {"generated_by", Json("mg_repo_check interface-index --write (MG-3694); do not edit")},
                               {"counts", Json(std::move(c))},
                               {"rows", rows}});
    }
};

std::string rowKey(const Json& r) {
    const std::string p = r["program"].asString();
    return r["kind"].asString() + " " + (p.empty() ? "" : p + " ") + r["name"].asString();
}

// Committed index text against the generated index: INDEX missing/extra/changed per row, stale for format only.
std::vector<std::string> compare(const Index& ix, const std::optional<std::string>& committed) {
    std::vector<std::string> out;
    std::map<std::string, Json> want, have;
    for (const auto& r : ix.json["rows"].asArray()) want[rowKey(r)] = r;
    if (committed) {
        auto j = Json::parse(*committed);
        if (j.ok() && j.value()["rows"].isArray())
            for (const auto& r : j.value()["rows"].asArray()) have[rowKey(r)] = r;
    }
    for (const auto& [k, r] : want) {
        auto it = have.find(k);
        if (it == have.end()) out.push_back("INDEX missing " + k);
        else if (!(it->second == r)) out.push_back("INDEX changed " + k);
    }
    for (const auto& [k, r] : have)
        if (!want.count(k)) out.push_back("INDEX extra " + k);
    if (out.empty() && (!committed || *committed != ix.json.dump(2) + "\n")) out.push_back("INDEX stale " + std::string(kIndex));
    return out;
}

std::optional<Inputs> readInputs(const fs::path& root, const fs::path& inputs, std::string& error) {
    Inputs in;
    std::string e;
    auto need = [&](const fs::path& p, Json& into) {
        auto j = readJson(p, &e);
        if (!j) {
            error = utf8(p) + ": " + e;
            return false;
        }
        into = *j;
        return true;
    };
    Json ia, ledger;
    if (!need(root / pathFromUtf8(kAudit), in.audit) || !need(root / pathFromUtf8(kParityMap), in.parityMap) ||
        !need(inputs / "chart-parity.json", in.chartParity) || !need(root / pathFromUtf8(kMap), in.map) ||
        !need(root / pathFromUtf8(kIaCatalogue), ia) || !need(root / pathFromUtf8(kLedger), ledger))
        return std::nullopt;
    if (in.map["schema"].asString() != kMapSchema) {
        error = std::string(kMap) + ": schema is not " + kMapSchema;
        return std::nullopt;
    }
    if (!in.audit["legacy"].isArray() || !in.audit["ia"].isArray() || !in.audit["mcp"].isArray() ||
        !in.chartParity["rows"].isArray() || !ledger["features"].isArray()) {
        error = "an input lacks its rows (audit legacy/ia/mcp, chart-parity rows or ledger features)";
        return std::nullopt;
    }
    in.iaFeature = ia["feature"].asString();
    for (const auto& f : ledger["features"].asArray())
        if (f["id"].isString()) in.ledgerSpec[f["id"].asString()] = f["spec_path"].asString();
    std::error_code ec;
    for (const auto& base : {"src", "include"})
        for (fs::recursive_directory_iterator it(root / base, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string rel = relPosix(root, it->path());
            if (hasHoldout(rel)) {
                if (it->is_directory(ec)) it.disable_recursion_pending();
                continue;
            }
            const std::string ext = pySuffix(rel);
            if (!it->is_regular_file(ec) || (ext != ".cpp" && ext != ".h")) continue;
            if (auto t = readText(it->path())) addSource(in, rel, *t);
        }
    for (fs::directory_iterator it(root / "specs", ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = utf8(it->path().filename());
        if (!it->is_directory(ec) || hasHoldout(name)) continue;
        in.specFolders.push_back(name);
        if (auto t = readText(it->path() / "spec.md")) addSpans(in, name, *t);
    }
    std::sort(in.specFolders.begin(), in.specFolders.end());
    sortSchemaFiles(in);
    in.matchers = registryMatchers();
    return in;
}

std::string summary(const Index& ix, std::size_t defects) {
    std::string s = "interface index: " + std::to_string(ix.rows.size()) + " rows (";
    bool first = true;
    for (const auto& [k, n] : ix.json["counts"].asObject()) {
        s += (first ? "" : " ") + k + "=" + std::to_string(n.asInt());
        first = false;
    }
    return s + "), " + std::to_string(defects) + " defects";
}

int run(const Context& ctx) {
    std::optional<fs::path> inputs;
    bool write = false;
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        if (ctx.args[i] == "--inputs" && i + 1 < ctx.args.size()) inputs = pathFromUtf8(ctx.args[++i]);
        else if (ctx.args[i] == "--write") write = true;
        else {
            std::cout << "interface-index: unknown argument " << ctx.args[i] << "\n";
            return kExitError;
        }
    }
    if (!inputs) {
        std::cout << "interface-index: --inputs DIR is required (see tests/governance/interface_index/interface_index.cmake)\n";
        return kExitError;
    }
    std::string error;
    const auto in = readInputs(ctx.root, *inputs, error);
    if (!in) {
        std::cout << "interface-index: input error: " << error << "\n";
        return kExitError;
    }
    const Index ix = Builder(*in).build();
    const fs::path out = ctx.root / pathFromUtf8(kIndex);
    if (write) {
        std::error_code ec;
        fs::create_directories(out.parent_path(), ec);
        if (!writeText(out, ix.json.dump(2) + "\n")) {
            std::cout << "interface-index: cannot write " << kIndex << "\n";
            return kExitError;
        }
    }
    std::vector<std::string> defects = ix.defects;
    auto committed = readText(out);  // a CRLF checkout compares as LF
    if (committed) committed->erase(std::remove(committed->begin(), committed->end(), '\r'), committed->end());
    for (auto& d : compare(ix, committed)) defects.push_back(std::move(d));
    for (const auto& d : defects) std::cout << d << "\n";
    std::cout << summary(ix, defects.size()) << "\n";
    return defects.empty() ? kExitOk : kExitDefects;
}

bool has(const std::vector<std::string>& v, std::string_view s) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& x) { return x.find(s) != std::string::npos; });
}

Inputs planted() {
    Inputs in;
    in.audit = Json::parse(R"({"legacy":[{"program":"midigenesis","command":"lanes set"},{"program":"midigenesis_ws","command":"info"}],
        "ia":[{"id":"action:actionAbout"}],"mcp":[{"tool":"chart.morph"}]})").value();
    in.parityMap = Json::parse(R"({"commands":{"chart patch":{"cli":[{"file":"src/cli/studio/patch.cpp"}]}}})").value();
    in.chartParity = Json::parse(R"({"rows":[{"cli":"midigenesis chart-morph","tool":"chart.morph","server":"native","status":"parity","note":""},
        {"cli":"midigenesis suggest","tool":"chart.suggest","server":"review-stdio","status":"parity","note":""},
        {"cli":"midigenesis chart-replace","tool":"","server":"cli-only","status":"cli-only","note":"MG-30: no MCP tool yet"}]})").value();
    in.map = Json::parse(R"({"schema":"mg.interface.index.map/1","families":{"mg.edit.trace/":"trace"},
        "owners":{"cli midigenesis_ws info":"MG-20"},
        "support":{"schema mg.memory.event/1":{"support":"read-only","reason":"read for old titles; /2 is written"}}})").value();
    in.iaFeature = "MG-10";
    for (const char* id : {"MG-10", "MG-20", "MG-30", "MG-40", "MG-50", "MG-60"}) in.ledgerSpec[id] = "";
    in.ledgerSpec["MG-40"] = "specs/040-mg-40-lanes";
    in.specFolders = {"040-mg-40-lanes", "050-mg-50-chart", "060-mg-60-patch", "010-mg-10-ia", "020-mg-20-info", "030-mg-30-replace"};
    std::sort(in.specFolders.begin(), in.specFolders.end());
    addSpans(in, "040-mg-40-lanes", "Run `midigenesis lanes set --lane B`.\n```\n`chart.morph` in a fence\n```\n");
    addSpans(in, "050-mg-50-chart", "The tools `chart.morph` and `chart.suggest`.\n");
    addSpans(in, "060-mg-60-patch", "Late mention of `chart.morph`.\n");
    addSource(in, "include/midigenesis/x.h", "// MG-50: x\nconst char* a = \"mg.edit.trace/1\"; const char* b = \"mg.memory.event/1\";\n");
    addSource(in, "src/cli/studio/patch.cpp", "// MG-60: chart patch\n");
    sortSchemaFiles(in);
    in.matchers = {"identity"};
    in.schemaFiles["mg.match/1"] = {"include/midigenesis/x.h"};
    return in;
}

const Row* find(const Index& ix, const std::string& key) {
    for (const auto& r : ix.rows)
        if (r.key() == key) return &r;
    return nullptr;
}

void selfTest(Cases& c, const Context&) {
    const Index ix = Builder(planted()).build();
    const std::string text = ix.json.dump(2) + "\n";
    c.expect("clean", ix.defects.empty() && compare(ix, text).empty(),
             ix.defects.empty() ? "the committed text should compare equal" : ix.defects.front());
    const Row* lanes = find(ix, "cli midigenesis lanes set");
    c.expect("owner-spec", lanes && lanes->owner == "MG-40" && lanes->ownerSource == "spec" && lanes->specPath == "specs/040-mg-40-lanes",
             "a command named in the earliest spec's code span");
    const Row* morph = find(ix, "mcp main chart.morph");
    c.expect("owner-earliest-spec-no-fence", morph && morph->owner == "MG-50", "fenced spans never count; the earliest spec wins");
    const Row* patch = find(ix, "studio chart patch");
    c.expect("owner-impl-header", patch && patch->owner == "MG-60" && patch->ownerSource == "source-header", "the implementing file");
    const Row* trace = find(ix, "trace mg.edit.trace/1");
    c.expect("family-and-header", trace && trace->owner == "MG-50" && trace->ownerSource == "source-header", "families and header");
    c.expect("owner-map", find(ix, "cli midigenesis_ws info") && find(ix, "cli midigenesis_ws info")->ownerSource == "map", "map");
    c.expect("owner-registry", find(ix, "ia action:actionAbout") && find(ix, "ia action:actionAbout")->owner == "MG-10", "IA feature");
    c.expect("review-stdio-tool", find(ix, "mcp review-stdio chart.suggest") != nullptr, "stdio tools not in the main registry");
    const Row* mem = find(ix, "schema mg.memory.event/1");
    c.expect("read-only-listed", mem && mem->support == "read-only" && !mem->reason.empty(), "map support entry");
    const Row* route = find(ix, "mcp-route midigenesis chart-replace");
    c.expect("unsupported-route", route && route->support == "unsupported" && route->owner == "MG-30", "cli-only parity row");
    // planted defects
    {
        Json j = Json::parse(text).value();
        j["rows"].mutArray().erase(j["rows"].mutArray().begin());
        c.expect("missing", has(compare(ix, j.dump(2) + "\n"), "INDEX missing "), "a deleted row");
    }
    {
        Json j = Json::parse(text).value();
        j["rows"].push(Json(JsonObject{{"kind", Json("cli")}, {"program", Json("midigenesis")}, {"name", Json("gone")}}));
        c.expect("extra", has(compare(ix, j.dump(2) + "\n"), "INDEX extra cli midigenesis gone"), "a row naming nothing");
    }
    {
        Json j = Json::parse(text).value();
        j["rows"].mutArray().front()["owner"] = Json("MG-1");
        c.expect("changed", has(compare(ix, j.dump(2) + "\n"), "INDEX changed "), "an edited owner");
    }
    {
        Inputs in = planted();
        in.audit["mcp"].push(Json(JsonObject{{"tool", Json("nobody.knows")}}));
        c.expect("unresolved", has(Builder(in).build().defects, "OWNER unresolved mcp main nobody.knows"), "no owner anywhere");
    }
    {
        Inputs in = planted();
        in.map["owners"]["cli midigenesis vanished"] = Json("MG-10");
        c.expect("map-unknown", has(Builder(in).build().defects, "MAP unknown owners cli midigenesis vanished"), "stale map entry");
    }
    {
        Inputs in = planted();
        in.ledgerSpec.erase("MG-40");
        c.expect("owner-not-in-ledger", has(Builder(in).build().defects, "OWNER unknown cli midigenesis lanes set"), "ledger");
    }
    c.expect("matchers-from-registry", registryMatchers() == std::vector<std::string>{"identity", "edit-2tick", "hook-legacy-ppq8"},
             "the three mg.match/1 modes at version 1");
    c.expect("schema-literals", schemaLiterals("x \"mg.a.b/2\" \"mg.c./1\" \"mg.D/1\" \"mg.e/x\" \"mg.f/10\"") ==
                                    std::vector<std::string>{"mg.a.b/2", "mg.f/10"},
             "quoted lowercase name and digits only");
}

}  // namespace
MG_REPO_CHECK(interface_index, "interface-index",
              "interface index: CLI, studio, MCP, IA, schema, matcher, sidecar, binding and trace interfaces with owner, spec "
              "path and support state (MG-3694)",
              run, selfTest);
}  // namespace mg::repo_check
