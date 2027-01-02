// MG-971 (Round 7 HB): governance.r6_release_{complete,verify,reuse}, converted from tests/r6/release/test_release.py.
// `mg_evidence release assemble|check` (and the setup steps `run-all`, `claims holm|table`, `tables render`) run as
// subprocesses on a planted pipeline root (tests/r6/hb): E81 and E82 (census, run on the slot binaries recorded as the
// planted evidence build, results committed as of record) and E86 (paid cost class, so not_run); never of record.
// Expected values: hand-written constants only. Assertion ids:
// specs/971-mg-971-convert-orchestrator-journal-release/evidence/map-test_release.md.
//   mg_core_tests r6_release <complete|verify|reuse> --mg-evidence EXE --midigenesis EXE --studio-core EXE
//                 --python EXE --source DIR
#include "files.h"
#include "hb_evidence.h"
#include "hb_pipeline_root.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <cctype>
#include <functional>
#include <set>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using hb::Bins;
using hb::EvidenceRun;
using hb::PipelineRoot;

const char* const kResults = "docs/lab/engineering/rounds/round6/results";
const char* const kRelease = "docs/lab/engineering/rounds/round6/evidence-release";
const char* const kInventory =
    "# Inventory\n\n### C01 - Planted claim\n\n| Reason | (a) | (b) | (c) | (d) | (e) Type | (f) |\n"
    "|---|---|---|---|---|---|---|\n| R1 | says | does | gap | open | both | - |\n";
const char* const kSpec = R"({
  "schema": "midigenesis.r6.table_spec.v1",
  "id": "results-summary",
  "title": "Planted summary",
  "entries": "all",
  "columns": [
    {
      "heading": "Entry",
      "field": "id"
    },
    {
      "heading": "Outcome",
      "field": "outcome"
    },
    {
      "heading": "n",
      "field": "n"
    },
    {
      "heading": "Estimate",
      "field": "estimate",
      "places": 3
    }
  ],
  "numbers": [
    "estimate"
  ]
})";

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
bool pathExists(const fs::path& p) {
    std::error_code ec;
    return fs::exists(p, ec);
}

mgh::JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(hb::readText(p));
    } catch (const std::exception&) {
        return mgh::JsonValue();
    }
}

void editJson(const fs::path& p, const std::function<void(mgh::JsonValue&)>& change) {
    auto doc = readJson(p);
    change(doc);
    mgh::writeBytes(p, hb::pyDumps(doc) + "\n");
}

mgh::JsonValue jbool(bool b) {
    mgh::JsonValue v;
    v.kind = mgh::JsonValue::Kind::Bool;
    v.boolean = b;
    return v;
}

bool isNull(const mgh::JsonValue* v) { return !v || v->kind == mgh::JsonValue::Kind::Null; }
bool isFalse(const mgh::JsonValue* v) { return v && v->kind == mgh::JsonValue::Kind::Bool && !v->boolean; }
bool isTrue(const mgh::JsonValue* v) { return v && v->kind == mgh::JsonValue::Kind::Bool && v->boolean; }
std::string at(const mgh::JsonValue& v, const std::string& a, const std::string& b) {
    const auto* x = v.find(a);
    return x ? hb::text(x->find(b)) : "";
}

std::vector<std::string> codes(const EvidenceRun& r) {
    std::vector<std::string> v;
    if (const auto* d = r.doc.find("defects"))
        for (const auto& x : d->items) v.push_back(hb::text(x.find("code")));
    return v;
}
bool hasCode(const EvidenceRun& r, const std::string& code) {
    const auto v = codes(r);
    return std::find(v.begin(), v.end(), code) != v.end();
}
bool defect(const EvidenceRun& r, const std::string& code, const std::string& inDetail) {
    if (const auto* d = r.doc.find("defects"))
        for (const auto& x : d->items)
            if (hb::text(x.find("code")) == code && contains(hb::text(x.find("detail")), inDetail)) return true;
    return false;
}
std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ",") + x;
    return "[" + s + "]";
}

class Release {
public:
    Release(mgh::Report& rep, const Bins& bins, const std::string& id0)
        : rep_(rep), bins_(bins), id0_(id0), p_(bins, {"E81", "E82", "E86"}, {}, options()) {}

    static hb::PlantOptions options() {
        hb::PlantOptions o;
        o.evidenceBuild = true;
        return o;
    }
    bool ok() {
        if (!rep_.check(p_.ok(), id0_, "planted root: " + p_.error())) return false;
        std::error_code ec;
        return rep_.check(!fs::equivalent(p_.root(), bins_.source, ec), "RLX-002", "the planted root is the repository checkout");
    }
    PipelineRoot& p() { return p_; }
    fs::path rel() const { return p_.root() / kRelease; }
    fs::path run() const { return p_.tmp() / "clean" / "run"; }

    // test_reproduce.committed_root: run once, commit the results and the renders as of record; then a planted
    // manuscript with the results-summary fragment for the drift check.
    void planted() {
        const auto r = p_.run({"run-all", "--bin-root", p_.binRoot().string(), "--out", run().string()});
        rep_.check(r.code() == 0 && r.str("outcome") == "complete", id0_, "clean run: " + r.brief());
        std::error_code ec;
        for (auto it = fs::directory_iterator(run(), ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
            const std::string name = it->path().filename().string();
            if (!it->is_directory() || name.rfind("E-", 0) != 0) continue;
            for (const char* f : {"result.json", "manifest.json", "result.md"})
                mgh::writeBytes(p_.root() / kResults / name / f, hb::readText(it->path() / f));
        }
        mgh::writeBytes(rel() / "table-specs" / "results-summary.json", kSpec);
        mgh::writeBytes(p_.root() / "docs/lab/round6/inventory.md", kInventory);
        for (const auto& args : std::vector<std::vector<std::string>>{
                 {"claims", "holm"}, {"claims", "table"}, {"tables", "render"}}) {
            const auto x = p_.run(args);
            rep_.check(x.code() == 0, id0_, args[0] + " " + args[1] + ": " + x.brief());
        }
        p_.commit();
        const std::string frag = hb::readText(rel() / "tables" / "results-summary.md");
        mgh::writeBytes(p_.root() / "docs/lab/paper/manuscript.md", "# Planted manuscript\n\n## Results\n\n" + frag);
        p_.commit();
    }

    EvidenceRun release(std::vector<std::string> args) const {
        args.insert(args.begin(), "release");
        for (const auto& s : {std::string("--python"), bins_.python.string(), std::string("--runner"),
                              (bins_.source / "scripts" / "experiments" / "run_experiment.py").string()})
            args.push_back(s);
        return p_.run(args);
    }
    EvidenceRun assemble(std::vector<std::string> args) const {
        args.insert(args.begin(), "assemble");
        return release(args);
    }
    EvidenceRun check(std::vector<std::string> extra = {}) const {
        std::vector<std::string> args = {"check", "--bundle", (run() / "bundle.zip").string()};
        args.insert(args.end(), extra.begin(), extra.end());
        return release(args);
    }
    mgh::JsonValue manifest(const fs::path& folder = {}) const {
        return readJson((folder.empty() ? rel() : folder) / "release-manifest.json");
    }

private:
    mgh::Report& rep_;
    const Bins& bins_;
    std::string id0_;
    PipelineRoot p_;
};

std::map<std::string, const mgh::JsonValue*> rowsById(const mgh::JsonValue& m) {
    std::map<std::string, const mgh::JsonValue*> rows;
    if (const auto* e = m.find("entries"))
        for (const auto& x : e->items) rows[hb::text(x.find("id"))] = &x;
    return rows;
}
std::string row(const std::map<std::string, const mgh::JsonValue*>& rows, const std::string& id) {
    const auto it = rows.find(id);
    return it == rows.end() ? std::string("(missing)") : mgh::canonical(*it->second);
}
std::string field(const std::map<std::string, const mgh::JsonValue*>& rows, const std::string& id, const std::string& f) {
    const auto it = rows.find(id);
    return it == rows.end() ? std::string() : hb::text(it->second->find(f));
}

// ---- complete (24 sites) ----------------------------------------------------------------------------------------

void complete(mgh::Report& rep, const Bins& bins) {
    Release x(rep, bins, "RLC-000");
    if (!x.ok()) return;
    auto& p = x.p();
    x.planted();
    const auto paper = hb::digest(p.root() / "docs/lab/paper");
    const auto r = x.assemble({"--run", x.run().string()});
    rep.check(r.code() == 0 && (r.str("outcome") == "assembled" || r.str("outcome") == "assembled_with_findings"),
              "RLC-001", "assemble: " + r.brief());
    const auto m = x.manifest();
    std::vector<std::string> ids, reg;
    if (const auto* e = m.find("entries"))
        for (const auto& y : e->items) ids.push_back(hb::text(y.find("id")));
    const auto registry = p.registry();
    if (const auto* e = registry.find("entries"))
        for (const auto& y : e->items) reg.push_back(hb::text(y.find("id")));
    rep.check(!ids.empty() && ids == reg, "RLC-002", "SC-001 every registered entry once, registry order: " + joined(ids) +
                                                         " vs " + joined(reg));
    const std::set<std::string> keys = {"id", "weight", "family", "p_raw", "adjusted_p", "round_adjusted_p",
                                        "outcome", "result", "reason"};
    bool shape = m.find("entries") != nullptr;
    if (shape)
        for (const auto& y : m.find("entries")->items) {
            std::set<std::string> got;
            for (const auto& kv : y.members) got.insert(kv.first);
            shape = shape && got == keys;
        }
    rep.check(shape, "RLC-003", "FR-002 row fields differ from the nine named fields");
    const auto rows = rowsById(m);
    const std::string o81 = field(rows, "E81", "outcome");
    rep.check((o81 == "support" || o81 == "null" || o81 == "contrary" || o81 == "not_estimable") &&
                  field(rows, "E81", "result") == "re-run",
              "RLC-004", "E81 row " + row(rows, "E81"));
    rep.check(field(rows, "E86", "result") == "not_run" && contains(field(rows, "E86", "reason"), "paid") &&
                  rows.count("E86") && isNull(rows.at("E86")->find("outcome")),
              "RLC-005", "a cost-class entry is listed with its not_run reason: " + row(rows, "E86"));
    // RLC-006 (equivalent): every row's adjusted_p and round_adjusted_p are the assembled family table's values
    // (null where the entry is in no family); the old file called evidence.release_rows in process.
    const auto ft = readJson(x.rel() / "family-table.json");
    std::map<std::string, std::string> fam, lvl;
    if (const auto* fs_ = ft.find("families"))
        for (const auto& f : fs_->items)
            if (const auto* ms = f.find("members"))
                for (const auto& y : ms->items) fam[hb::text(y.find("id"))] = hb::text(y.find("adjusted_p"));
    if (const auto* rl = ft.find("round_level"))
        if (const auto* ms = rl->find("members"))
            for (const auto& y : ms->items) lvl[hb::text(y.find("id"))] = hb::text(y.find("adjusted_p"));
    bool copied = ft.kind == mgh::JsonValue::Kind::Object && !rows.empty();
    for (const auto& [id, y] : rows)
        copied = copied && hb::text(y->find("adjusted_p")) == (fam.count(id) ? fam[id] : "") &&
                 hb::text(y->find("round_adjusted_p")) == (lvl.count(id) ? lvl[id] : "");
    rep.check(copied, "RLC-006", "FR-003/D5 family and round-level adjusted p not copied from family-table.json");
    const auto* holm = m.find("holm");
    rep.check(holm && holm->find("families") && holm->find("families")->items.empty() &&
                  at(*holm, "round_level", "m") == "0",
              "RLC-007", "census-only root: no family, round level m 0: " + (holm ? mgh::canonical(*holm) : ""));
    for (const char* k : {"evidence", "run", "bundle", "selfcheck", "reproduce", "e26", "drift", "citations", "outputs"})
        rep.check(m.find(k) != nullptr, "RLC-008", std::string("FR-002 manifest field ") + k);
    rep.check(!at(m, "bundle", "content_root").empty() && !at(m, "bundle", "environment_root").empty() &&
                  at(m, "bundle", "verify") == "verified",
              "RLC-009", "bundle roots: " + hb::text(m.find("bundle")));
    rep.check(isFalse(m.find("of_record")), "RLC-010", "FR-011 an assembly from --run is not of record");
    rep.check(at(m, "reproduce", "outcome") == "not_run" && at(m, "e26", "outcome") == "not_run", "RLC-011",
              "reproduce and E26 recorded: " + at(m, "reproduce", "outcome") + " " + at(m, "e26", "outcome"));
    rep.check(at(m, "drift", "outcome") == "clean", "RLC-012", "drift on the planted manuscript: " + at(m, "drift", "outcome"));
    rep.check(at(m, "citations", "outcome") == "not_run", "RLC-013",
              "citations without inputs recorded as not_run: " + at(m, "citations", "outcome"));
    std::vector<std::string> names;
    if (const auto* s = m.find("steps"))
        for (const auto& y : s->items) names.push_back(hb::text(y.find("name")));
    const std::vector<std::string> want = {"verify", "claims holm", "claims table", "tables", "lineage",
                                           "cli-reference", "drift-check", "citations"};
    rep.check(names == want, "RLC-014", "FR-001 step order: " + joined(names));
    const std::string rd = hb::readText(x.rel() / "README.md");
    const std::string root = at(m, "bundle", "content_root");
    rep.check(contains(rd, "(claim-table.md)") && contains(rd, "evidence.py reproduce --build-dir") &&
                  contains(rd, "(cli.md)") && !root.empty() && contains(rd, root) && contains(rd, "Of record: no"),
              "RLC-015", "FR-006 README links and names");
    bool lineage = false, claim = false;
    if (const auto* o = m.find("outputs"))
        for (const auto& kv : o->members) {
            lineage = lineage || kv.first.rfind("lineage/", 0) == 0;
            claim = claim || kv.first == "claim-table.md";
        }
    rep.check(lineage && claim, "RLC-016", "outputs hashed: lineage/ and claim-table.md expected");
    rep.check(hb::digest(p.root() / "docs/lab/paper") == paper, "RLC-017", "SC-004 docs/lab/paper/ changed");
    auto c = x.check();
    rep.check(c.code() == 0 && c.str("outcome") == "verified", "RLC-018", "intact release verifies: " + joined(codes(c)) +
                                                                              " " + hb::tail(c.r.err, 300));
    editJson(x.rel() / "release-manifest.json", [](mgh::JsonValue& d) {
        auto& e = d.members["entries"].items;
        if (!e.empty()) e.erase(e.begin());
    });
    c = x.check();
    rep.check(c.code() == 5 && c.str("outcome") == "defects" && defect(c, "incomplete", "E81"), "RLC-019",
              "US1/AC3 a missing entry is named: " + joined(codes(c)));
    auto nb = x.assemble({"--run", (p.tmp() / "no-bundle").string()});
    rep.check(nb.code() == 3, "RLC-020", "missing run folder: " + nb.brief());
    mgh::writeBytes(p.tmp() / "empty-run" / "summary.json", R"({"outcome": "run_failed", "entries": []})");
    nb = x.assemble({"--run", (p.tmp() / "empty-run").string(), "--out", (p.tmp() / "rel-x").string()});
    rep.check(nb.code() == 0 && nb.str("outcome") == "run_failed" && !pathExists(p.tmp() / "rel-x" / "release-manifest.json"),
              "RLC-021", "run without a bundle: " + nb.brief());
    const auto two = x.assemble({"--run", x.run().string(), "--dev-bin", p.tmp().string()});
    rep.check(two.code() == 2, "RLC-022", "two run sources: " + two.brief());
    rep.check(x.check({"--release", (p.tmp() / "nothing").string()}).code() == 3, "RLC-023", "no manifest: exit 3 expected");
    // RLC-024 (equivalent): no network API in the migrated release command's sources (the old file walked
    // evidence.py's imports for socket, urllib, http, requests, asyncio, ssl).
    const fs::path src = bins.source / "tools" / "evidence";
    std::vector<std::string> hits;
    std::size_t scanned = 0;
    std::error_code ec;
    for (auto it = fs::directory_iterator(src, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
        const auto ext = it->path().extension().string();
        if (ext != ".cpp" && ext != ".h") continue;
        ++scanned;
        std::string t = hb::readText(it->path());
        std::transform(t.begin(), t.end(), t.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        for (const char* n : {"winsock", "ws2tcpip", "sys/socket.h", "netdb.h", "arpa/inet.h", "winhttp", "wininet",
                              "curl/", "qnetwork", "openssl/"})
            if (contains(t, n)) hits.push_back(it->path().filename().string() + ":" + n);
    }
    rep.check(scanned > 0 && hits.empty(), "RLC-024", "FR-010 network API in the release sources (" +
                                                          std::to_string(scanned) + " scanned): " + joined(hits));
}

// ---- verify (10 sites) ------------------------------------------------------------------------------------------

void verify(mgh::Report& rep, const Bins& bins) {
    Release x(rep, bins, "RLV-000");
    if (!x.ok()) return;
    x.planted();
    const auto r = x.assemble({"--run", x.run().string()});
    rep.check(r.code() == 0, "RLV-001", "assemble: " + r.brief());
    const fs::path rel = x.rel();
    std::map<std::string, std::string> saved;
    for (const char* n : {"release-manifest.json", "claim-table.json", "family-table.json"}) saved[n] = hb::readText(rel / n);
    const fs::path z = x.run() / "bundle.zip";
    const std::string zb = hb::readText(z);
    auto c = x.check();
    rep.check(c.code() == 0 && c.str("outcome") == "verified", "RLV-002", "US2/AC1 intact: " + joined(codes(c)));
    if (zb.size() > 101) {
        std::string flipped = zb;
        flipped[100] = static_cast<char>(flipped[100] ^ 1);
        mgh::writeBytes(z, flipped);
    }
    c = x.check();
    rep.check(c.code() == 5 && hasCode(c, "hash_mismatch"), "RLV-003", "US2/AC2 changed bundle byte: " + joined(codes(c)));
    mgh::writeBytes(z, zb);
    editJson(rel / "release-manifest.json",
             [](mgh::JsonValue& d) { d.members["bundle"].members["content_root"] = hb::jstring(std::string(64, '0')); });
    c = x.check();
    rep.check(c.code() == 5 && defect(c, "hash_mismatch", "content_root"), "RLV-004", "manifest root differs: " + joined(codes(c)));
    mgh::writeBytes(rel / "release-manifest.json", saved["release-manifest.json"]);
    editJson(rel / "release-manifest.json",
             [](mgh::JsonValue& d) { d.members["selfcheck"].members["outcome"] = hb::jstring("selfcheck_failed"); });
    c = x.check();
    rep.check(c.code() == 5 && hasCode(c, "selfcheck_failed"), "RLV-005", "failed self-check: " + joined(codes(c)));
    mgh::writeBytes(rel / "release-manifest.json", saved["release-manifest.json"]);
    editJson(rel / "claim-table.json", [](mgh::JsonValue& d) {
        for (auto& y : d.members["reasons"].items)
            if (hb::text(y.find("id")) == "C01-R1") y.members["after"] = hb::jstring("newly backed");
    });
    c = x.check();
    rep.check(c.code() == 5 && defect(c, "claim_status_mismatch", "C01-R1"), "RLV-006",
              "US2/AC3 a reason newly backed outside the rules: " + joined(codes(c)));
    mgh::writeBytes(rel / "claim-table.json", saved["claim-table.json"]);
    editJson(rel / "family-table.json", [](mgh::JsonValue& d) {  // a family no recomputation gives
        auto mbr = hb::jobject();
        mbr.members["id"] = hb::jstring("E81");
        mbr.members["adjusted_p"] = hb::jnumber("0.01");
        mbr.members["p_raw"] = hb::jnumber("0.01");
        mbr.members["outcome"] = hb::jstring("support");
        mbr.members["run"] = jbool(true);
        mbr.members["rule_holds"] = jbool(false);
        auto f = hb::jobject();
        f.members["family"] = hb::jstring("C01-R1");
        f.members["m"] = hb::jnumber("1");
        f.members["p1_named"].kind = mgh::JsonValue::Kind::Array;
        f.members["members"].kind = mgh::JsonValue::Kind::Array;
        f.members["members"].items.push_back(mbr);
        d.members["families"].kind = mgh::JsonValue::Kind::Array;
        d.members["families"].items.push_back(f);
    });
    c = x.check();
    rep.check(c.code() == 5 && hasCode(c, "holm_mismatch"), "RLV-007", "a stale adjusted p: " + joined(codes(c)));
    mgh::writeBytes(rel / "family-table.json", saved["family-table.json"]);
    editJson(rel / "release-manifest.json", [](mgh::JsonValue& d) {
        d.members["drift"].members["outcome"] = hb::jstring("drift");
        d.members["drift"].members["drifted"] = hb::jnumber("3");
    });
    c = x.check();
    const auto* fd = c.doc.find("findings");
    rep.check(c.str("outcome") == "verified" && fd && at(*fd, "drift", "outcome") == "drift", "RLV-008",
              "US2/AC4 drift is a finding, never a defect: " + joined(codes(c)));
    editJson(rel / "release-manifest.json",
             [](mgh::JsonValue& d) { d.members["reproduce"].members["outcome"] = hb::jstring("differs"); });
    c = x.check();
    rep.check(c.code() == 5 && hasCode(c, "reproduce_differs"), "RLV-009", "reproduce differs: " + joined(codes(c)));
    mgh::writeBytes(rel / "release-manifest.json", saved["release-manifest.json"]);
    mgh::writeBytes(rel / "tables" / "results-summary.md", "changed\n");
    c = x.check();
    rep.check(c.code() == 5 && defect(c, "hash_mismatch", "results-summary.md"), "RLV-010", "a changed output is named: " + joined(codes(c)));
}

// ---- reuse (7 sites) --------------------------------------------------------------------------------------------

void reuse(mgh::Report& rep, const Bins& bins) {
    Release x(rep, bins, "RLU-000");
    if (!x.ok()) return;
    auto& p = x.p();
    x.planted();
    const fs::path res = p.root() / kResults;
    // E81: binary sha256 differs only -> reused; E82 gets one key field changed per round -> re-run naming it.
    editJson(res / "E-81" / "manifest.json", [](mgh::JsonValue& d) {
        auto* cfgs = d.find("configurations");
        if (!cfgs) return;
        for (auto& [n, cfg] : d.members["configurations"].members) {
            if (!cfg.find("clis")) continue;
            for (auto& [cli, c] : cfg.members["clis"].members) c.members["binary_sha256_informational"] = hb::jstring(std::string(64, 'f'));
        }
    });
    p.commit();
    const std::string saved = hb::readText(res / "E-82" / "manifest.json");
    const std::vector<std::pair<std::string, std::string>> keys = {
        {"evidence_source_commit", std::string(40, '0')},
        {"driving_commit", std::string(40, '1')},
        {"scripts_r6_sha256", std::string(64, '2')},
        {"runner_version", "0.0.0-planted"}};
    const std::string rootGeneric = p.root().generic_string(), rootNative = p.root().string();
    std::string rootEscaped;
    for (char ch : rootNative) rootEscaped += ch == '\\' ? std::string("\\\\") : std::string(1, ch);
    for (std::size_t n = 0; n < keys.size(); ++n) {
        const auto& [fieldName, value] = keys[n];
        mgh::writeBytes(res / "E-82" / "manifest.json", saved);
        editJson(res / "E-82" / "manifest.json", [&](mgh::JsonValue& d) { d.members[fieldName] = hb::jstring(value); });
        p.commit();
        const fs::path out = p.tmp() / ("rel-" + std::to_string(n));
        const auto r = x.assemble({"--bin-root", p.binRoot().string(), "--out", out.string()});
        rep.check(r.code() == 0, "RLU-001", fieldName + ": assemble " + r.brief());
        const auto m = x.manifest(out);
        const auto rows = rowsById(m);
        rep.check(field(rows, "E81", "result") == "reused", "RLU-002",
                  "SC-003 binary sha256 alone never forces a re-run: " + row(rows, "E81"));
        rep.check(field(rows, "E82", "result") == "re-run" && contains(field(rows, "E82", "reason"), fieldName), "RLU-003",
                  "US3/AC2 " + fieldName + " differs -> re-run naming it: " + row(rows, "E82"));
        rep.check(isTrue(m.find("of_record")), "RLU-004", "FR-011 an assembly on the recorded evidence build is of record");
        const std::string folder = at(m, "run", "folder");
        bool replaced = !folder.empty() && folder[0] != '<';
        if (replaced) {
            fs::path ran(folder);
            if (ran.is_relative()) ran = p.root() / ran;
            for (const char* f : {"result.json", "manifest.json"})
                replaced = replaced && pathExists(ran / "E-82" / f) &&
                           hb::readText(res / "E-82" / f) == hb::readText(ran / "E-82" / f);
        }
        rep.check(replaced, "RLU-005", "D1 the re-run result of record replaces the committed one before the claims (" +
                                           folder + ")");
        const std::string text = hb::readText(out / "release-manifest.json");
        rep.check(!text.empty() && !contains(text, rootGeneric) && !contains(text, rootNative) && !contains(text, rootEscaped),
                  "RLU-006", "FR-008 a machine path in the manifest");
    }
    mgh::writeBytes(res / "E-82" / "manifest.json", saved);
    editJson(res / "E-81" / "manifest.json", [](mgh::JsonValue& d) {
        d.members["evidence_source_commit"] = hb::jstring(std::string(40, '3'));
        d.members["binary_sha256_informational"] = hb::jstring(std::string(64, 'f'));
    });
    p.commit();
    const fs::path out = p.tmp() / "rel-bin";
    x.assemble({"--bin-root", p.binRoot().string(), "--out", out.string()});
    const auto manifest = x.manifest(out);
    const auto rows = rowsById(manifest);
    rep.check(field(rows, "E81", "result") == "re-run", "RLU-007",
              "US3/AC3 a binary match without a source-commit match is re-run: " + row(rows, "E81"));
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_release, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    mgh::Report rep("r6_release_" + mode);
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.midigenesis.empty() && !bins.studioCore.empty() && !bins.python.empty(),
                   "RLX-001",
                   "usage: r6_release <complete|verify|reuse> --mg-evidence --midigenesis --studio-core --python --source (" +
                       bins.error + ")"))
        return rep.finish();
    try {
        if (mode == "complete") complete(rep, bins);
        else if (mode == "verify") verify(rep, bins);
        else if (mode == "reuse") reuse(rep, bins);
        else rep.check(false, "ARGS", "unknown mode " + mode);
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        rep.check(false, "RLX-003", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
