// research-register (CTest governance.research_register; MG-140; MG-854): the offline structural check of
// the research source register, ported from scripts/research_check.py with the same rules, ERROR lines, summary and
// exit codes; its harness (tests/scripts/test_research_check.py, which was the CTest itself) is the self-test, which
// also runs the check on the live register first.
//   mg_repo_check research-register [--file PATH] [--register MD] [--root DIR]
//   mg_repo_check research-register --self-test | --plant DIR
// Checks required fields, identifiers, URLs/DOIs, feature coverage (MG-137..MG-301), that every feature a source or the
// feature map names is in the ledger (.autonomy/ledger.json of the root, MG-137 on), that both agree, Markdown drift
// (only with the default register or --register) and forbidden clearance wording in any source field.
// Exit 0 valid, 1 violations (one 'ERROR ...' line each, then 'FAIL: N violation(s)'), 2 unreadable file
// (the ledger included).
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <regex>
#include <set>

#include "checks/register_util.h"

namespace mg::repo_check {
namespace {

using notetext::startsWith;
using regutil::Ordered;
using regutil::pad3;

const char* kResearchRel = "tools/repo_check/data/research";
const char* kMarkdownRel = "tools/repo_check/data/research/source-register.md";
const char* kLedgerRel = ".autonomy/ledger.json";
constexpr int kMinSources = 40;
constexpr int kFirstFeature = 137;  // the register starts with this feature
constexpr int kLastCovered = 301;   // every feature up to this one needs a source or a stated reason
const char* kRationalePrefix = "No external source needed:";

const std::vector<std::string> kRequired = {"id",         "category",       "title",       "authors",
                                            "year",       "venue",          "doi",         "url",
                                            "access_date", "verification_level", "verified_via", "claim",
                                            "locator",    "limitations",    "provenance_license", "decision"};
const std::set<std::string> kCategories = {"theory", "cognition", "rhythm", "mir-features", "evaluation", "algorithmic",
                                           "math-stochastic", "orchestration", "api-spec", "protocol", "format-spec",
                                           "legal-license", "security", "hci", "accessibility", "design-system",
                                           "daw-practice"};
const std::set<std::string> kLevels = {"full text", "abstract", "official page", "publisher page",
                                       "bibliographic record"};
const std::vector<std::string> kForbidden = {"cleared for use", "does not infringe", "non-infringing"};

std::string featureId(int number) { return "MG-" + pad3(number); }

// The number of a feature id written the usual way ("MG-" and three or four digits), else 0.
int featureNumber(const std::string& id) {
    if (!startsWith(id, "MG-")) return 0;
    const std::string digits = id.substr(3);
    if (digits.size() < 3 || digits.size() > 4 || digits.find_first_not_of("0123456789") != std::string::npos) return 0;
    const int number = std::stoi(digits);
    return featureId(number) == id ? number : 0;
}

// The numbers of all features of the ledger from kFirstFeature on (MG-3464). Nothing plus *error when the ledger
// cannot be read or holds none. A malformed id between valid ones is skipped without a message: this reader only
// answers whether a feature is in the ledger. Checking the ledger's own rows is the job of mg_ledger validate.
std::optional<std::set<int>> readLedgerFeatures(const fs::path& root, std::string* error) {
    const auto content = py::readText(root / pathFromUtf8(kLedgerRel));
    if (!content) {
        *error = "the file is missing or cannot be opened";
        return std::nullopt;
    }
    const auto ledger = py::loads(*content, error);
    if (!ledger) return std::nullopt;
    std::set<int> numbers;
    const py::Value* features = ledger->isObj() ? ledger->find("features") : nullptr;
    if (features && features->isArr())
        for (const auto& feature : features->items()) {
            const py::Value* id = feature.isObj() ? feature.find("id") : nullptr;
            const int number = id && id->isStr() ? featureNumber(id->str()) : 0;
            if (number >= kFirstFeature) numbers.insert(number);
        }
    if (numbers.empty()) {
        *error = "it holds no feature from " + featureId(kFirstFeature) + " on";
        return std::nullopt;
    }
    return numbers;
}

struct Scope {
    std::vector<std::string> active;           // kFirstFeature to kLastCovered: must be covered
    std::set<std::string> activeSet, allowed;  // allowed: exactly the features of the ledger
    std::vector<std::string> later;            // the ledger's features after kLastCovered, in number order
    explicit Scope(const std::set<int>& ledgerFeatures) {
        for (int n = kFirstFeature; n <= kLastCovered; ++n) active.push_back(featureId(n));
        activeSet = std::set<std::string>(active.begin(), active.end());
        for (int n : ledgerFeatures) {
            allowed.insert(featureId(n));
            if (n > kLastCovered) later.push_back(featureId(n));
        }
    }
};

// Ends the message about a feature id that the ledger does not hold.
std::string notInLedger() { return " (not in the ledger from " + featureId(kFirstFeature) + " on)"; }

bool text(const py::Value* v) { return v && v->isStr() && !py::strip(v->str()).empty(); }

// The key of a dict entry the way Python would hash it: strings by value, everything else as a sentinel.
std::string keyOf(const py::Value* v) { return v && v->isStr() ? v->str() : std::string("\x01") + (v ? py::repr(*v) : "None"); }

struct Eval {
    std::vector<std::string> errs;
    long long bySource = 0, byRationale = 0;
};

Eval check(const py::Value& data, const Scope& sc) {
    static const std::regex idRe(R"(^S\d{3,4}$)"), doiRe(R"(^10\.\d{4,9}/\S+$)"),
        urlRe(R"(^https?://[A-Za-z0-9.-]+(:\d+)?(/\S*)?$)"), dateRe(R"(^\d{4}-\d{2}-\d{2}$)");
    Eval ev;
    auto& errs = ev.errs;
    if (!data.isObj()) {
        errs.push_back("ERROR register: top level must be an object");
        return ev;
    }
    const py::Value* sv = data.find("schema_version");
    const bool schemaOk = sv && sv->isNumber() && (py::eq(*sv, py::Value::integer(1)) || py::eq(*sv, py::Value::integer(2)));
    if (!schemaOk) errs.push_back("ERROR schema_version: must be 1 (legacy sources.json) or 2 (register/ layout)");
    const py::Value* ad = data.find("access_date");
    if (!(ad && ad->isStr() && regutil::matchDollar(dateRe, ad->str()))) errs.push_back("ERROR access_date: must be YYYY-MM-DD");
    const py::Value* sources = data.find("sources");
    if (!sources || !sources->isArr()) {
        errs.push_back("ERROR sources: must be a list");
        return ev;
    }
    if (static_cast<int>(sources->items().size()) < kMinSources)
        errs.push_back("ERROR sources: " + std::to_string(sources->items().size()) + " entries, minimum 40 required");

    Ordered<long long> ids, dois;
    Ordered<std::set<std::string>> informsOf;
    std::map<std::string, std::string> keyLabel;  // informs_of key -> str() for messages
    const auto& items = sources->items();
    for (std::size_t i = 0; i < items.size(); ++i) {
        const py::Value& s = items[i];
        const std::string sid =
            s.isObj() && text(s.find("id")) ? s["id"].str() : "sources[" + std::to_string(i) + "]";
        if (!s.isObj()) {
            errs.push_back("ERROR " + sid + ": entry must be an object");
            continue;
        }
        for (const auto& f : kRequired)
            if (!text(s.find(f))) errs.push_back("ERROR " + sid + "." + f + ": missing or empty");
        if (text(s.find("id"))) {
            ids[s["id"].str()] += 1;
            if (!regutil::matchDollar(idRe, s["id"].str())) errs.push_back("ERROR " + sid + ".id: must match S### or S#### ");
        }
        if (text(s.find("category")) && !kCategories.count(s["category"].str()))
            errs.push_back("ERROR " + sid + ".category: '" + s["category"].str() + "' not in allowed set");
        if (text(s.find("verification_level")) && !kLevels.count(s["verification_level"].str()))
            errs.push_back("ERROR " + sid + ".verification_level: '" + s["verification_level"].str() + "' not in allowed set");
        const py::Value* doi = s.find("doi");
        if (text(doi) && doi->str() != "none") {
            if (!regutil::matchDollar(doiRe, doi->str())) errs.push_back("ERROR " + sid + ".doi: malformed '" + doi->str() + "'");
            dois[py::lowerAscii(doi->str())] += 1;
        }
        if (text(s.find("url")) && !regutil::matchDollar(urlRe, s["url"].str()))
            errs.push_back("ERROR " + sid + ".url: malformed '" + s["url"].str() + "'");
        if (text(s.find("access_date")) && !regutil::matchDollar(dateRe, s["access_date"].str()))
            errs.push_back("ERROR " + sid + ".access_date: must be YYYY-MM-DD");
        std::vector<const py::Value*> inf;
        const py::Value* iv = s.find("informs");
        if (!(iv && iv->isArr() && !iv->items().empty())) {
            errs.push_back("ERROR " + sid + ".informs: must be a non-empty list");
        } else {
            for (const auto& x : iv->items()) inf.push_back(&x);
        }
        std::set<std::string> infSet;
        for (const py::Value* fid : inf) {
            if (!(fid->isStr() && sc.allowed.count(fid->str())))
                errs.push_back("ERROR " + sid + ".informs: unknown feature id " + py::str(*fid) + notInLedger());
            infSet.insert(keyOf(fid));
        }
        const std::string k = keyOf(s.find("id"));
        informsOf[k] = infSet;
        keyLabel[k] = s.find("id") ? py::str(s["id"]) : "None";
        for (std::size_t j = 0; j < s.keys().size(); ++j) {
            const py::Value& v = s.values()[j];
            if (!v.isStr()) continue;
            const std::string low = py::lowerAscii(v.str());
            for (const auto& p : kForbidden)
                if (low.find(p) != std::string::npos)
                    errs.push_back("ERROR " + sid + "." + s.keys()[j] + ": forbidden clearance phrase '" + p + "'");
        }
    }
    for (const auto& k : ids.keys())
        if (ids.at(k) > 1) errs.push_back("ERROR " + k + ": duplicate id (" + std::to_string(ids.at(k)) + " entries)");
    for (const auto& k : dois.keys())
        if (dois.at(k) > 1) errs.push_back("ERROR " + k + ": duplicate doi (" + std::to_string(dois.at(k)) + " entries)");

    static const py::Value kEmptyObj = py::Value::object();
    const py::Value* fm = data.find("feature_map");
    if (!fm || !fm->isObj()) {
        errs.push_back("ERROR feature_map: must be an object");
        fm = &kEmptyObj;
    }
    for (const auto& fid : fm->keys())
        if (!sc.allowed.count(fid))
            errs.push_back("ERROR feature_map." + fid + ": unknown feature id" + notInLedger());
    std::vector<std::string> order = sc.active;
    for (const auto& f : sc.later)
        if (fm->find(f)) order.push_back(f);
    for (const auto& fid : order) {
        const py::Value* e = fm->find(fid);
        if (!e || !e->isObj()) {
            errs.push_back("ERROR feature_map." + fid + ": not covered");
            continue;
        }
        std::vector<const py::Value*> srcs;
        if (const py::Value* sv2 = e->find("sources"); sv2 && sv2->truthy() && sv2->isArr())
            for (const auto& x : sv2->items()) srcs.push_back(&x);
        for (const py::Value* x : srcs) {
            const std::string xk = keyOf(x);
            if (!informsOf.contains(xk))
                errs.push_back("ERROR feature_map." + fid + ": references missing source " + py::str(*x));
            else if (!informsOf.at(xk).count(fid))
                errs.push_back("ERROR feature_map." + fid + ": " + py::str(*x) + " listed but its informs list lacks " + fid +
                               " (inconsistent)");
        }
        const bool active = sc.activeSet.count(fid) != 0;
        const py::Value* rat = e->find("rationale");
        if (!srcs.empty()) {
            ev.bySource += active ? 1 : 0;
        } else if (rat && rat->isStr() && startsWith(rat->str(), kRationalePrefix) &&
                   py::cpLen(rat->str()) > py::cpLen(kRationalePrefix) + 5) {
            ev.byRationale += active ? 1 : 0;
        } else {
            errs.push_back("ERROR feature_map." + fid + ": needs sources or a rationale starting '" +
                           std::string(kRationalePrefix) + "'");
        }
    }
    for (const auto& k : informsOf.keys()) {
        const std::string label = keyLabel[k];
        for (const auto& fid : informsOf.at(k)) {
            if (!sc.allowed.count(fid)) continue;
            const py::Value* e = fm->find(fid);
            const bool isDict = e && e->isObj();
            if (!sc.activeSet.count(fid) && !isDict) {
                errs.push_back("ERROR " + label + ".informs: " + fid + " has no feature_map entry (inconsistent)");
            } else if (isDict) {
                bool listed = false;
                if (const py::Value* sv2 = e->find("sources"); sv2 && sv2->truthy() && sv2->isArr())
                    for (const auto& x : sv2->items()) listed = listed || keyOf(&x) == k;
                if (!listed)
                    errs.push_back("ERROR " + label + ".informs: " + fid + " not listing " + label + " in feature_map (inconsistent)");
            }
        }
    }
    const py::Value* exc = data.find("excluded");
    if (exc && !exc->isArr()) {
        errs.push_back("ERROR excluded: must be a list");
    } else if (exc) {
        for (std::size_t i = 0; i < exc->items().size(); ++i) {
            const py::Value& x = exc->items()[i];
            if (!(x.isObj() && text(x.find("candidate")) && text(x.find("reason"))))
                errs.push_back("ERROR excluded[" + std::to_string(i) + "]: needs candidate and reason");
        }
    }
    return ev;
}

// FR-006 drift check: the Markdown register lists exactly the JSON sources and every active feature.
std::vector<std::string> checkMarkdown(const py::Value& data, const std::string& md, const Scope& sc) {
    std::vector<std::string> errs;
    std::set<std::string> known;
    if (const py::Value* s = data.find("sources"); s && s->isArr())
        for (const auto& e : s->items())
            if (e.isObj() && e.find("id") && e["id"].isStr()) known.insert(e["id"].str());
    static const std::regex entry(R"(\*\*(S\d{3,4})\*\*)");
    std::set<std::string> seen;
    for (const auto& x : notetext::findall(entry, md)) seen.insert(x);
    for (const auto& sid : known)
        if (!seen.count(sid)) errs.push_back("ERROR register.md: source " + sid + " missing from Markdown register");
    for (const auto& sid : seen)
        if (!known.count(sid)) errs.push_back("ERROR register.md: unknown source " + sid + " not in the JSON register");
    static const std::regex row(R"(^\| (MG-(?:\d{3}|[1-9]\d{3})) \|)");  // three- or four-digit ids (chore 2026-12-09)
    std::set<std::string> rows;
    for (const auto& ln : notetext::splitNl(md)) {
        std::smatch m;
        if (std::regex_search(ln, m, row)) rows.insert(m[1].str());
    }
    for (const auto& fid : sc.active)
        if (!rows.count(fid)) errs.push_back("ERROR register.md: feature " + fid + " missing from feature map table");
    return errs;
}

struct Result {
    int exit = kExitOk;
    std::vector<std::string> lines;
};

Result evaluate(const py::Value& data, const std::string* md, const Scope& sc) {
    Result r;
    auto ev = check(data, sc);
    if (md) {
        auto more = checkMarkdown(data, *md, sc);
        ev.errs.insert(ev.errs.end(), more.begin(), more.end());
    }
    if (!ev.errs.empty()) {
        r.lines = ev.errs;
        r.lines.push_back("FAIL: " + std::to_string(ev.errs.size()) + " violation(s)");
        r.exit = kExitDefects;
        return r;
    }
    std::map<std::string, int> cats, levels;
    for (const auto& s : data["sources"].items()) {
        cats[s["category"].str()] += 1;
        levels[s["verification_level"].str()] += 1;
    }
    auto joinCounts = [](const std::map<std::string, int>& m) {
        std::string out;
        for (const auto& [k, v] : m) out += (out.empty() ? "" : ", ") + k + "=" + std::to_string(v);
        return out;
    };
    const py::Value* exc = data.find("excluded");
    r.lines.push_back("categories: " + joinCounts(cats));
    r.lines.push_back("verification: " + joinCounts(levels));
    r.lines.push_back("excluded candidates: " + std::to_string(exc ? exc->size() : 0));
    const std::string n = std::to_string(sc.active.size());
    r.lines.push_back("OK: " + std::to_string(data["sources"].items().size()) + " sources, " + n + "/" + n +
                      " features covered (" + std::to_string(ev.bySource) + " by source, " + std::to_string(ev.byRationale) +
                      " by rationale)");
    return r;
}

int runCheck(const Context& ctx) {
    const auto fileOpt = notetext::option(ctx.args, "--file");
    auto mdOpt = notetext::option(ctx.args, "--register");
    fs::path file, md;
    if (fileOpt) {
        file = pathFromUtf8(*fileOpt);
    } else {
        file = ctx.root / pathFromUtf8(kResearchRel);
        if (!mdOpt) md = ctx.root / pathFromUtf8(kMarkdownRel);
    }
    if (mdOpt) md = pathFromUtf8(*mdOpt);
    std::string err;
    auto data = sreg::loadRegister(file, &err);
    if (!data) {
        std::cout << "ERROR cannot read " << sreg::nativeStr(file) << ": " << err << "\n";
        return kExitError;
    }
    const auto ledgerFeatures = readLedgerFeatures(ctx.root, &err);
    if (!ledgerFeatures) {
        std::cout << "ERROR cannot read " << sreg::nativeStr(ctx.root / pathFromUtf8(kLedgerRel)) << ": " << err << "\n";
        return kExitError;
    }
    const Scope sc(*ledgerFeatures);
    std::optional<std::string> mdText;
    Result r;
    try {
        if (!md.empty()) {
            // The check runs first; an unreadable Markdown file then stops with exit 2 before anything is printed.
            mdText = notetext::readUtf8(md, &err);
            if (!mdText) {
                (void)check(*data, sc);
                std::cout << "ERROR cannot read " << sreg::nativeStr(md) << ": " << err << "\n";
                return kExitError;
            }
        }
        r = evaluate(*data, mdText ? &*mdText : nullptr, sc);
    } catch (const py::Error& e) {
        std::cout << "research-register: internal error: " << e.what() << "\n";
        return kExitError;
    }
    for (const auto& l : r.lines) std::cout << l << "\n";
    return r.exit;
}

// ---- planted cases (the former tests/scripts/test_research_check.py) ----

struct Case {
    std::string name;
    std::function<void(py::Value&)> mutate;
    std::string needle;    // expected in the output; empty: exit 0 expected
    bool withMd = false;   // runs with the Markdown drift check
    std::function<std::string(const std::string&)> md;  // Markdown edit (withMd only)
    bool notIn = false;    // needle must NOT appear (exit code not checked)
};

py::Value& src(py::Value& d, std::size_t i) { return d["sources"].items()[i]; }

void renameInMap(py::Value& d, const std::string& from, const std::string& to) {
    for (auto& e : d["feature_map"].values())
        if (e.isObj() && e.find("sources") && e["sources"].isArr())
            for (auto& x : e["sources"].items())
                if (x.isStr() && x.str() == from) x = py::Value::string(to);
}

void appendInform(py::Value& d, std::size_t i, const std::string& fid) { src(d, i)["informs"].push(py::Value::string(fid)); }

py::Value mapEntry(std::vector<std::string> sources, const std::string& rationale = std::string(), bool withRationale = false) {
    py::Value e = py::Value::object();
    py::Value list = py::Value::array();
    for (auto& s : sources) list.push(py::Value::string(s));
    e.set("sources", std::move(list));
    if (withRationale) e.set("rationale", py::Value::string(rationale));
    return e;
}

void threeCategories(py::Value& d) {
    src(d, 1)["category"] = py::Value::string("hci");
    src(d, 2)["category"] = py::Value::string("accessibility");
    src(d, 3)["category"] = py::Value::string("daw-practice");
}

// The first number the ledger leaves out; the one after its last feature when it has no gap.
int firstMissingFeature(const std::set<int>& ledgerFeatures) {
    int number = *ledgerFeatures.begin();
    while (ledgerFeatures.count(number)) ++number;
    return number;
}

std::vector<Case> cases(const py::Value& base, const std::set<int>& ledgerFeatures) {
    const std::string beyond = featureId(*ledgerFeatures.rbegin() + 1);
    const std::string missing = featureId(firstMissingFeature(ledgerFeatures));
    std::vector<Case> c;
    auto fail = [&](std::string name, std::function<void(py::Value&)> m, std::function<std::string(const py::Value&)> needle) {
        py::Value d = base;
        Case k{std::move(name), m, needle(d)};
        c.push_back(std::move(k));
    };
    auto pass = [&](std::string name, std::function<void(py::Value&)> m) { c.push_back(Case{std::move(name), m, ""}); };
    auto idOf = [](const py::Value& d, std::size_t i) { return d["sources"].items()[i]["id"].str(); };
    pass("unmodified copy passes", [](py::Value&) {});
    fail("too few sources", [](py::Value& d) {
        auto& items = d["sources"].items();
        items.resize(39);
        std::set<std::string> ids;
        for (auto& s : items) ids.insert(s["id"].str());
        for (auto& e : d["feature_map"].values()) {
            py::Value kept = py::Value::array();
            for (auto& x : e["sources"].items())
                if (x.isStr() && ids.count(x.str())) kept.push(x);
            e.set("sources", kept);
            const py::Value* r = e.find("rationale");
            if (kept.items().empty() && !(r && r->truthy())) e.set("rationale", py::Value::string("No external source needed: test fixture."));
        }
    }, [](const py::Value&) { return std::string("minimum 40"); });
    fail("empty required field", [](py::Value& d) { src(d, 3)["limitations"] = py::Value::string("  "); },
         [&](const py::Value& d) { return idOf(d, 3) + ".limitations"; });
    fail("missing required field", [](py::Value& d) { src(d, 4).erase("decision"); },
         [&](const py::Value& d) { return idOf(d, 4) + ".decision"; });
    fail("duplicate id", [](py::Value& d) { src(d, 1)["id"] = src(d, 0)["id"]; }, [](const py::Value&) { return std::string("duplicate id"); });
    fail("bad id format", [](py::Value& d) { src(d, 2)["id"] = py::Value::string("X-2"); }, [](const py::Value&) { return std::string("X-2.id"); });
    fail("five digit id rejected", [](py::Value& d) { src(d, 2)["id"] = py::Value::string("S10000"); },
         [](const py::Value&) { return std::string("S10000.id"); });
    pass("four digit id accepted", [](py::Value& d) {
        const std::string old = src(d, 2)["id"].str();
        src(d, 2)["id"] = py::Value::string("S1999");
        renameInMap(d, old, "S1999");
    });
    fail("duplicate doi", [](py::Value& d) {
        std::vector<py::Value*> withDoi;
        for (auto& s : d["sources"].items())
            if (s["doi"].str() != "none") withDoi.push_back(&s);
        (*withDoi[1])["doi"] = (*withDoi[0])["doi"];
    }, [](const py::Value&) { return std::string("duplicate doi"); });
    fail("malformed doi", [](py::Value& d) {
        for (auto& s : d["sources"].items())
            if (s["doi"].str() != "none") {
                s["doi"] = py::Value::string("doi:10.1234");
                break;
            }
    }, [](const py::Value& d) {
        for (const auto& s : d["sources"].items())
            if (s["doi"].str() != "none") return s["id"].str() + ".doi";
        return std::string("?");
    });
    fail("url without scheme", [](py::Value& d) { src(d, 5)["url"] = py::Value::string("www.example.org/paper"); },
         [&](const py::Value& d) { return idOf(d, 5) + ".url"; });
    fail("url with whitespace", [](py::Value& d) { src(d, 6)["url"] = py::Value::string("https://example.org/a paper"); },
         [&](const py::Value& d) { return idOf(d, 6) + ".url"; });
    fail("bad access date", [](py::Value& d) { src(d, 7)["access_date"] = py::Value::string("30/11/2026"); },
         [&](const py::Value& d) { return idOf(d, 7) + ".access_date"; });
    fail("bad verification level", [](py::Value& d) { src(d, 8)["verification_level"] = py::Value::string("trust me"); },
         [&](const py::Value& d) { return idOf(d, 8) + ".verification_level"; });
    fail("bad category", [](py::Value& d) { src(d, 8)["category"] = py::Value::string("misc"); },
         [&](const py::Value& d) { return idOf(d, 8) + ".category"; });
    fail("uncovered feature", [](py::Value& d) { d["feature_map"].erase("MG-200"); }, [](const py::Value&) { return std::string("MG-200"); });
    fail("unknown feature key", [beyond](py::Value& d) {
        d["feature_map"].set(beyond, mapEntry({}, "No external source needed: x.", true));
    }, [beyond](const py::Value&) { return "feature_map." + beyond + ": unknown feature id" + notInLedger(); });
    fail("round3 informs without feature map entry", [](py::Value& d) { appendInform(d, 0, "MG-450"); },
         [](const py::Value&) { return std::string("MG-450"); });
    fail("round3 feature map without informs", [](py::Value& d) {
        d["feature_map"].set("MG-451", mapEntry({src(d, 0)["id"].str()}));
    }, [](const py::Value&) { return std::string("MG-451"); });
    fail("unknown feature in informs", [](py::Value& d) { appendInform(d, 0, "MG-136"); },
         [](const py::Value&) { return "unknown feature id MG-136" + notInLedger(); });
    fail("feature written with an extra zero in informs rejected", [](py::Value& d) { appendInform(d, 0, "MG-01140"); },
         [](const py::Value&) { return "unknown feature id MG-01140" + notInLedger(); });
    fail("feature that is a number in informs rejected", [](py::Value& d) { src(d, 0)["informs"].push(py::Value::integer(1140)); },
         [](const py::Value&) { return "unknown feature id 1140" + notInLedger(); });
    pass("round3 feature in informs accepted", [](py::Value& d) {
        appendInform(d, 0, "MG-580");
        d["feature_map"].set("MG-580", mapEntry({src(d, 0)["id"].str()}));
        threeCategories(d);
    });
    fail("feature after the last one of the ledger in informs rejected",
         [beyond](py::Value& d) { appendInform(d, 0, beyond); },
         [beyond](const py::Value&) { return "unknown feature id " + beyond + notInLedger(); });
    fail("feature in a gap of the ledger in informs rejected", [missing](py::Value& d) { appendInform(d, 0, missing); },
         [missing](const py::Value&) { return "unknown feature id " + missing + notInLedger(); });
    pass("late feature of the ledger in informs accepted", [](py::Value& d) {
        appendInform(d, 0, "MG-1140");
        if (!d["feature_map"].find("MG-1140")) d["feature_map"].set("MG-1140", mapEntry({}));
        d["feature_map"]["MG-1140"]["sources"].push(src(d, 0)["id"]);
    });
    pass("round6 feature in informs accepted", [](py::Value& d) {
        appendInform(d, 0, "MG-700");
        d["feature_map"].set("MG-700", mapEntry({src(d, 0)["id"].str()}));
        threeCategories(d);
    });
    pass("round4 feature in informs accepted", [](py::Value& d) {
        appendInform(d, 0, "MG-583");
        if (!d["feature_map"].find("MG-583")) d["feature_map"].set("MG-583", mapEntry({}));
        d["feature_map"]["MG-583"]["sources"].push(src(d, 0)["id"]);
        threeCategories(d);
    });
    {
        Case k{"four digit source id accepted", [](py::Value& d) { src(d, 0)["id"] = py::Value::string("S1999"); },
               "S1999.id: must match"};
        k.notIn = true;
        c.push_back(std::move(k));
    }
    fail("five digit source id rejected", [](py::Value& d) { src(d, 0)["id"] = py::Value::string("S12345"); },
         [](const py::Value&) { return std::string("must match"); });
    fail("round4 informs without feature map entry", [](py::Value& d) { appendInform(d, 0, "MG-590"); },
         [](const py::Value&) { return std::string("MG-590"); });
    fail("feature without source or rationale", [](py::Value& d) {
        d["feature_map"].set("MG-221", mapEntry({}, "seems fine", true));
    }, [](const py::Value&) { return std::string("MG-221"); });
    fail("feature references missing source", [](py::Value& d) { d["feature_map"]["MG-168"]["sources"].push(py::Value::string("S999")); },
         [](const py::Value&) { return std::string("S999"); });
    fail("informs inconsistent with map", [](py::Value& d) {
        const std::string sid = src(d, 0)["id"].str();
        const std::string fid = src(d, 0)["informs"].items()[0].str();
        py::Value& e = d["feature_map"][fid];
        py::Value kept = py::Value::array();
        for (auto& x : e["sources"].items())
            if (!(x.isStr() && x.str() == sid)) kept.push(x);
        e.set("sources", kept);
        if (kept.items().empty()) e.set("rationale", py::Value::string("No external source needed: fixture."));
    }, [](const py::Value&) { return std::string("inconsistent"); });
    fail("clearance claim in source", [](py::Value& d) {
        src(d, 9)["provenance_license"] = py::Value::string("Technique is cleared for use and safe.");
    }, [&](const py::Value& d) { return idOf(d, 9) + ".provenance_license"; });
    fail("wrong schema version", [](py::Value& d) { d["schema_version"] = py::Value::integer(3); },
         [](const py::Value&) { return std::string("schema_version"); });
    // Markdown drift (T014)
    {
        Case k{"register markdown in sync", [](py::Value&) {}, "", true, [](const std::string& md) { return md; }};
        c.push_back(std::move(k));
    }
    {
        const std::string sid = base["sources"].items()[10]["id"].str();
        Case k{"register markdown missing source", [](py::Value&) {}, "register.md: source " + sid + " missing", true,
               [sid](const std::string& md) { return notetext::replaceAll(md, "**" + sid + "**", "**removed**"); }};
        c.push_back(std::move(k));
    }
    {
        Case k{"register markdown unknown source", [](py::Value&) {}, "S9998", true,
               [](const std::string& md) { return md + "\n**S9998** invented entry\n"; }};
        c.push_back(std::move(k));
    }
    {
        Case k{"register markdown missing feature", [](py::Value&) {}, "MG-250", true,
               [](const std::string& md) { return notetext::replaceAll(md, "| MG-250 |", "| removed |"); }};
        c.push_back(std::move(k));
    }
    return c;
}

bool loadReal(const fs::path& root, py::Value* reg, std::string* md) {
    std::string err;
    auto r = sreg::loadRegister(root / pathFromUtf8(kResearchRel), &err);
    auto t = notetext::readUtf8(root / pathFromUtf8(kMarkdownRel), &err);
    if (!r || !t) return false;
    *reg = std::move(*r);
    *md = std::move(*t);
    return true;
}

int plant(const Context& ctx, const fs::path& out) {
    py::Value reg;
    std::string md;
    if (!loadReal(ctx.root, &reg, &md)) {
        std::cout << "ERROR cannot read the register or its Markdown view\n";
        return kExitError;
    }
    std::string err;
    const auto ledgerFeatures = readLedgerFeatures(ctx.root, &err);
    if (!ledgerFeatures) {
        std::cout << "ERROR cannot read the ledger: " << err << "\n";
        return kExitError;
    }
    int n = 0;
    for (auto& c : cases(reg, *ledgerFeatures)) {
        py::Value d = reg;
        c.mutate(d);
        const fs::path dir = out / notetext::caseDir(c.name);
        notetext::writeFile(dir, "sources.json", py::dumps(d, 2, true));
        if (c.withMd) notetext::writeFile(dir, "register.md", c.md(md));
        notetext::writeFile(dir, "args.json",
                        c.withMd ? R"(["--file", "{case}/sources.json", "--register", "{case}/register.md"])" "\n"
                                 : R"(["--file", "{case}/sources.json"])" "\n");
        ++n;
    }
    notetext::writeFile(out / "invalid_json", "sources.json", "{not json");
    notetext::writeFile(out / "invalid_json", "args.json", R"(["--file", "{case}/sources.json"])" "\n");
    notetext::writeFile(out / "missing_file", "args.json", R"(["--file", "{case}/nope.json"])" "\n");
    ++n;
    std::cout << "research register plant: " << (n + 1) << " cases written\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (auto out = notetext::option(ctx.args, "--plant")) return plant(ctx, pathFromUtf8(*out));
    return runCheck(ctx);
}

void selfTest(Cases& cs, const Context& ctx) {
    int total = 0, passed = 0;
    auto record = [&](const std::string& name, bool ok, const std::string& why) {
        ++total;
        passed += ok ? 1 : 0;
        cs.expect(name, ok, why);
    };
    // committed register (the former test_committed_register_passes)
    {
        Context live;
        live.root = ctx.root;
        const auto o = runCaptured(run, live);
        record("committed register passes", o.exit == kExitOk && o.contains("165/165 features covered"),
               "exit " + std::to_string(o.exit));
        for (const auto& l : o.lines)
            if (startsWith(l, "OK: ")) std::cout << "research register: " << l << "\n";
    }
    py::Value reg;
    std::string md;
    if (!loadReal(ctx.root, &reg, &md)) {
        record("inputs", false, "cannot read the register or its Markdown view");
        return;
    }
    record("register has >= 40 sources", reg["sources"].items().size() >= 40, "fewer than 40 sources");
    std::string ledgerError;
    const auto ledgerFeatures = readLedgerFeatures(ctx.root, &ledgerError);
    if (!ledgerFeatures) {
        record("ledger", false, "cannot read the ledger: " + ledgerError);
        return;
    }
    const Scope sc(*ledgerFeatures);
    for (auto& c : cases(reg, *ledgerFeatures)) {
        py::Value d = reg;
        std::string why;
        bool ok = false;
        try {
            c.mutate(d);
            std::string mdText;
            if (c.withMd) mdText = c.md(md);
            const auto r = evaluate(d, c.withMd ? &mdText : nullptr, sc);
            const bool has = regutil::anyContains(r.lines, c.needle);
            if (c.notIn) ok = !has;
            else if (c.needle.empty()) ok = r.exit == kExitOk;
            else ok = r.exit == kExitDefects && has;
            why = "exit " + std::to_string(r.exit) + (r.lines.empty() ? std::string() : ", first line: " + r.lines[0]);
        } catch (const std::exception& e) {
            why = std::string("exception: ") + e.what();
        }
        record(c.name, ok, why);
    }
    // missing file and invalid JSON exit 2
    {
        TempTree t("rr");
        Context m;
        m.root = ctx.root;
        m.args = {"--file", utf8(t.root() / "nope.json")};
        record("missing file exit 2", runCaptured(run, m).exit == kExitError, "expected exit 2");
        t.write("bad.json", "{not json");
        m.args = {"--file", utf8(t.root() / "bad.json")};
        const auto o = runCaptured(run, m);
        record("invalid json exit 2", o.exit == kExitError && o.contains("ERROR"), "expected exit 2 with ERROR");
    }
    // a ledger that cannot be used stops the check and is named
    {
        TempTree t("rr-ledger");
        Context planted;
        planted.root = t.root();
        planted.args = {"--file", utf8(ctx.root / pathFromUtf8(kResearchRel))};
        auto stops = [&](const std::string& name) {
            const auto o = runCaptured(run, planted);
            record(name, o.exit == kExitError && o.contains("ERROR cannot read") && o.contains("ledger.json"),
                   "expected exit 2 that names the ledger, got exit " + std::to_string(o.exit));
        };
        stops("missing ledger exit 2");
        t.write(kLedgerRel, "{not json");
        stops("damaged ledger exit 2");
        t.write(kLedgerRel, R"({"features": [{"id": "MG-001"}]})");
        stops("ledger without a feature of the register exit 2");
        t.write(kLedgerRel, R"({"features": [{"id": "MG-1140", "state": "pending"}, {"id": "MG-302", "state": "blocked"},
            {"id": "MG-137", "state": "pass"}, {"id": "MG-136", "state": "pass"}, {"id": "MG-01141", "state": "pass"}]})");
        std::string error;
        const auto found = readLedgerFeatures(t.root(), &error);
        record("every state counts, from MG-137 on", found && *found == std::set<int>{137, 302, 1140},
               "expected exactly MG-137, MG-302 and MG-1140 " + error);
    }
    std::cout << "research register selftest: " << passed << "/" << total << " cases passed\n";
}

}  // namespace

MG_REPO_CHECK(research_register, "research-register", "research source register structure (MG-140)", run, selfTest);

}  // namespace mg::repo_check
