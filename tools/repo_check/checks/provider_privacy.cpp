// provider-privacy (CTest governance.provider_privacy, governance.provider_privacy_negative): MG-495 provider privacy
// notice and review. Port of scripts/provider_privacy_check.py (MG-848, R6-272) with the same rules and messages; the
// negative cases are those of the former tests/scripts/test_provider_privacy_check.py.
//   mg_repo_check provider-privacy [--root DIR] [--self-test] [--plant DIR]
// Reads docs/guides/provider-privacy-notice.md, docs/lab/engineering/rounds/round3/research/provider-privacy-review.md
// and the research register (docs/lab/engineering/research/register/, one file per entry; a legacy sources.json is
// read too). Rejects missing notice/review sections, provider sections lacking a labelled part or an explicit
// "unknown", missing per-provider source IDs, an offline section without "no provider", a missing check date, blanket
// privacy or retention claims unless the same line cites a register source informing MG-495 and attributes the words
// to the provider (the review's `## Forbidden claims` section is exempt), cited IDs missing from the register, fewer
// than 4 data-recipient rows, follow-ups without an owning MG feature or not marked "not changed in MG-495", a missing
// review marker sentence, and e-mail addresses, user-profile paths and key-shaped text in either document.
// Exit 0 OK, 1 defects (one 'ERROR <file>: ...' line each), 2 unreadable input.
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/gov_text.h"

namespace mg::repo_check {
namespace {

constexpr const char* kFeature = "MG-495";
constexpr const char* kNotice = "docs/guides/provider-privacy-notice.md";
constexpr const char* kReview = "docs/lab/engineering/rounds/round3/research/provider-privacy-review.md";
constexpr const char* kReg = "docs/lab/engineering/research/register";
constexpr const char* kCheckDate = "2026-11-30";
const char* const kNoticeSections[] = {"## Before you enable a provider", "## Claude (Anthropic API)",
                                       "## Local server on this computer (LM Studio and Qwen example)",
                                       "## Approved server on another computer", "## Offline native algorithms",
                                       "## Sources and check date"};
const std::vector<std::pair<std::string, std::vector<std::string>>> kProviderSections = {
    {"## Claude (Anthropic API)", {"S414", "S415", "S416"}},
    {"## Local server on this computer (LM Studio and Qwen example)", {"S417", "S418", "S419"}},
    {"## Approved server on another computer", {"S418"}},
};
const char* const kLabels[] = {"**Recipient:**", "**What is sent:**", "**What is never sent:**",
                               "**What the provider says:**", "**What MidiGenesis does not know:**",
                               "**What you can do:**"};
const char* const kReviewSections[] = {"## Scope and non-goals", "## Divergence", "## Sources", "## Method",
                                       "## Data recipients", "## Findings", "## Follow-ups", "## Forbidden claims",
                                       "## Limitations", "## Evidence status"};
constexpr const char* kExempt = "## Forbidden claims";
constexpr const char* kMarker =
    "No statement in this review is observed provider behaviour; all provider facts are the providers' own statements.";
// The blanket phrase list (also copied verbatim into scripts/guide_facts_check.py until MG-849 ports it).
const char* const kBlanket[] = {
    "zero retention", "zero data retention", "zero-retention", "zero-data-retention", "never stored", "never retained",
    "never logged", "never kept", "never saved", "fully private", "completely private", "100% private",
    "totally private", "entirely private", "private by design", "guaranteed privacy", "privacy guaranteed",
    "guaranteed private", "no data leaves", "no data ever leaves", "nothing leaves", "never leaves",
    "nothing is stored", "nothing is retained", "nothing is kept", "stays on this computer", "stay on this computer",
    "stays on your computer", "stay on your computer", "stays local", "stay local", "stays on the device",
    "stay on the device", "not used for training"};

const std::regex& attribRe() {
    static const std::regex re(R"(\b(states?|stated|says|said|calls|according to|describes|documents)\b|")",
                               std::regex::icase);
    return re;
}
const std::regex& srcRe() {
    static const std::regex re(R"(\bS(\d{3})\b)");
    return re;
}
const std::regex& emailRe() {
    static const std::regex re(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,})");
    return re;
}
const std::regex& profileRe() {  // split like the script so the pattern text itself names no profile folder
    static const std::regex re(std::string(R"([A-Za-z]:[\\/])") + "[Uu]" + R"(sers[\\/]|/)" + "ho" + R"(me/[a-z]|/)" +
                               "Us" + R"(ers/[A-Za-z])");
    return re;
}
const std::regex& keyRe() {
    static const std::regex re(std::string("sk") + R"(-ant-[A-Za-z0-9]{3,}-[A-Za-z0-9_-]{20,})");
    return re;
}

using Register = std::map<std::string, py::Value>;

std::set<std::string> sourceIds(const std::string& text) {
    std::set<std::string> ids;
    for (std::sregex_iterator it(text.begin(), text.end(), srcRe()), end; it != end; ++it) ids.insert("S" + (*it)[1].str());
    return ids;
}

std::vector<std::string> sourceIdList(const std::string& text) {
    std::vector<std::string> ids;
    for (std::sregex_iterator it(text.begin(), text.end(), srcRe()), end; it != end; ++it) ids.push_back("S" + (*it)[1].str());
    return ids;
}

bool informs(const Register& reg, const std::string& sid) {
    const auto it = reg.find(sid);
    if (it == reg.end() || !it->second.truthy()) return false;
    const py::Value* inf = it->second.find("informs");
    if (!inf || !inf->truthy()) return false;
    if (inf->isStr()) return inf->str().find(kFeature) != std::string::npos;
    if (inf->isArr())
        for (const auto& v : inf->items())
            if (v.isStr() && v.str() == kFeature) return true;
    return false;
}

std::map<std::string, std::string> sections(const std::string& text) {
    std::map<std::string, std::vector<std::string>> out;
    std::string cur;
    bool have = false;
    for (const auto& ln : splitLines(text)) {
        if (ln.rfind("## ", 0) == 0) {
            cur = py::strip(ln);
            out[cur].clear();
            have = true;
            continue;
        }
        if (have) out[cur].push_back(ln);
    }
    std::map<std::string, std::string> joined;
    for (const auto& [k, v] : out) joined[k] = gov::joinLines(v);
    return joined;
}

std::vector<std::string> blanketErrors(const std::string& text, const std::string& where, const Register& reg,
                                       const char* exempt) {
    std::vector<std::string> errs;
    bool skip = false;
    for (const auto& ln : splitLines(text)) {
        if (ln.rfind("## ", 0) == 0) skip = exempt && py::strip(ln) == exempt;
        if (skip) continue;
        const std::string low = gov::lowerAscii(ln);
        const char* first = nullptr;
        for (const char* p : kBlanket)
            if (low.find(p) != std::string::npos) {
                first = p;
                break;
            }
        if (!first) continue;
        bool cited = false;
        for (const auto& s : sourceIdList(ln)) cited = cited || informs(reg, s);
        if (cited && std::regex_search(ln, attribRe())) continue;
        errs.push_back("ERROR " + where + ": blanket claim '" + first +
                       "' without an attributed provider statement and source ID: " + py::cpPrefix(py::strip(ln), 140));
    }
    return errs;
}

std::vector<std::string> commonErrors(const std::string& text, const std::string& where, const Register& reg) {
    std::vector<std::string> errs;
    for (const auto& sid : sourceIds(text))
        if (!reg.count(sid)) errs.push_back("ERROR " + where + ": cited source " + sid + " missing from " + kReg);
    if (std::regex_search(text, emailRe())) errs.push_back("ERROR " + where + ": e-mail address in the document");
    if (std::regex_search(text, profileRe())) errs.push_back("ERROR " + where + ": user profile path in the document");
    if (std::regex_search(text, keyRe())) errs.push_back("ERROR " + where + ": API key-shaped text in the document");
    return errs;
}

bool wordIn(const std::string& text, const std::string& word) {  // re.search(rf"\b{word}\b", text) for S\d{3} ids
    const std::regex re("\\b" + word + "\\b");
    return std::regex_search(text, re);
}

std::pair<std::vector<std::string>, int> checkNotice(const std::string& text, const Register& reg) {
    const std::string where = kNotice;
    std::vector<std::string> errs;
    const auto secs = sections(text);
    for (const char* h : kNoticeSections)
        if (!secs.count(h)) errs.push_back("ERROR " + where + ": missing section '" + h + "'");
    int present = 0;
    for (const auto& [h, srcs] : kProviderSections) {
        const auto it = secs.find(h);
        if (it == secs.end()) continue;
        ++present;
        const std::string& body = it->second;
        for (const char* lab : kLabels) {
            if (body.find(lab) != std::string::npos) continue;
            std::string bare = lab;  // lab.strip('*:')
            while (!bare.empty() && (bare.front() == '*' || bare.front() == ':')) bare.erase(bare.begin());
            while (!bare.empty() && (bare.back() == '*' || bare.back() == ':')) bare.pop_back();
            errs.push_back("ERROR " + where + ": section '" + h + "' lacks '" + bare + "'");
        }
        const std::string label = "**What MidiGenesis does not know:**";
        const auto pos = body.find(label);
        if (pos != std::string::npos) {
            const std::size_t start = pos + label.size();
            const auto stop = body.find("\n**", start);
            const std::string group = body.substr(start, stop == std::string::npos ? std::string::npos : stop - start);
            if (gov::lowerAscii(group).find("unknown") == std::string::npos)
                errs.push_back("ERROR " + where + ": section '" + h +
                               "' does not state what is unknown ('What MidiGenesis does not know' must contain 'unknown')");
        }
        for (const auto& sid : srcs) {
            if (!wordIn(body, sid)) errs.push_back("ERROR " + where + ": section '" + h + "' does not cite " + sid);
            else if (!informs(reg, sid)) errs.push_back("ERROR " + where + ": " + sid + " does not list " + kFeature + " in informs");
        }
    }
    const auto off = secs.find("## Offline native algorithms");
    if (off != secs.end() && gov::lowerAscii(off->second).find("no provider") == std::string::npos)
        errs.push_back("ERROR " + where + ": offline section must say that no provider receives data ('no provider')");
    if (text.find(kCheckDate) == std::string::npos)
        errs.push_back("ERROR " + where + ": check date " + kCheckDate + " missing");
    auto b = blanketErrors(text, where, reg, nullptr);
    errs.insert(errs.end(), b.begin(), b.end());
    auto c = commonErrors(text, where, reg);
    errs.insert(errs.end(), c.begin(), c.end());
    return {errs, present};
}

std::vector<std::string> checkReview(const std::string& text, const Register& reg) {
    const std::string where = kReview;
    std::vector<std::string> errs;
    const auto secs = sections(text);
    for (const char* h : kReviewSections)
        if (!secs.count(h)) errs.push_back("ERROR " + where + ": missing section '" + h + "'");
    const auto get = [&](const char* k) {
        const auto it = secs.find(k);
        return it == secs.end() ? std::string() : it->second;
    };
    if (get("## Evidence status").find(kMarker) == std::string::npos)
        errs.push_back("ERROR " + where + ": Evidence status lacks the marker sentence '" + kMarker + "'");
    static const std::regex headRow(R"(^\|\s*(-+|Provider))");
    static const std::regex fupRow(R"(^\|\s*F\d+\s*\|)");
    static const std::regex mgRe(R"(\bMG-\d{3}\b)");
    int rows = 0;
    for (const auto& ln : splitLines(get("## Data recipients")))
        if (ln.rfind("|", 0) == 0 && !std::regex_search(ln, headRow, std::regex_constants::match_continuous)) ++rows;
    if (rows < 4)
        errs.push_back("ERROR " + where + ": data recipients table needs 4 provider rows (has " + std::to_string(rows) + ")");
    std::vector<std::string> fups;
    for (const auto& ln : splitLines(get("## Follow-ups")))
        if (std::regex_search(ln, fupRow, std::regex_constants::match_continuous)) fups.push_back(ln);
    if (fups.empty()) errs.push_back("ERROR " + where + ": no follow-up rows (F<n>)");
    for (const auto& ln : fups) {
        const auto a = ln.find('|');
        const auto b = ln.find('|', a + 1);
        const std::string fid = py::strip(ln.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1));
        bool owner = false;
        for (std::sregex_iterator it(ln.begin(), ln.end(), mgRe), end; it != end; ++it)
            if (it->str() != kFeature) owner = true;
        if (!owner) errs.push_back("ERROR " + where + ": follow-up " + fid + " names no owning MG feature");
        if (ln.find("not changed in MG-495") == std::string::npos)
            errs.push_back("ERROR " + where + ": follow-up " + fid +
                           " must be marked 'not changed in MG-495' (no code change)");
    }
    for (const char* sid : {"S414", "S415", "S416", "S417", "S418", "S419"})
        if (text.find(sid) == std::string::npos) errs.push_back("ERROR " + where + ": source " + sid + " not cited");
    auto bl = blanketErrors(text, where, reg, kExempt);
    errs.insert(errs.end(), bl.begin(), bl.end());
    auto c = commonErrors(text, where, reg);
    errs.insert(errs.end(), c.begin(), c.end());
    return errs;
}

// scripts/source_register.py load_register(<root>/docs/lab/engineering/research): the register/ directory (header.json
// plus one file per entry) or a legacy sources.json. Returns the "sources" list; throws std::runtime_error.
std::vector<py::Value> loadSources(const fs::path& researchDir) {
    std::error_code ec;
    fs::path p = researchDir;
    const auto parseFile = [](const fs::path& f) {
        const auto text = py::readText(f);
        if (!text) throw std::runtime_error("[Errno 2] No such file or directory: '" + utf8(f.filename()) + "'");
        std::string err;
        auto v = py::loads(*text, &err);
        if (!v) throw std::runtime_error(err);
        return *v;
    };
    const auto readDir = [&](const fs::path& reg) {
        std::vector<std::pair<std::pair<long long, std::string>, py::Value>> srcs;
        for (fs::recursive_directory_iterator it(reg, ec), end; !ec && it != end; it.increment(ec)) {
            std::error_code e2;
            if (!it->is_regular_file(e2) || gov::suffix(it->path()) != ".json") continue;
            const py::Value v = parseFile(it->path());  // every file must parse, as in from_files/read_dir
            const std::string r = relPosix(reg, it->path());
            if (r.rfind("sources/", 0) == 0) {
                long long num = 0;
                bool digit = false;
                for (char c : r) {
                    if (c >= '0' && c <= '9') {
                        num = num * 10 + (c - '0');
                        digit = true;
                    } else if (digit) {
                        break;
                    }
                }
                srcs.push_back({{num, r}, v});
            }
        }
        if (!fs::is_regular_file(reg / "header.json", ec)) throw std::runtime_error("'header.json'");
        std::sort(srcs.begin(), srcs.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::vector<py::Value> out;
        for (auto& s : srcs) out.push_back(std::move(s.second));
        return out;
    };
    if (fs::is_directory(p, ec) && fs::is_directory(p / "register", ec)) p = p / "register";
    if (fs::is_directory(p, ec) && fs::exists(p / "header.json", ec)) return readDir(p);
    if (fs::is_directory(p, ec)) p = p / "sources.json";
    if (p.filename() == "sources.json" && !fs::exists(p, ec) && fs::is_directory(p.parent_path() / "register", ec))
        return readDir(p.parent_path() / "register");
    const py::Value doc = parseFile(p);
    const py::Value* s = doc.isObj() ? doc.find("sources") : nullptr;
    return s && s->isArr() ? s->items() : std::vector<py::Value>{};
}

int run(const Context& ctx);

// ---- planted cases (the former tests/scripts/test_provider_privacy_check.py) ----

using Edit = std::function<void(const fs::path&)>;

Edit edit(const std::string& rel, const std::string& from, const std::string& to, int count = 1) {
    return [=](const fs::path& root) {
        const fs::path p = root / pathFromUtf8(rel);
        std::string t = py::readText(p).value_or(std::string());
        if (t.find(from) == std::string::npos) {
            // The harness raised here; an untouched copy then fails the expectation of the case.
            std::cout << "fixture text not found in " << rel << "\n";
            return;
        }
        std::size_t pos = 0;
        int done = 0;
        while ((count < 0 || done < count) && (pos = t.find(from, pos)) != std::string::npos) {
            t.replace(pos, from.size(), to);
            pos += to.size();
            ++done;
        }
        py::writeText(p, t);
    };
}

Edit appendToSection(const std::string& rel, const std::string& heading, const std::string& line) {
    return edit(rel, heading + "\n", heading + "\n\n" + line + "\n");
}

void makeRoot(const fs::path& dst, const fs::path& repo) {
    gov::copyFile(repo / pathFromUtf8(kNotice), dst / pathFromUtf8(kNotice));
    gov::copyFile(repo / pathFromUtf8(kReview), dst / pathFromUtf8(kReview));
    // The harness wrote the register as one legacy sources.json; only ids and informs matter to the check.
    py::Value doc = py::Value::object();
    py::Value list = py::Value::array();
    try {
        for (const auto& s : loadSources(repo / "docs" / "lab" / "engineering" / "research")) {
            if (!s.isObj()) continue;
            py::Value e = py::Value::object();
            if (const auto* id = s.find("id")) e.set("id", *id);
            if (const auto* inf = s.find("informs")) e.set("informs", *inf);
            list.push(e);
        }
    } catch (const std::exception&) {
    }
    doc.set("sources", list);
    py::writeText(dst / "docs" / "lab" / "engineering" / "research" / "sources.json", py::dumps(doc, 2, false));
}

std::vector<gov::Plant> plants() {
    const std::string N = kNotice, R = kReview;
    const std::string claude = "## Claude (Anthropic API)";
    const std::string local = "## Local server on this computer (LM Studio and Qwen example)";
    const std::string limits = "## Limitations";
    std::string key = std::string("sk-") + "ant-api03-";
    for (int i = 0; i < 10; ++i) key += "Ab1";
    struct C {
        std::string name;
        Edit mutate;
        std::string expect;
    };
    const std::vector<C> defects = {
        {"missing_notice_section", edit(N, "## Offline native algorithms", "## Offline mode"), "missing section"},
        {"missing_labelled_line", edit(N, "**What is never sent:**", "**Not sent:**"), "What is never sent"},
        {"no_unknown_in_a_section", edit(N, "**What MidiGenesis does not know:**", "**Notes:**"), "does not know"},
        {"claude_section_missing_S415", edit(N, "S415", "S000", -1), "S415"},
        {"local_section_missing_S419", edit(N, "S419", "S000", -1), "S419"},
        {"offline_without_no_provider", edit(N, "no provider", "a provider", -1), "no provider"},
        {"missing_check_date", edit(N, "2026-11-30", "recently", -1), "check date"},
        {"unattributed_zero_retention", appendToSection(N, claude, "Claude offers zero retention for MidiGenesis users."), "blanket"},
        {"unattributed_fully_private", appendToSection(N, local, "The local server is fully private."), "blanket"},
        {"never_stored_without_source", appendToSection(N, claude, "Anthropic states \"prompts are never stored\"."), "blanket"},
        {"source_id_but_no_attribution", appendToSection(N, claude, "Prompts are never stored (S414)."), "blanket"},
        {"stays_on_this_computer_unattributed", appendToSection(N, local, "Your requests stay on this computer."), "blanket"},
        {"blanket_in_review_body", appendToSection(R, limits, "MidiGenesis is completely private."), "blanket"},
        {"follow-up_without_owner", edit(R, "| MG-487 |", "| later |"), "follow-up"},
        {"follow-up_claims_code_change", edit(R, "not changed in MG-495", "fixed", 1), "follow-up"},
        {"unknown_source", appendToSection(R, limits, "See S000 for more."), "S000"},
        {"missing_review_marker", edit(R, "No statement in this review is observed provider behaviour", "Reviewed"), "marker"},
        {"too_few_recipient_rows", edit(R, "| Offline native algorithms |", "Offline native algorithms:"), "recipient"},
        {"e-mail_in_notice", appendToSection(N, claude, std::string("Write to someone") + "@" + "example.org."), "e-mail"},
        {"profile_path_in_notice",
         appendToSection(N, claude, std::string("Key file in C:") + "\\" + "Us" + "ers" + "\\" + "x"), "profile path"},
        {"key-shaped_text", appendToSection(N, claude, "Example key " + key), "key"},
    };
    std::vector<gov::Plant> p;
    p.push_back({"clean", [](const fs::path& d, const fs::path& repo) { makeRoot(d, repo); }, 0, {"provider privacy: OK"}});
    const Edit allowed = appendToSection(
        N, claude,
        "Anthropic states that under a Legacy \"zero data retention\" arrangement prompts are not stored after the "
        "response (S414).");
    p.push_back({"ok_attributed_provider_quote", [allowed](const fs::path& d, const fs::path& repo) {
                     makeRoot(d, repo);
                     allowed(d);
                 },
                 0, {}});
    for (const auto& c : defects) {
        gov::Plant pl{c.name, [m = c.mutate](const fs::path& d, const fs::path& repo) {
                          makeRoot(d, repo);
                          m(d);
                      },
                      1, {c.expect}};
        pl.ci = true;
        p.push_back(pl);
    }
    return p;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return gov::writePlants(plants(), *dir, ctx.root, "provider-privacy");
    const auto notice = py::readText(ctx.root / pathFromUtf8(kNotice));
    const auto review = py::readText(ctx.root / pathFromUtf8(kReview));
    if (!notice || !review) {
        std::cout << "ERROR cannot read inputs: [Errno 2] No such file or directory: '"
                  << (notice ? kReview : kNotice) << "'\n";
        return kExitError;
    }
    Register reg;
    try {
        for (const auto& s : loadSources(ctx.root / "docs" / "lab" / "engineering" / "research")) {
            if (!s.isObj()) continue;
            const py::Value* id = s.find("id");
            reg[id && id->isStr() ? id->str() : std::string("\x01None")] = s;
        }
    } catch (const std::exception& e) {
        std::cout << "ERROR cannot read inputs: " << e.what() << "\n";
        return kExitError;
    }
    auto [errs, nsec] = checkNotice(*notice, reg);
    auto r = checkReview(*review, reg);
    errs.insert(errs.end(), r.begin(), r.end());
    if (!errs.empty()) {
        for (const auto& e : errs) std::cout << e << "\n";
        std::cout << "FAIL: " << errs.size() << " defect(s)\n";
        return kExitDefects;
    }
    const auto nsrc = sourceIds(*notice + *review).size();
    std::cout << "provider privacy: OK (" << nsec << " provider sections, " << nsrc << " sources, 0 blanket claims)\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    const int before = c.failed();
    const auto ps = plants();
    const int detected = gov::runPlants(c, ps, ctx.root, &run);
    if (c.failed() == before)
        std::cout << "provider privacy selftest: all " << detected << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(provider_privacy, "provider-privacy", "MG-495 provider privacy notice and review", run, selfTest);

}  // namespace mg::repo_check
