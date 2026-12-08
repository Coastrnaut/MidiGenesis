// MG-973 (Round 7 HB): governance.r6_tables_<mode> (render|deterministic|all_outcomes), converted from
// tests/r6/paper/tables/test_tables.py (MG-821): `mg_evidence tables render` on planted roots from
// fixtures/scenario.json (never of record). The re-parser below reads every fragment back (markers, content sha256,
// cells split on unescaped pipes) and compares each cell with an independent rendering of the planted value
// (half-even rounding on the decimal spelling, decimal_text.h, not the product's formatter). `mg_evidence
// claims holm` and `tables render` run as subprocesses. Assertion ids:
// specs/973-mg-973-convert-paper-claims-lineage/evidence/map-test_tables.md.
#include "decimal_text.h"
#include "files.h"
#include "hb_claims_root.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <regex>
#include <set>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;
using K = JsonValue::Kind;

const char* const kSpecs = "docs/lab/engineering/rounds/round6/evidence-release/table-specs";
const char* const kLabel = "re-analysis of units X8 already examined";
const char* const kGolden = "tests/r6/paper/tables/golden/results-summary.md";

std::string two(int n) { return (n < 10 ? "0" : "") + std::to_string(n); }

struct Ctx {
    mgh::Report* rep;
    hb::Bins bins;
    fs::path tmp;
    JsonValue scen;
    std::map<int, const JsonValue*> entries;  // n -> scenario entry
};

// The failure id of a crash: the old main turned every exception (and a failed `claims holm`) into a failure.
void crash(const Ctx& c, const std::string& what) { c.rep->check(false, "TBL-036", "crash: " + what); }

const JsonValue* field(const JsonValue* v, const std::string& k) { return v ? v->find(k) : nullptr; }
bool isNull(const JsonValue* v) { return !v || v->kind == K::Null; }

std::string specColumnsPlaces(const JsonValue& col, int& places) {
    places = col.items.size() > 2 ? std::stoi(col.items[2].text) : -1;
    return col.items.size() > 1 ? col.items[1].text : std::string();
}

std::string writeJson(const JsonValue& v) { return mgh::canonical(v); }

// plant(): the claims root of claims_common.plant plus the scenario's result fields, the table specs and a manuscript.
std::string plant(const Ctx& c, const std::string& name, const std::function<void(const std::string&, JsonValue&)>& mutate,
                  fs::path& root) {
    root = hb::claims::fresh(c.tmp, name);
    std::vector<hb::claims::Spec> specs;
    std::map<int, hb::claims::Result> results;
    for (const auto& [n, e] : c.entries) {
        const std::string fam = hb::text(e->find("family"));
        specs.push_back({n, hb::text(e->find("weight")), fam,
                         fam != "none" ? std::vector<std::string>{fam} : std::vector<std::string>{},
                         fam != "none" ? std::string(hb::claims::kRule) : std::string()});
        if (e->find("outcome")) results[n] = {hb::text(e->find("outcome")), "", ""};
    }
    const std::string err = hb::claims::plant(root, c.bins.source, specs, results);
    if (!err.empty()) return err;
    // {k: e[k] for k in ("primary", "reason") if k in e} or {"primary": {}}, merged over the planted result.
    for (const auto& [n, r] : results) {
        (void)r;
        const JsonValue* e = c.entries.at(n);
        const fs::path p = root / hb::claims::kResults / ("E-" + two(n)) / "result.json";
        JsonValue doc;
        try {
            doc = mgh::parseJson(mgh::readBytes(p));
        } catch (const std::exception& x) {
            return std::string("planted result unreadable: ") + x.what();
        }
        const JsonValue* pr = e->find("primary");
        const JsonValue* reason = e->find("reason");
        if (pr) doc.members["primary"] = *pr;
        if (reason) doc.members["reason"] = *reason;
        if (!pr && !reason) doc.members["primary"] = hb::jobject();
        mgh::writeBytes(p, writeJson(doc));
    }
    for (const auto& [sid, s] : field(&c.scen, "specs")->members) {
        JsonValue doc = hb::jobject();
        doc.members["schema"] = hb::jstring("midigenesis.r6.table_spec.v1");
        doc.members["id"] = hb::jstring(sid);
        doc.members["title"] = *s.find("title");
        doc.members["entries"] = *s.find("entries");
        JsonValue cols;
        cols.kind = K::Array;
        for (const auto& col : s.find("columns")->items) {
            JsonValue cd = hb::jobject();
            cd.members["heading"] = col.items[0];
            cd.members["field"] = col.items[1];
            if (col.items.size() > 2) cd.members["places"] = col.items[2];
            cols.items.push_back(cd);
        }
        doc.members["columns"] = cols;
        doc.members["numbers"] = *s.find("numbers");
        if (mutate) mutate(sid, doc);
        mgh::writeBytes(root / kSpecs / (sid + ".json"), writeJson(doc));
    }
    mgh::writeBytes(root / "docs/lab/paper/paper.md", "# Paper\n\nPlanted manuscript, never written by tables.\n");
    return "";
}

hb::EvidenceRun tables(const Ctx& c, const fs::path& root, const fs::path& out, const fs::path& ftFile) {
    return hb::runEvidence(c.bins, {"tables", "render", "--root", root.string(), "--out", out.string(), "--family-table",
                                    ftFile.string()},
                           {}, {}, 120.0);
}

// render(): claims holm into ftDir, then tables; a failed holm is the old AssertionError (a crash).
hb::EvidenceRun render(const Ctx& c, const fs::path& root, const fs::path& out, const fs::path& ftDir) {
    const auto h = hb::claims::run(c.bins, {"holm", "--root", root.string(), "--out", ftDir.string()});
    if (h.code() != 0) {
        crash(c, "claims holm failed: " + h.r.err);
        return h;
    }
    return tables(c, root, out, ftDir / "family-table.json");
}

// ref_value(): the independent reference of the declared rounding.
std::string refValue(const JsonValue* v, const std::string& f, int places) {
    if (isNull(v)) return "-";
    if (f == "interval") {
        std::string s = "[";
        for (std::size_t i = 0; i < v->items.size(); ++i) s += (i ? ", " : "") + refValue(&v->items[i], "estimate", places);
        return s + "]";
    }
    if (places < 0) {
        std::string words, w;
        const std::string t = v->kind == K::Bool ? (v->boolean ? "True" : "False") : v->text;
        for (char ch : t + " ") {
            if (ch == ' ' || ch == '\n' || ch == '\t' || ch == '\r' || ch == '\f' || ch == '\v') {
                if (!w.empty()) words += (words.empty() ? "" : " ") + w;
                w.clear();
            } else {
                w += ch;
            }
        }
        std::string out;
        for (char ch : words) out += ch == '|' ? std::string("\\|") : std::string(1, ch);
        return out;
    }
    if ((f == "p_raw" || f == "adjusted_p") && std::stod(v->text) < 0.001) return "< 0.001";
    return hb::dec::fixed(v->text, places);
}

struct Fragment {
    bool found = false;
    std::string id, lineage;
    std::vector<std::vector<std::string>> rows;  // rows[0] = {raw header line}, then the cells of each body row
    std::vector<std::string> defects;
};

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out(1);
    for (char ch : s) {
        if (ch == sep) out.emplace_back();
        else out.back() += ch;
    }
    return out;
}

std::string strip(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r\n\f\v");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n\f\v") - a + 1);
}

// parse_fragment(): id, lineage, rows and defects of one fragment file.
Fragment parseFragment(const std::string& text) {
    static const std::regex open(R"(^<!-- r6:table (\S+) sha256=([0-9a-f]{64}) lineage=(\S+) -->$)");
    Fragment fr;
    const auto lines = split(text, '\n');
    std::smatch m;
    if (lines.empty() || !std::regex_match(lines[0], m, open)) {
        fr.defects.push_back("no opening marker");
        return fr;
    }
    fr.found = true;
    fr.id = m[1];
    const std::string digest = m[2];
    fr.lineage = m[3];
    const auto end = std::find(lines.begin(), lines.end(), "<!-- /r6:table " + fr.id + " -->");
    if (end == lines.end()) {
        fr.defects.push_back("no closing marker");
        return fr;
    }
    std::string content;
    std::vector<std::string> table;
    for (auto it = lines.begin() + 1; it != end; ++it) {
        content += (it == lines.begin() + 1 ? "" : "\n") + *it;
        if (it->rfind("|", 0) == 0) table.push_back(*it);
    }
    content += "\n";
    if (mgh::sha256Hex(content) != digest) fr.defects.push_back(fr.id + ": marker sha256 is not the content sha256");
    if (table.empty()) return fr;
    fr.rows.push_back({table[0]});
    for (std::size_t i = 2; i < table.size(); ++i) {
        std::vector<std::string> cells(1);
        const std::string& ln = table[i];
        for (std::size_t k = 0; k < ln.size(); ++k) {
            if (ln[k] == '|' && (k == 0 || ln[k - 1] != '\\')) cells.emplace_back();
            else cells.back() += ln[k];
        }
        std::vector<std::string> row;
        for (std::size_t k = 1; k + 1 < cells.size(); ++k) row.push_back(strip(cells[k]));
        fr.rows.push_back(row);
    }
    return fr;
}

std::vector<std::string> specIds(const Ctx& c, const JsonValue& s) {
    std::vector<std::string> ids;
    const JsonValue* e = s.find("entries");
    if (e->kind == K::String) {
        for (const auto& kv : c.entries) ids.push_back("E" + two(kv.first));
    } else {
        for (const auto& x : e->items) ids.push_back(x.text);
    }
    return ids;
}

using Family = std::map<std::string, JsonValue>;

// expected_rows(): the rows the spec must render, from the scenario and the family table (adjusted p).
std::vector<std::vector<std::string>> expectedRows(const Ctx& c, const std::string& sid, const Family& fam) {
    const JsonValue& s = *field(&c.scen, "specs")->find(sid);
    std::vector<std::vector<std::string>> out;
    for (const auto& eid : specIds(c, s)) {
        const int n = std::stoi(eid.substr(1));
        const JsonValue* e = c.entries.at(n);
        const JsonValue* pr = e->find("primary");
        const std::string weight = hb::text(e->find("weight"));
        const bool sampling = weight == "contrast" || weight == "reanalysis";
        std::map<std::string, JsonValue> val;
        auto put = [&](const std::string& k, const JsonValue* v) { val[k] = v ? *v : JsonValue(); };
        val["id"] = hb::jstring(eid);
        val["title"] = hb::jstring("Planted entry " + std::to_string(n));
        val["weight"] = hb::jstring(weight);
        val["family"] = hb::text(e->find("family")) == "none" ? JsonValue() : *e->find("family");
        val["outcome"] = e->find("outcome") ? *e->find("outcome") : hb::jstring("not_run");
        put("n", field(pr, "n_units"));
        put("estimate", field(pr, "estimate"));
        put("interval", sampling ? field(pr, "interval") : nullptr);
        put("mde", field(pr, "mde"));
        put("p_raw", field(pr, "p_raw"));
        const auto a = fam.find(eid);
        put("adjusted_p", a == fam.end() ? nullptr : &a->second);
        if (e->find("reason")) val["reason"] = *e->find("reason");
        else val["reason"] = e->find("outcome") ? JsonValue() : hb::jstring("not_run");
        val["label"] = weight == "reanalysis" ? hb::jstring(kLabel) : JsonValue();
        std::vector<std::string> row;
        for (const auto& col : s.find("columns")->items) {
            int places = -1;
            const std::string f = specColumnsPlaces(col, places);
            row.push_back(refValue(&val[f], f, places));
        }
        out.push_back(row);
    }
    return out;
}

Family adjusted(const fs::path& ftDir) {
    Family out;
    try {
        const JsonValue ft = mgh::parseJson(mgh::readBytes(ftDir / "family-table.json"));
        for (const auto& f : ft.find("families")->items)
            for (const auto& m : f.find("members")->items) out[hb::text(m.find("id"))] = *m.find("adjusted_p");
    } catch (const std::exception&) {
    }
    return out;
}

std::string showRow(const std::vector<std::string>& r) {
    std::string s = "[";
    for (std::size_t i = 0; i < r.size(); ++i) s += (i ? ", '" : "'") + r[i] + "'";
    return s + "]";
}

// check_fragments(): every defect of the rendered tables against the planted results.
std::vector<std::string> checkFragments(const Ctx& c, const fs::path& out, const Family& fam) {
    std::vector<std::string> defects;
    for (const auto& kv : field(&c.scen, "specs")->members) {
        const std::string& sid = kv.first;
        const fs::path p = out / (sid + ".md");
        std::error_code ec;
        if (!fs::is_regular_file(p, ec)) {
            defects.push_back(sid + ": fragment missing");
            continue;
        }
        const Fragment fr = parseFragment(hb::readText(p));
        defects.insert(defects.end(), fr.defects.begin(), fr.defects.end());
        if (fr.id != sid || fr.lineage != "r6:table/" + sid)
            defects.push_back(sid + ": marker id " + fr.id + " lineage " + fr.lineage);
        const auto want = expectedRows(c, sid, fam);
        const std::vector<std::vector<std::string>> got(fr.rows.empty() ? fr.rows.begin() : fr.rows.begin() + 1, fr.rows.end());
        if (got.size() != want.size())
            defects.push_back(sid + ": " + std::to_string(got.size()) + " rows, want " + std::to_string(want.size()));
        for (std::size_t i = 0; i < std::min(got.size(), want.size()); ++i)
            if (got[i] != want[i]) defects.push_back(sid + ": row " + showRow(got[i]) + " != " + showRow(want[i]));
    }
    return defects;
}

std::vector<std::string> expectedNumbers(const Ctx& c, const Family& fam) {
    std::map<std::pair<std::string, std::string>, std::string> found;
    for (const auto& [sid, s] : field(&c.scen, "specs")->members) {
        std::vector<std::string> heads;
        for (const auto& col : s.find("columns")->items) heads.push_back(col.items[1].text);
        const auto ids = specIds(c, s);
        const auto rows = expectedRows(c, sid, fam);
        for (std::size_t i = 0; i < ids.size() && i < rows.size(); ++i) {
            const std::string o = hb::text(c.entries.at(std::stoi(ids[i].substr(1)))->find("outcome"));
            if (o != "support" && o != "null" && o != "contrary") continue;
            for (const auto& f : s.find("numbers")->items) {
                const auto at = std::find(heads.begin(), heads.end(), f.text);
                if (at != heads.end())
                    found[{"E-" + ids[i].substr(1), f.text}] = rows[i][static_cast<std::size_t>(at - heads.begin())];
            }
        }
    }
    std::vector<std::string> out;
    for (const auto& [k, v] : found)
        out.push_back("- " + k.first + "/" + k.second + ": <!-- r6:num " + k.first + "/" + k.second + " -->" + v);
    return out;
}

std::vector<std::string> numberLines(const fs::path& file) {
    std::vector<std::string> out;
    for (const auto& ln : split(hb::readText(file), '\n'))
        if (ln.rfind("- ", 0) == 0) out.push_back(ln);
    return out;
}

bool present(const fs::path& p) {
    std::error_code ec;
    return fs::exists(p, ec);
}

std::string joined(const std::vector<std::string>& v, const std::string& sep = "; ") {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? sep : "") + v[i];
    return s;
}

// ---- render (14 sites) -----------------------------------------------------------------------------------------
void caseRender(Ctx& c) {
    mgh::Report& rep = *c.rep;
    fs::path root;
    std::string err = plant(c, "root", {}, root);
    if (!err.empty()) return crash(c, err);
    const auto paperBefore = hb::snapshot(root / "docs/lab/paper");
    const auto resultsBefore = hb::claims::resultHashes(root);
    const fs::path out = c.tmp / "out", ft = c.tmp / "ft";
    const auto r = render(c, root, out, ft);
    Family fam = adjusted(ft);
    const std::string nNumbers = std::to_string(expectedNumbers(c, fam).size());
    rep.check(r.code() == 0 && hb::claims::same(r.hasDoc ? &r.doc : nullptr,
                                                "{\"numbers\": " + nNumbers + ", \"outcome\": \"tables_written\", \"tables\": 2}"),
              "TBL-001", "tables: " + r.r.out + r.r.err);
    const auto ref = hb::claims::refHolm({0.004, 0.4});
    const double e1 = fam.count("E01") ? hb::claims::num(&fam["E01"]) : NAN;
    const double e2 = fam.count("E02") ? hb::claims::num(&fam["E02"]) : NAN;
    rep.check(std::fabs(e1 - ref[0]) < 1e-12 && std::fabs(e2 - ref[1]) < 1e-12, "TBL-002", "family table E01 " +
                                                                                              hb::text(&fam["E01"]) + " E02 " + hb::text(&fam["E02"]));
    for (const auto& d : checkFragments(c, out, fam)) rep.check(false, "TBL-003", d);
    const Fragment summary = parseFragment(hb::readText(out / "results-summary.md"));
    std::map<std::string, std::size_t> col;
    std::map<std::string, std::vector<std::string>> rows;
    if (!summary.rows.empty()) {
        std::string head = summary.rows[0][0];
        const auto a = head.find_first_not_of('|');
        const auto b = head.find_last_not_of('|');
        head = a == std::string::npos ? std::string() : head.substr(a, b - a + 1);
        const auto cells = split(head, '|');
        for (std::size_t i = 0; i < cells.size(); ++i) col[strip(cells[i])] = i;
        for (std::size_t i = 1; i < summary.rows.size(); ++i)
            if (!summary.rows[i].empty()) rows[summary.rows[i][0]] = summary.rows[i];
    }
    const std::vector<std::tuple<std::string, std::string, std::string>> lit = {
        {"E01", "Estimate", "0.123"}, {"E01", "Interval", "[0.012, 0.234]"}, {"E02", "Estimate", "0.002"},
        {"E01", "Holm p", "0.008"},   {"E02", "Holm p", "0.400"},            {"E03", "p", "< 0.001"},
        {"E03", "Holm p", "< 0.001"}, {"E04", "Holm p", "-"},                {"E04", "Interval", "-"},
        {"E04", "Estimate", "17.000"}, {"E01", "n", "40"},                   {"E05", "Reason", "no paired units \\| see log"},
        {"E07", "Label", kLabel},     {"E06", "Outcome", "not_run"}};
    for (const auto& [eid, h, want] : lit) {
        std::string got = "None";
        const auto row = rows.find(eid);
        const auto ci = col.find(h);
        if (row != rows.end() && ci != col.end() && ci->second < row->second.size()) got = row->second[ci->second];
        rep.check(got == want, "TBL-004", eid + " " + h + ": '" + got + "', want '" + want + "'");
    }
    const auto nums = numberLines(out / "numbers.md");
    rep.check(nums == expectedNumbers(c, fam), "TBL-005", "numbers.md " + joined(nums));
    static const std::regex num(R"(^- (E-\d\d)/(\w+): <!-- r6:num \1/\2 -->(.*)$)");
    rep.check(std::all_of(nums.begin(), nums.end(), [](const std::string& ln) { return std::regex_match(ln, num); }),
              "TBL-006", "numbers.md line format");
    std::set<std::string> keys;
    for (const auto& ln : nums) keys.insert(ln.substr(0, ln.find(':')));
    rep.check(nums.size() == keys.size(), "TBL-007", "a number appears twice");
    std::vector<std::string> names;
    std::error_code ec;
    for (auto it = fs::directory_iterator(out, ec); !ec && it != fs::directory_iterator(); it.increment(ec))
        names.push_back(it->path().filename().string());
    std::sort(names.begin(), names.end());
    rep.check(names == std::vector<std::string>{"numbers.md", "results-summary.md", "topic.md"}, "TBL-008",
              "outputs " + joined(names, ", "));
    rep.check(hb::snapshot(root / "docs/lab/paper") == paperBefore, "TBL-009", "docs/lab/paper/ changed");
    rep.check(hb::claims::resultHashes(root) == resultsBefore, "TBL-010", "result files changed");
    const auto bad = tables(c, root, root / "docs/lab/paper/tables", ft / "family-table.json");
    rep.check(bad.code() == 2 && hb::snapshot(root / "docs/lab/paper") == paperBefore, "TBL-011",
              "out under docs/lab/paper: " + std::to_string(bad.code()));
    auto refused = [&](const std::string& label, int code, const fs::path& root_, const fs::path& ftFile) {
        const fs::path o = c.tmp / ("out-" + label);
        const auto x = tables(c, root_, o, ftFile);
        rep.check(x.code() == code && !present(o), "TBL-012",
                  label + ": exit " + std::to_string(x.code()) + " (want " + std::to_string(code) + "), wrote " +
                      (present(o) ? "True" : "False") + ": " + x.r.err);
    };
    refused("no-family-table", 3, root, ft / "missing.json");
    const std::vector<std::pair<std::string, std::function<void(const std::string&, JsonValue&)>>> muts = {
        {"unknown-entry",
         [](const std::string& sid, JsonValue& d) {
             if (sid == "topic") d.members["entries"] = hb::jarray({"E99"});
         }},
        {"unknown-field",
         [](const std::string&, JsonValue& d) {
             JsonValue x = hb::jobject();
             x.members["heading"] = hb::jstring("X");
             x.members["field"] = hb::jstring("colour");
             d.members["columns"].items.push_back(x);
         }},
        {"schema", [](const std::string&, JsonValue& d) { d.members["schema"] = hb::jstring("midigenesis.r6.table_spec.v0"); }},
        {"no-places", [](const std::string& sid, JsonValue& d) {
             if (sid == "topic") d.members["columns"].items[2].members.erase("places");
         }}};
    for (const auto& [label, mut] : muts) {
        fs::path r2;
        err = plant(c, "root-" + label, mut, r2);
        if (!err.empty()) return crash(c, err);
        refused(label, 5, r2, ft / "family-table.json");
    }
    fs::path drift;
    if (!(err = plant(c, "root-registry", {}, drift)).empty()) return crash(c, err);
    mgh::writeBytes(drift / hb::claims::kResults / "E-01" / "manifest.json", "{\"outcome\": \"null\"}");
    refused("registry-problem", 5, drift, ft / "family-table.json");
    fs::path stale;
    if (!(err = plant(c, "root-stale", {}, stale)).empty()) return crash(c, err);
    const fs::path res = stale / hb::claims::kResults / "E-02" / "result.json";
    try {
        JsonValue doc = mgh::parseJson(mgh::readBytes(res));
        doc.members["primary"].members["p_raw"] = hb::jnumber("0.3");
        mgh::writeBytes(res, writeJson(doc));
    } catch (const std::exception& x) {
        return crash(c, x.what());
    }
    refused("stale-family-table", 5, stale, ft / "family-table.json");
    fs::path nospecs;
    if (!(err = plant(c, "root-nospecs", {}, nospecs)).empty()) return crash(c, err);
    mgtest::removeTree(nospecs / kSpecs);
    refused("no-spec-folder", 3, nospecs, ft / "family-table.json");
    // TBL-013 (equivalent): no network API in the migrated tables command's sources (the old file walked evidence.py's
    // imports for socket, ssl, urllib, http, requests, ftplib, smtplib, asyncio).
    std::vector<std::string> hits;
    std::size_t scanned = 0;
    const fs::path src = c.bins.source / "tools" / "evidence";
    for (auto it = fs::directory_iterator(src, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
        const auto ext = it->path().extension().string();
        if (ext != ".cpp" && ext != ".h") continue;
        ++scanned;
        std::string t = hb::readText(it->path());
        std::transform(t.begin(), t.end(), t.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        for (const char* n : {"winsock", "ws2tcpip", "sys/socket.h", "netdb.h", "arpa/inet.h", "winhttp", "wininet",
                              "curl/", "qnetwork", "openssl/"})
            if (t.find(n) != std::string::npos) hits.push_back(it->path().filename().string() + ":" + n);
    }
    rep.check(scanned > 0 && hits.empty(), "TBL-013",
              "network API in the evidence tool sources (" + std::to_string(scanned) + " scanned): " + joined(hits));
    const auto real = render(c, c.bins.source, c.tmp / "real-out", c.tmp / "real-ft");
    rep.check(real.code() == 0 && hb::text(real.doc.find("tables")) == "4", "TBL-014",
              "the committed table specs on the repository: " + real.brief());
}

// ---- deterministic (8 sites) -----------------------------------------------------------------------------------
void caseDeterministic(Ctx& c) {
    mgh::Report& rep = *c.rep;
    fs::path root;
    std::string err = plant(c, "root", {}, root);
    if (!err.empty()) return crash(c, err);
    const fs::path ft = c.tmp / "ft";
    const auto a = render(c, root, c.tmp / "out-a", ft);
    const auto b = tables(c, root, c.tmp / "out-a", ft / "family-table.json");
    const auto first = hb::snapshot(c.tmp / "out-a");
    const auto d3 = tables(c, root, c.tmp / "out-b", ft / "family-table.json");
    rep.check(a.code() == 0 && b.code() == 0 && d3.code() == 0, "TBL-015",
              "exits " + std::to_string(a.code()) + " " + std::to_string(b.code()) + " " + std::to_string(d3.code()));
    rep.check(a.r.out == b.r.out && b.r.out == d3.r.out, "TBL-016", "stdout differs between renders");
    rep.check(!first.empty() && first == hb::snapshot(c.tmp / "out-b"), "TBL-017", "two renders differ");
    fs::path copy;
    if (!(err = plant(c, "root-copy", {}, copy)).empty()) return crash(c, err);
    const auto d = render(c, copy, c.tmp / "out-c", c.tmp / "ft-c");
    rep.check(d.code() == 0 && hb::snapshot(c.tmp / "out-c") == first, "TBL-018",
              "a render on another root differs (path leaked)");
    static const std::regex stamp(R"(\d{4}-\d\d-\d\dT\d\d:)");
    const std::string tmpNative = c.tmp.string(), rootNative = root.string(), tmpPosix = c.tmp.generic_string();
    for (const auto& [name, text] : first) {
        rep.check(text.find('\r') == std::string::npos, "TBL-019", name + ": CR in output");
        rep.check(text.find(tmpNative) == std::string::npos && text.find(rootNative) == std::string::npos &&
                      text.find(tmpPosix) == std::string::npos,
                  "TBL-020", name + ": path in output");
        rep.check(!std::regex_search(text, stamp), "TBL-021", name + ": timestamp in output");
        if (name != "numbers.md") rep.check(parseFragment(text).defects.empty(), "TBL-022", name + ": marker sha256");
    }
}

// ---- all_outcomes (13 sites) -----------------------------------------------------------------------------------
void caseAllOutcomes(Ctx& c) {
    mgh::Report& rep = *c.rep;
    fs::path root;
    std::string err = plant(c, "root", {}, root);
    if (!err.empty()) return crash(c, err);
    const fs::path out = c.tmp / "out", ft = c.tmp / "ft";
    const auto r = render(c, root, out, ft);
    rep.check(r.code() == 0, "TBL-023", "tables: " + r.r.err);
    const Family fam = adjusted(ft);
    const std::string text = hb::readText(out / "results-summary.md");
    const auto rows = parseFragment(text).rows;
    const std::size_t width = field(field(&c.scen, "specs"), "results-summary")->find("columns")->items.size();
    std::vector<std::string> ids, wantIds;
    for (const auto& kv : c.entries) wantIds.push_back("E" + two(kv.first));
    bool widthOk = true;
    std::map<std::string, std::string> outcomes, reasons, labels, intervals;
    for (std::size_t i = 1; i < rows.size(); ++i) {
        const auto& row = rows[i];
        ids.push_back(row.empty() ? std::string() : row[0]);
        widthOk = widthOk && row.size() == width;
        if (row.size() > 12) {
            outcomes[row[0]] = row[4];
            reasons[row[0]] = row[11];
            labels[row[0]] = row[12];
            intervals[row[0]] = row[7];
        }
    }
    rep.check(ids == wantIds, "TBL-024", "one row per registered entry");
    rep.check(widthOk, "TBL-025", "rows differ in column count");
    std::set<std::string> kinds;
    for (const auto& kv : outcomes) kinds.insert(kv.second);
    rep.check(kinds == std::set<std::string>{"support", "null", "contrary", "not_estimable", "not_run"}, "TBL-026",
              "outcomes " + hb::show(outcomes));
    rep.check(reasons["E05"] == "no paired units \\| see log" && reasons["E06"] == "not_run" &&
                  reasons["E08"] == "freeze_mismatch",
              "TBL-027", "reasons " + hb::show(reasons));
    bool labelsOk = true;
    for (const auto& [k, v] : labels) labelsOk = labelsOk && v == (k == "E07" ? std::string(kLabel) : std::string("-"));
    rep.check(labelsOk, "TBL-028", "labels " + hb::show(labels));
    rep.check(intervals["E04"] == "-" && intervals["E05"] == "-" && intervals["E06"] == "-" &&
                  intervals["E07"] == "[0.375, 0.625]",
              "TBL-029", "intervals " + hb::show(intervals));
    rep.check(checkFragments(c, out, fam).empty(), "TBL-030", "clean render reported a defect");
    // the failures the check must catch: a missing row and a changed number
    std::string dropped;
    bool firstLine = true;
    for (const auto& ln : split(text, '\n')) {
        if (ln.rfind("| E03 |", 0) == 0) continue;
        dropped += (firstLine ? "" : "\n") + ln;
        firstLine = false;
    }
    mgh::writeBytes(out / "results-summary.md", dropped);
    const auto afterDrop = checkFragments(c, out, fam);
    rep.check(std::any_of(afterDrop.begin(), afterDrop.end(), [](const std::string& d) { return d.find("rows") != std::string::npos; }),
              "TBL-031", "a missing row was not detected");
    std::string changed = text;
    const auto at = changed.find("| 0.123 |");
    if (at != std::string::npos) changed.replace(at, 9, "| 0.124 |");
    rep.check(changed != text, "TBL-032", "planted number change did not apply");
    mgh::writeBytes(out / "results-summary.md", changed);
    rep.check(!checkFragments(c, out, fam).empty(), "TBL-033", "a changed number was not detected");
    mgh::writeBytes(out / "results-summary.md", text);
    std::string golden;
    std::error_code ec;
    const bool goldenFile = fs::is_regular_file(c.bins.source / kGolden, ec);
    if (goldenFile) {
        for (char ch : hb::readText(c.bins.source / kGolden)) golden += ch;
        for (auto p = golden.find("\r\n"); p != std::string::npos; p = golden.find("\r\n", p)) golden.erase(p, 1);
    }
    rep.check(goldenFile && golden == text, "TBL-034", "results-summary differs from golden/results-summary.md");
    const fs::path mock = root / hb::claims::kResults / "E-99";
    mgh::writeBytes(mock / "result.json", "{\"entry\": \"E99\", \"outcome\": \"support\", \"mock\": true}");
    mgh::writeBytes(mock / "manifest.json", "{\"outcome\": \"support\"}");
    const auto x = tables(c, root, c.tmp / "out-mock", ft / "family-table.json");
    rep.check(x.code() == 5 && !present(c.tmp / "out-mock"), "TBL-035",
              "a mock pipeline result became a row: " + std::to_string(x.code()));
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_tables, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const std::map<std::string, std::function<void(Ctx&)>> cases = {
        {"render", caseRender}, {"deterministic", caseDeterministic}, {"all_outcomes", caseAllOutcomes}};
    if (!cases.count(mode)) {
        std::printf("usage: r6_tables render|deterministic|all_outcomes --mg-evidence EXE --source DIR\n");
        return 2;
    }
    mgh::Report rep("r6_tables_" + mode);
    Ctx c{&rep, hb::parseBins(argc, argv), {}, {}, {}};
    mgtest::ScopedTempDir dir("r6-tables-");
    c.tmp = dir.path();
    if (!c.bins.error.empty() || !dir.ok()) {
        rep.check(false, "TBL-000", "usage or scratch folder: " + c.bins.error);  // the old Checks collector
        return rep.finish();
    }
    try {
        c.scen = mgh::parseJson(mgh::readBytes(c.bins.source / "tests/r6/paper/tables/fixtures/scenario.json"));
        for (const auto& e : c.scen.find("entries")->items) c.entries[std::stoi(e.find("n")->text)] = &e;
        cases.at(mode)(c);
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        crash(c, e.what());
    }
    return rep.finish();
}
