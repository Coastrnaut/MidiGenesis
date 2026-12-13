// research-review (CTest research.review_gate, research.review_gate_negative; MG-316; MG-854): the Round 3
// research review gate, ported from scripts/research_review_check.py with the same rules, ERROR lines, summary and exit
// codes; its negative suite (tests/scripts/test_research_review_check.py) is the self-test.
//   mg_repo_check research-review [--sources PATH] [--review PATH] [--plan PATH] [--root DIR]
//   mg_repo_check research-review --self-test | --plant DIR
// Checks the Round 3 part of the source register (ids S300 and above) against
// docs/lab/engineering/research/studio-research-notes.md and the section-3 evidence table of the archived Round 3
// plan: count, fields, inventory, cocreation, plan-source, decision, sections, clearance (see the former docstring).
// Exit 0 ok, 1 violations (one 'ERROR <rule>: ...' line each), 2 unreadable input.
#include <functional>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/register_util.h"

namespace mg::repo_check {
namespace {

using notetext::startsWith;
using regutil::Ordered;

const char* kSourcesRel = "tools/repo_check/data/research";
const char* kReviewRel = "docs/lab/engineering/research/studio-research-notes.md";
const char* kPlanRel = "docs/lab/engineering/rounds/archive/autocreator-round3.md";
constexpr std::size_t kMinVerified = 40;
constexpr std::size_t kMinCocreation = 5;
constexpr int kPlanRows = 13;
const char* kUnverified = "bibliographic record";
const std::set<std::string> kCocreationLevels = {"full text", "abstract", "publisher page"};
const std::vector<std::string> kHeadings = {"Scope and method", "Source inventory", "URL equivalences",
                                            "Primary music co-creation studies", "Decision map", "Limitations",
                                            "Contradicting evidence", "Independent review findings"};
const std::vector<std::string> kForbidden = {"cleared for use", "does not infringe", "non-infringing", "legally cleared",
                                             "royalty-free guarantee"};

std::string normUrl(const std::string& u0) {
    std::string u = py::strip(u0);
    if (const auto h = u.find('#'); h != std::string::npos) u = u.substr(0, h);
    static const std::regex scheme(R"(^https?://)", std::regex::icase), www(R"(^www\.)", std::regex::icase);
    u = std::regex_replace(u, scheme, "", std::regex_constants::format_first_only);
    u = std::regex_replace(u, www, "", std::regex_constants::format_first_only);
    return py::lowerAscii(notetext::rstripChars(u, "/"));
}

// sections(): '## ' heading -> lines up to the next heading, in first-insertion order (a repeated heading keeps its
// first position and its last body, like dict assignment).
using Sections = std::vector<std::pair<std::string, std::vector<std::string>>>;
Sections sections(const std::string& text) {
    const auto lines = notetext::splitNl(notetext::replaceAll(text, "\r\n", "\n"));
    static const std::regex head(R"(^## (.+?)\s*$)");
    std::vector<std::pair<std::size_t, std::string>> heads;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::smatch m;
        if (std::regex_match(lines[i], m, head)) heads.push_back({i, py::strip(m[1].str())});
    }
    Sections out;
    for (std::size_t k = 0; k < heads.size(); ++k) {
        const std::size_t end = k + 1 < heads.size() ? heads[k + 1].first : lines.size();
        std::vector<std::string> body(lines.begin() + static_cast<std::ptrdiff_t>(heads[k].first + 1),
                                      lines.begin() + static_cast<std::ptrdiff_t>(end));
        bool found = false;
        for (auto& [name, b] : out)
            if (name == heads[k].second) {
                b = body;
                found = true;
            }
        if (!found) out.push_back({heads[k].second, body});
    }
    return out;
}

const std::vector<std::string>& section(const Sections& s, const std::string& name) {
    static const std::vector<std::string> none;
    for (const auto& [n, b] : s)
        if (n == name) return b;
    return none;
}
bool hasSection(const Sections& s, const std::string& name) {
    for (const auto& [n, b] : s)
        if (n == name) return true;
    return false;
}

// Rows of the first Markdown table in lines (header and separator removed).
std::vector<std::vector<std::string>> table(const std::vector<std::string>& lines) {
    std::vector<std::vector<std::string>> rows;
    bool started = false;
    for (const auto& ln : lines) {
        if (startsWith(ln, "|")) {
            started = true;
            rows.push_back(notetext::cells(ln));
        } else if (started) {
            break;
        }
    }
    if (rows.size() < 2) return {};
    return std::vector<std::vector<std::string>>(rows.begin() + 2, rows.end());
}

const std::regex& urlRe() {
    static const std::regex re(R"(\((https?://[^)\s]+)\))");
    return re;
}

std::optional<std::vector<std::vector<std::string>>> planUrls(const std::string& plan) {
    const auto sec = sections(plan);
    for (const auto& [k, body] : sec)
        if (startsWith(k, "3.")) {
            std::vector<std::vector<std::string>> out;
            for (const auto& r : table(body)) out.push_back(notetext::findall(urlRe(), r[0]));
            return out;
        }
    return std::nullopt;
}

std::string getStr(const py::Value& s, const char* k) {
    const py::Value* v = s.find(k);
    return v ? py::str(*v) : std::string("None");
}
bool textField(const py::Value& s, const char* k) {
    const py::Value* v = s.find(k);
    return v && v->isStr() && !py::strip(v->str()).empty();
}

struct Result {
    std::vector<std::string> errs;
    std::string summary;
};

Result check(const py::Value& data, const std::string& review, const std::string& plan) {
    static const std::regex sid4(R"(^S\d{3,4}$)"), sidFull(R"(S\d{3,4})"), dateRe(R"(^\d{4}-\d{2}-\d{2}$)"),
        sidRe(R"(\bS(\d{3,4})\b)"), mgRe(R"(\bMG-(\d{3})\b)"), decRe(R"(^D-([3-6])(\d{2})$)"), finding(R"(R-\d{2})");
    std::vector<std::string> errs;
    Ordered<const py::Value*> r3;
    if (data.isObj())
        if (const py::Value* list = data.find("sources"); list && list->isArr())
            for (const auto& s : list->items()) {
                if (!s.isObj()) continue;
                const py::Value* id = s.find("id");
                if (!(id && id->isStr() && regutil::matchDollar(sid4, id->str()))) continue;
                if (std::stoll(id->str().substr(1)) >= 300) r3[id->str()] = &s;
            }
    std::map<std::string, const py::Value*> sorted;
    for (const auto& k : r3.keys()) sorted[k] = r3.at(k);
    std::vector<std::string> verified;
    for (const auto& k : r3.keys())
        if (getStr(*r3.at(k), "verification_level") != kUnverified || !r3.at(k)->find("verification_level") ||
            !(*r3.at(k))["verification_level"].isStr())
            verified.push_back(k);

    for (const auto& [k, s] : sorted) {
        for (const char* f : {"url", "access_date", "locator", "verification_level", "limitations"})
            if (!textField(*s, f)) errs.push_back("ERROR fields: " + k + "." + f + " missing or empty");
        const py::Value* ad = s->find("access_date");
        if (ad && ad->isStr() && !regutil::matchDollar(dateRe, ad->str()))
            errs.push_back("ERROR fields: " + k + ".access_date not YYYY-MM-DD");
    }
    if (verified.size() < kMinVerified)
        errs.push_back("ERROR count: " + std::to_string(verified.size()) + " verified Round 3 sources, minimum " +
                       std::to_string(kMinVerified));
    std::set<std::string> unique;
    for (const auto& k : verified)
        if (const py::Value* u = r3.at(k)->find("url"); u && u->isStr()) unique.insert(normUrl(u->str()));
    if (unique.size() < kMinVerified)
        errs.push_back("ERROR count: " + std::to_string(unique.size()) + " distinct verified Round 3 URLs, minimum " +
                       std::to_string(kMinVerified));

    const auto sec = sections(review);
    for (const auto& h : kHeadings)
        if (!hasSection(sec, h)) errs.push_back("ERROR sections: heading '## " + h + "' missing");

    std::map<std::string, std::string> inv;
    for (const auto& r : table(section(sec, "Source inventory")))
        if (!r.empty() && std::regex_match(r[0], sidFull) && r.size() >= 3) inv[r[0]] = r[2];
    for (const auto& [k, s] : sorted)
        if (!inv.count(k)) errs.push_back("ERROR inventory: " + k + " not listed in the review inventory");
    for (const auto& [k, lvl] : inv)
        if (!r3.contains(k)) errs.push_back("ERROR inventory: " + k + " listed but not a Round 3 source");
    for (const auto& [k, lvl] : inv) {
        if (!r3.contains(k)) continue;
        const py::Value* v = r3.at(k)->find("verification_level");
        if (!(v && v->isStr() && v->str() == lvl))
            errs.push_back("ERROR inventory: " + k + " level '" + lvl + "' differs from register '" +
                           getStr(*r3.at(k), "verification_level") + "'");
    }

    std::set<std::string> co;
    for (const auto& r : table(section(sec, "Primary music co-creation studies"))) {
        if (r.empty() || !std::regex_match(r[0], sidFull)) continue;
        const std::string& sid = r[0];
        const py::Value* lvl = r3.contains(sid) ? r3.at(sid)->find("verification_level") : nullptr;
        if (!r3.contains(sid)) {
            errs.push_back("ERROR cocreation: " + sid + " is not a Round 3 source");
        } else if (!(lvl && lvl->isStr() && kCocreationLevels.count(lvl->str()))) {
            errs.push_back("ERROR cocreation: " + sid + " level '" + getStr(*r3.at(sid), "verification_level") +
                           "' not full text/abstract/publisher page");
        } else if (r.size() < 4 || r[1].empty() || r[2].empty() || r[3].empty()) {
            errs.push_back("ERROR cocreation: " + sid + " needs design, population and support columns");
        } else {
            co.insert(sid);
        }
    }
    if (co.size() < kMinCocreation)
        errs.push_back("ERROR cocreation: " + std::to_string(co.size()) + " primary co-creation studies, minimum " +
                       std::to_string(kMinCocreation));

    std::map<std::string, std::string> known;
    for (const auto& k : r3.keys()) {
        const py::Value& s = *r3.at(k);
        if (const py::Value* u = s.find("url"); u && u->isStr()) known[normUrl(u->str())] = k;
        if (const py::Value* d = s.find("doi"); d && d->isStr() && startsWith(d->str(), "10."))
            known[normUrl("https://doi.org/" + d->str())] = k;
    }
    for (const auto& r : table(section(sec, "URL equivalences"))) {
        if (r.size() < 3) continue;
        auto u = notetext::findall(urlRe(), r[0]);
        if (u.empty()) u.push_back(notetext::stripChars(r[0], "<>` "));
        const std::string& sid = r[1];
        if (!r3.contains(sid)) errs.push_back("ERROR plan-source: equivalence for " + u[0] + " points at unknown " + sid);
        else if (r[2].empty()) errs.push_back("ERROR plan-source: equivalence for " + u[0] + " has no reason");
        else known[normUrl(u[0])] = sid;
    }
    auto rows = planUrls(plan);
    int matched = 0;
    if (!rows || static_cast<int>(rows->size()) != kPlanRows)
        errs.push_back("ERROR plan-source: section-3 table not found or not " + std::to_string(kPlanRows) + " rows in the plan");
    if (rows)
        for (std::size_t i = 0; i < rows->size(); ++i) {
            bool miss = false;
            for (const auto& u : (*rows)[i])
                if (!known.count(normUrl(u))) {
                    miss = true;
                    errs.push_back("ERROR plan-source: row " + std::to_string(i + 1) + " source " + u + " not in the Round 3 register");
                }
            matched += !miss && !(*rows)[i].empty() ? 1 : 0;
        }

    std::set<std::string> seen, secs;
    for (const auto& r : table(section(sec, "Decision map"))) {
        if (r.empty() || !startsWith(r[0], "D-")) continue;
        const std::string& did = r[0];
        std::smatch m;
        if (!std::regex_search(did, m, decRe) || !regutil::matchDollar(decRe, did)) {
            errs.push_back("ERROR decision: bad id '" + did + "'");
            continue;
        }
        if (seen.count(did)) errs.push_back("ERROR decision: duplicate " + did);
        seen.insert(did);
        secs.insert(m[1].str());
        if (r.size() < 5) {
            errs.push_back("ERROR decision: " + did + " needs decision, sources, hypothesis, owners");
            continue;
        }
        const std::string &stmt = r[1], &src = r[2], &hyp = r[3], &own = r[4];
        std::vector<std::string> sids;
        for (const auto& x : notetext::findall(sidRe, src)) sids.push_back("S" + x);
        if (stmt.empty()) errs.push_back("ERROR decision: " + did + " empty decision");
        if (sids.empty()) errs.push_back("ERROR decision: " + did + " has no source");
        for (const auto& x : sids)
            if (!r3.contains(x)) errs.push_back("ERROR decision: " + did + " cites " + x + ", not a Round 3 source");
        if (py::cpLen(hyp) < 15) errs.push_back("ERROR decision: " + did + " test hypothesis missing");
        std::vector<long long> owners;
        for (const auto& x : notetext::findall(mgRe, own)) owners.push_back(std::stoll(x));
        if (owners.empty()) errs.push_back("ERROR decision: " + did + " has no owning feature");
        for (long long o : owners)
            if (!(302 <= o && o <= 581))
                errs.push_back("ERROR decision: " + did + " owner MG-" + regutil::pad3(o) + " outside MG-302..MG-581");
    }
    for (const char* s : {"3", "4", "5", "6"})
        if (!secs.count(s)) errs.push_back(std::string("ERROR decision: no decision for plan section ") + s);
    for (int n = 1; n <= kPlanRows; ++n) {
        const std::string id = "D-3" + std::string(n < 10 ? "0" : "") + std::to_string(n);
        if (!seen.count(id))
            errs.push_back("ERROR decision: " + id + " (section-3 table row " + std::to_string(n) + ") missing");
    }

    std::vector<std::vector<std::string>> findings;
    for (const auto& r : table(section(sec, "Independent review findings")))
        if (!r.empty() && std::regex_match(r[0], finding)) findings.push_back(r);
    if (findings.empty()) errs.push_back("ERROR sections: independent review has no R-nn finding rows");
    for (const auto& r : findings) {
        if (r.size() < 5 || r[1].empty() || r[2].empty() || r[3].empty() || r[4].empty()) {
            errs.push_back("ERROR sections: finding " + r[0] + " needs sources, issue, severity, resolution");
        } else {
            const std::string sev = py::lowerAscii(r[3]);
            if (sev != "high" && sev != "medium" && sev != "low")
                errs.push_back("ERROR sections: finding " + r[0] + " severity '" + r[3] + "' not high/medium/low");
        }
    }

    const std::string low = py::lowerAscii(review);
    for (const auto& p : kForbidden)
        if (low.find(p) != std::string::npos) errs.push_back("ERROR clearance: review contains '" + p + "'");
    for (const auto& [k, s] : sorted) {
        const std::string blob = py::lowerAscii(py::dumps(*s, -1, false));
        for (const auto& p : kForbidden)
            if (blob.find(p) != std::string::npos) errs.push_back("ERROR clearance: " + k + " contains '" + p + "'");
    }

    Result res;
    res.summary = "research review: " + std::to_string(verified.size()) + " verified Round 3 sources (" +
                  std::to_string(unique.size()) + " distinct URLs, >=" + std::to_string(kMinVerified) + "), " +
                  std::to_string(co.size()) + " co-creation studies (>=" + std::to_string(kMinCocreation) + "), " +
                  std::to_string(matched) + "/" + std::to_string(kPlanRows) + " plan sources, " + std::to_string(seen.size()) +
                  " decisions mapped, " + std::to_string(findings.size()) + " review findings, " + std::to_string(errs.size()) +
                  " defects";
    res.errs = std::move(errs);
    return res;
}

struct Inputs {
    py::Value sources;
    std::string review, plan;
};

std::optional<Inputs> load(const fs::path& sources, const fs::path& review, const fs::path& plan, std::string* err) {
    Inputs in;
    auto s = sreg::loadRegister(sources, err);
    if (!s) return std::nullopt;
    in.sources = std::move(*s);
    auto r = notetext::readUtf8(review, err);
    if (!r) return std::nullopt;
    auto p = notetext::readUtf8(plan, err);
    if (!p) return std::nullopt;
    in.review = notetext::notePart(*r, "MG-316");
    in.plan = std::move(*p);
    return in;
}

// ---- planted cases (the former tests/scripts/test_research_review_check.py) ----

struct Case {
    std::string name, rule;
    Inputs in;
    bool valid = true;  // the edit applied (the old suite asserted this)
};

std::vector<py::Value*> newSources(py::Value& d) {
    std::vector<py::Value*> out;
    for (auto& s : d["sources"].items())
        if (std::stoll(s["id"].str().substr(1)) >= 300) out.push_back(&s);
    return out;
}

std::vector<Case> cases(const Inputs& base) {
    std::vector<Case> c;
    auto mutSources = [&](std::string name, std::string rule, const std::function<void(py::Value&)>& fn) {
        Inputs in = base;
        fn(in.sources);
        c.push_back({std::move(name), std::move(rule), std::move(in)});
    };
    auto reviewEdit = [&](std::string name, std::string rule, const std::string& old, const std::string& neu) {
        Inputs in = base;
        const bool ok = base.review.find(old) != std::string::npos;
        in.review = notetext::replaceFirst(base.review, old, neu);
        c.push_back({std::move(name), std::move(rule), std::move(in), ok});
    };
    auto dropRows = [&](std::string name, std::string rule, const std::vector<std::string>& prefixes) {
        Inputs in = base;
        const auto lines = notetext::splitNl(base.review);
        std::vector<std::string> kept;
        for (const auto& ln : lines) {
            bool drop = false;
            for (const auto& p : prefixes) drop = drop || startsWith(ln, p);
            if (!drop) kept.push_back(ln);
        }
        const bool ok = kept.size() < lines.size();
        in.review = notetext::join(kept, "\n");
        c.push_back({std::move(name), std::move(rule), std::move(in), ok});
    };
    mutSources("limit missing", "fields",
               [](py::Value& d) { (*newSources(d)[0])["limitations"] = py::Value::string(""); });
    mutSources("access date malformed", "fields",
               [](py::Value& d) { (*newSources(d)[0])["access_date"] = py::Value::string("30/11/2026"); });
    mutSources("fewer than 40 verified", "count", [](py::Value& d) {
        auto r = newSources(d);
        for (std::size_t i = 39; i < r.size(); ++i) (*r[i])["verification_level"] = py::Value::string("bibliographic record");
    });
    mutSources("duplicate URLs inflate count", "count", [](py::Value& d) {
        auto r = newSources(d);
        const py::Value url = (*r[0])["url"];
        for (std::size_t i = 30; i < r.size(); ++i) (*r[i])["url"] = url;
    });
    mutSources("plan source removed (DPAPI)", "plan-source", [](py::Value& d) {
        auto& items = d["sources"].items();
        std::vector<py::Value> kept;
        for (auto& s : items) {
            const py::Value* u = s.find("url");
            if (!(u && u->isStr() && u->str().find("cryptprotectdata") != std::string::npos)) kept.push_back(s);
        }
        items = std::move(kept);
    });
    mutSources("clearance wording in a source", "clearance", [](py::Value& d) {
        py::Value& s = *newSources(d)[0];
        s["claim"] = py::Value::string(s["claim"].str() + " This asset is cleared for use.");
    });
    mutSources("co-creation study only bibliographic", "cocreation", [](py::Value& d) {
        for (auto& s : d["sources"].items())
            if (s["id"].str() == "S326") {
                s["verification_level"] = py::Value::string("bibliographic record");
                break;
            }
    });
    dropRows("decision row D-306 missing", "decision", {"| D-306 |"});
    dropRows("no section-6 decision", "decision", {"| D-6"});
    reviewEdit("decision cites unknown source", "decision", "| S310, S311, S312 | Start, revise", "| S310, S9999 | Start, revise");
    reviewEdit("decision owner out of range", "decision", "| MG-304, MG-459, MG-486 |", "| MG-120 |");
    reviewEdit("decision without hypothesis", "decision",
               "| S453, S465 | The piano roll builds and runs on the Qt 6.5 baseline without QRhi headers; the render ADR lists "
               "the supported Qt matrix |",
               "| S453, S465 | tbd |");
    dropRows("inventory row missing", "inventory", {"| S450 | QPainter"});
    reviewEdit("inventory level differs", "inventory", "Music Var... | full text |", "Music Var... | abstract |");
    dropRows("too few co-creation rows", "cocreation",
             {"| S326 | Post-contest", "| S327 | Needfinding", "| S328 | Qualitative", "| S329 | Iterative", "| S330 | Exploratory"});
    dropRows("equivalence removed", "plan-source", {"| (https://research.google/"});
    reviewEdit("heading missing", "sections", "## Contradicting evidence", "## Other evidence");
    reviewEdit("review finding with bad severity", "sections", "| Windows contrast-themes page registered twice | low |",
               "| Windows contrast-themes page registered twice | trivial |");
    dropRows("no review findings", "sections", {"| R-"});
    reviewEdit("clearance wording in review", "clearance", "## Limitations\n", "## Limitations\n\nAll assets are non-infringing.\n");
    return c;
}

std::optional<Inputs> loadReal(const fs::path& root, std::string* err) {
    return load(root / pathFromUtf8(kSourcesRel), root / pathFromUtf8(kReviewRel), root / pathFromUtf8(kPlanRel), err);
}

void writeCase(const fs::path& dir, const Inputs& in) {
    notetext::writeFile(dir, "sources.json", py::dumps(in.sources, 2, false));
    notetext::writeFile(dir, "research-review.md", in.review);
    notetext::writeFile(dir, "plan.md", in.plan);
    notetext::writeFile(dir, "args.json",
                    R"(["--sources", "{case}/sources.json", "--review", "{case}/research-review.md", "--plan", "{case}/plan.md"])"
                    "\n");
}

int plant(const Context& ctx, const fs::path& out) {
    std::string err;
    auto base = loadReal(ctx.root, &err);
    if (!base) {
        std::cout << "ERROR input: " << err << "\n";
        return kExitError;
    }
    writeCase(out / "clean_copy", *base);
    int n = 1;
    for (const auto& c : cases(*base)) {
        writeCase(out / notetext::caseDir(c.name), c.in);
        ++n;
    }
    notetext::writeFile(out / "missing_review", "args.json",
                    R"(["--review", "{case}/nope.md"])"
                    "\n");
    std::cout << "research review plant: " << (n + 1) << " cases written\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (auto out = notetext::option(ctx.args, "--plant")) return plant(ctx, pathFromUtf8(*out));
    auto opt = [&](const char* name, const char* rel) {
        const auto v = notetext::option(ctx.args, name);
        return v ? pathFromUtf8(*v) : ctx.root / pathFromUtf8(rel);
    };
    std::string err;
    auto in = load(opt("--sources", kSourcesRel), opt("--review", kReviewRel), opt("--plan", kPlanRel), &err);
    if (!in) {
        std::cout << "ERROR input: " << err << "\n";
        return kExitError;
    }
    const auto res = check(in->sources, in->review, in->plan);
    for (const auto& e : res.errs) std::cout << e << "\n";
    std::cout << res.summary << "\n";
    return res.errs.empty() ? kExitOk : kExitDefects;
}

void selfTest(Cases& cs, const Context& ctx) {
    std::string err;
    auto base = loadReal(ctx.root, &err);
    if (!base) {
        cs.expect("inputs", false, err);
        return;
    }
    std::vector<std::string> failures;
    const auto committed = check(base->sources, base->review, base->plan);
    if (!committed.errs.empty()) {
        std::string first;
        for (std::size_t i = 0; i < committed.errs.size() && i < 3; ++i) first += (i ? "; " : "") + committed.errs[i];
        failures.push_back("committed inputs fail: " + first);
    }
    const auto all = cases(*base);
    for (const auto& c : all) {
        if (!c.valid) {
            failures.push_back(c.name + ": the planted edit no longer applies to the committed review");
            continue;
        }
        const auto res = check(c.in.sources, c.in.review, c.in.plan);
        bool hit = false;
        for (const auto& e : res.errs) hit = hit || startsWith(e, "ERROR " + c.rule);
        if (!hit) failures.push_back(c.name + ": expected ERROR " + c.rule + ", got " + (res.errs.empty() ? "none" : res.errs[0]));
    }
    for (const auto& f : failures) std::cout << "FAIL " << f << "\n";
    std::size_t notCommitted = 0;
    for (const auto& f : failures) notCommitted += startsWith(f, "committed") ? 0 : 1;
    std::cout << "research review negative: " << (all.size() - notCommitted) << "/" << all.size() << " mutations rejected, "
              << failures.size() << " failures\n";
    cs.expect("planted", failures.empty(), "see FAIL lines");
    cs.expect("count", all.size() == 20, "expected 20 planted cases");
}

}  // namespace

MG_REPO_CHECK(research_review, "research-review", "Round 3 research review gate (MG-316)", run, selfTest);

}  // namespace mg::repo_check
