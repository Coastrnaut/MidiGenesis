// round4-research (CTest docs.round4_research_mg583, docs.round4_research_negative): checks the onboarding research
// note (MG-583) against its structure, decision, source and hygiene rules, with fixed ERROR lines, summary and exit
// codes; the planted negative cases are the self-test. Provenance: MG-850.
//   mg_repo_check round4-research --feature MG-583 [--root DIR] [--register PATH]
//   mg_repo_check round4-research --self-test | --plant DIR
// Rules: structure, decision, source, range, topic, owner-decision, limits, fabrication, hygiene (see the former
// script's docstring). Exit 0 ok, 1 violations ('ERROR <rule>: ...' lines), 2 unreadable input or usage error.
#include <algorithm>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/note_text.h"

namespace mg::repo_check {
namespace {

using notetext::contains;
using notetext::startsWith;

const char* kRegisterRel = "tools/repo_check/data/research/register";
const char* kRegisterParent = "tools/repo_check/data/research";

struct Spec {
    std::string doc;
    std::vector<std::pair<std::string, std::string>> topics;
    std::vector<std::string> headings, ownerDecisions;
    int lo, hi, olo, ohi, minDecisions, minNewCited;
};

const Spec& mg583() {
    static const Spec s{
        "docs/lab/engineering/research/studio-research-notes.md",
        {{"T1", "First-run onboarding"},
         {"T2", "AI connection from key to model"},
         {"T3", "Tabbed and workspace layouts"},
         {"T4", "Command palette"},
         {"T5", "Panel discoverability and progressive disclosure"},
         {"T6", "Guided empty states"},
         {"T7", "AI fallback and error states"}},
        {"Scope and method", "No user research", "Owner decisions", "Decision table", "Conflicts and open questions",
         "Limits"},
        {"OD-R4-1", "OD-R4-2", "OD-R4-3", "OD-R4-4", "OD-R4-5"},
        990,
        1009,
        584,
        610,
        15,
        15};
    return s;
}

const std::vector<std::string> kVerifyKinds = {"test", "checker", "inspection", "owner-review"};
const std::vector<std::string> kFabrication = {
    "our participants", "participants told", "users told us", "in our study", "we interviewed", "our interviews",
    "usability test showed", "our usability test", "users preferred", "we observed users", "our survey"};

std::string pad3(int n) {
    std::string s = std::to_string(n);
    while (s.size() < 3) s = "0" + s;
    return s;
}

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

bool contains(const std::vector<std::string>& v, const std::string& x) {
    return std::find(v.begin(), v.end(), x) != v.end();
}

struct Result {
    std::vector<std::string> errs;
    std::string summary;
};

Result check(const Spec& spec, const std::string& fid, const std::string& text, const py::Value& reg) {
    static const std::regex sidRe(R"(\bS(\d{3,4})\b)"), mgRe(R"(\bMG-(\d{3})\b)"), didRe(R"(R4-D\d{2})"),
        odRe(R"(\bOD-R4-\d\b)"), topicRe(R"(\bT\d\b)"), sidFull(R"(S\d{3,4})");
    std::vector<std::string> errs;
    std::map<std::string, const py::Value*> srcs;
    if (const py::Value* list = reg.find("sources"); list && list->isArr())
        for (const auto& s : list->items())
            if (s.isObj())
                if (const py::Value* id = s.find("id"); id && id->isStr()) srcs[id->str()] = &s;
    const auto sec = notetext::sectionMap(text);

    std::set<std::string> topicKeys;
    for (const auto& [t, name] : spec.topics) {
        topicKeys.insert(t);
        const std::string h = t + " " + name;
        if (!sec.count(h)) {
            errs.push_back("ERROR structure: heading '## " + h + "' missing");
        } else {
            bool any = false;
            for (const auto& ln : sec.at(h)) any = any || !py::strip(ln).empty();
            if (!any) errs.push_back("ERROR structure: section '" + h + "' is empty");
        }
    }
    for (const auto& h : spec.headings)
        if (!sec.count(h)) errs.push_back("ERROR structure: heading '## " + h + "' missing");

    std::vector<std::vector<std::string>> rows;
    for (auto& r : table(notetext::sectionOr(sec, "Decision table")))
        if (!r.empty() && !r[0].empty()) rows.push_back(r);
    std::set<std::string> seen, topicsHit, odsHit;
    std::map<std::string, std::set<std::string>> citedNew;
    for (const auto& r : rows) {
        const std::string& did = r[0];
        if (!notetext::fullmatch(didRe, did)) {
            errs.push_back("ERROR decision: bad id '" + did + "'");
            continue;
        }
        if (seen.count(did)) errs.push_back("ERROR decision: duplicate " + did);
        seen.insert(did);
        if (r.size() < 7) {
            errs.push_back("ERROR decision: " + did + " needs sources, decision, verification, owners, topic, owner decision");
            continue;
        }
        const std::string &src = r[1], &stmt = r[2], &how = r[3], &own = r[4], &top = r[5], &od = r[6];
        std::vector<std::string> sids;
        for (const auto& x : notetext::findall(sidRe, src)) sids.push_back("S" + x);
        if (sids.empty()) errs.push_back("ERROR decision: " + did + " has no source");
        if (py::cpLen(stmt) < 15) errs.push_back("ERROR decision: " + did + " decision text missing");
        const auto colon = how.find(':');
        const std::string kind = colon == std::string::npos ? std::string() : py::lowerAscii(py::strip(how.substr(0, colon)));
        if (!contains(kVerifyKinds, kind) || py::cpLen(py::strip(how.substr(colon + 1))) < 5)
            errs.push_back("ERROR decision: " + did + " verification must be one of test/checker/inspection/owner-review ':' artefact");
        std::vector<int> owners;
        for (const auto& x : notetext::findall(mgRe, own)) owners.push_back(std::stoi(x));
        if (owners.empty()) errs.push_back("ERROR decision: " + did + " has no owning feature");
        for (int o : owners)
            if (!(spec.olo <= o && o <= spec.ohi))
                errs.push_back("ERROR decision: " + did + " owner MG-" + pad3(o) + " outside MG-" + pad3(spec.olo) + "..MG-" +
                               pad3(spec.ohi));
        const auto tags = notetext::findall(topicRe, top, 0);
        if (tags.empty()) errs.push_back("ERROR decision: " + did + " has no topic tag");
        for (const auto& t : tags) {
            if (!topicKeys.count(t)) errs.push_back("ERROR decision: " + did + " unknown topic " + t);
            topicsHit.insert(t);
        }
        const auto odt = notetext::findall(odRe, od, 0);
        if (odt.empty() && py::strip(od) != "-")
            errs.push_back("ERROR decision: " + did + " owner-decision column must name OD-R4-n or '-'");
        for (const auto& o : odt) {
            if (!contains(spec.ownerDecisions, o)) errs.push_back("ERROR decision: " + did + " unknown owner decision " + o);
            odsHit.insert(o);
        }
        for (const auto& s : sids) {
            const int n = std::stoi(s.substr(1));
            if (srcs.count(s) && spec.lo <= n && n <= spec.hi) {
                auto& set = citedNew[s];
                for (int o : owners)
                    if (spec.olo <= o && o <= spec.ohi) set.insert("MG-" + pad3(o));
            }
        }
    }
    if (static_cast<int>(seen.size()) < spec.minDecisions)
        errs.push_back("ERROR decision: " + std::to_string(seen.size()) + " decisions, minimum " +
                       std::to_string(spec.minDecisions));

    std::set<std::string> allCited;
    for (const auto& x : notetext::findall(sidRe, text)) allCited.insert("S" + x);
    for (const auto& s : allCited)
        if (!srcs.count(s)) errs.push_back("ERROR source: " + s + " cited but not in " + std::string(kRegisterRel));

    for (const auto& [s, entry] : srcs) {
        const int n = notetext::fullmatch(sidFull, s) ? std::stoi(s.substr(1)) : -1;
        if (!(spec.lo <= n && n <= spec.hi)) continue;
        std::set<std::string> informs;
        if (const py::Value* inf = entry->find("informs"); inf && inf->truthy() && inf->isArr())
            for (const auto& x : inf->items())
                if (x.isStr()) informs.insert(x.str());
        if (!citedNew.count(s)) {
            if (informs.count(fid)) errs.push_back("ERROR range: " + s + " informs " + fid + " but no decision cites it");
            continue;
        }
        if (!informs.count(fid)) errs.push_back("ERROR range: " + s + " does not list " + fid + " in informs");
        for (const auto& o : citedNew[s])
            if (!informs.count(o))
                errs.push_back("ERROR range: " + s + " cited by a decision owned by " + o + " but its informs lacks " + o);
    }
    if (static_cast<int>(citedNew.size()) < spec.minNewCited)
        errs.push_back("ERROR range: " + std::to_string(citedNew.size()) + " new sources S" + std::to_string(spec.lo) + "..S" +
                       std::to_string(spec.hi) + " cited, minimum " + std::to_string(spec.minNewCited));

    for (const auto& [t, name] : spec.topics)
        if (!topicsHit.count(t)) errs.push_back("ERROR topic: no decision for " + t + " (" + name + ")");
    for (const auto& o : spec.ownerDecisions)
        if (!odsHit.count(o)) errs.push_back("ERROR owner-decision: no decision for " + o);

    int bullets = 0;
    for (const auto& ln : notetext::sectionOr(sec, "Limits"))
        if (startsWith(notetext::lstrip(ln), "- ")) ++bullets;
    if (bullets < 3)
        errs.push_back("ERROR limits: " + std::to_string(bullets) + " bullet points in '## Limits', minimum 3");

    const std::string nur = py::lowerAscii(notetext::join(notetext::sectionOr(sec, "No user research"), " "));
    if (!contains(nur, "no user research"))
        errs.push_back("ERROR fabrication: '## No user research' must state that no user research was done");
    const std::string low = py::lowerAscii(text);
    for (const auto& p : kFabrication)
        if (contains(low, p)) errs.push_back("ERROR fabrication: note contains '" + p + "'");

    static const std::regex profile(R"([A-Za-z]:\\Users\\)", std::regex::icase);
    static const std::regex key(R"(sk-ant-[A-Za-z0-9_-]{8,})");
    if (notetext::search(profile, text)) errs.push_back("ERROR hygiene: user-profile path in note");
    for (const auto& m : notetext::findall(key, text, 0))
        if (!contains(py::lowerAscii(m), "fake")) errs.push_back("ERROR hygiene: key-shaped string in note");

    int topicsN = 0, odsN = 0;
    for (const auto& t : topicsHit) topicsN += topicKeys.count(t) ? 1 : 0;
    for (const auto& o : odsHit) odsN += contains(spec.ownerDecisions, o) ? 1 : 0;
    Result res;
    res.summary = "round4 research " + fid + ": " + std::to_string(seen.size()) + " decisions, " +
                  std::to_string(citedNew.size()) + " new sources cited, " + std::to_string(allCited.size()) +
                  " sources cited, " + std::to_string(topicsN) + "/" + std::to_string(spec.topics.size()) + " topics, " +
                  std::to_string(odsN) + "/" + std::to_string(spec.ownerDecisions.size()) + " owner decisions, " +
                  std::to_string(errs.size()) + " defects";
    res.errs = std::move(errs);
    return res;
}

// ---- planted cases (the former tests/scripts/test_round4_research_check.py) ----

std::string subRow(const std::string& text, const std::string& did, std::size_t col, const std::string& value) {
    auto lines = notetext::splitNl(text);
    for (auto& ln : lines)
        if (startsWith(ln, "| " + did + " |")) {
            auto c = notetext::cells(ln);
            if (col < c.size()) c[col] = value;
            ln = "| " + notetext::join(c, " | ") + " |";
        }
    return notetext::join(lines, "\n");
}

// re.sub(rf"\n## {heading}\n.*?(?=\n## )", "\n", text, count=1, flags=re.S)
std::string dropSection(const std::string& text, const std::string& heading) {
    const std::string head = "\n## " + heading + "\n";
    const auto a = text.find(head);
    if (a == std::string::npos) return text;
    const auto b = text.find("\n## ", a + head.size());
    if (b == std::string::npos) return text;
    return text.substr(0, a) + "\n" + text.substr(b);
}

// re.sub(r"(## Limits\n\n)(.*)\Z", r"\1- Only one limit.\n", text, flags=re.S)
std::string tooFewLimits(const std::string& text) {
    const std::string head = "## Limits\n\n";
    const auto a = text.find(head);
    if (a == std::string::npos) return text;
    return text.substr(0, a + head.size()) + "- Only one limit.\n";
}

py::Value* sourceById(py::Value& reg, const std::string& id) {
    for (auto& s : reg["sources"].items())
        if (s.isObj() && s.find("id") && s["id"].isStr() && s["id"].str() == id) return &s;
    return nullptr;
}

bool removeInform(py::Value& reg, const std::string& sid, const std::string& fid) {
    py::Value* s = sourceById(reg, sid);
    if (!s) return false;
    auto& items = (*s)["informs"].items();
    for (auto it = items.begin(); it != items.end(); ++it)
        if (it->isStr() && it->str() == fid) {
            items.erase(it);
            return true;
        }
    return false;
}

struct Case {
    std::string name, rule, text;
    py::Value reg;
    bool missingNote = false;
    bool regMutation = false;
};

std::vector<Case> cases(const std::string& note, const py::Value& reg) {
    std::vector<Case> out;
    auto add = [&](std::string name, std::string rule, std::string text) {
        out.push_back({std::move(name), std::move(rule), std::move(text), reg});
    };
    add("drop topic section", "structure", dropSection(note, "T4 Command palette"));
    add("drop limits heading", "structure", notetext::replaceAll(note, "## Limits", "## Limitations"));
    add("unregistered source", "source", subRow(note, "R4-D01", 1, "S1003, S9999"));
    add("row without source", "decision", subRow(note, "R4-D01", 1, "none"));
    add("empty verification", "decision", subRow(note, "R4-D02", 3, ""));
    add("unknown verification kind", "decision", subRow(note, "R4-D02", 3, "vibes: looks fine to us"));
    add("owner outside Round 4", "decision", subRow(note, "R4-D03", 4, "MG-401"));
    add("no owner", "decision", subRow(note, "R4-D03", 4, "lead"));
    add("bad decision id", "decision", notetext::replaceFirst(note, "| R4-D05 |", "| D-05 |"));
    add("duplicate decision id", "decision", notetext::replaceFirst(note, "| R4-D06 |", "| R4-D05 |"));
    add("unknown topic", "decision", subRow(note, "R4-D14", 5, "T9"));
    add("bad owner-decision column", "decision", subRow(note, "R4-D14", 6, "maybe"));
    add("uncovered topic", "topic", subRow(subRow(note, "R4-D20", 5, "T5"), "R4-D21", 5, "T1"));
    add("uncovered owner decision", "owner-decision",
        subRow(subRow(subRow(note, "R4-D09", 6, "-"), "R4-D10", 6, "-"), "R4-D09", 6, "-"));
    add("too few limits", "limits", tooFewLimits(note));
    add("missing no-user-research statement", "fabrication",
        notetext::replaceAll(note, "No user research was done for this note", "Some research was done for this note"));
    add("fabricated participants", "fabrication",
        notetext::replaceFirst(note, "## Limits\n", "## Limits\n\n- Our participants preferred the Panels tab.\n"));
    add("user-profile path", "hygiene", notetext::replaceFirst(note, "## Limits\n", "## Limits\n\nSee C:\\Users\\someone\\notes.\n"));
    add("key-shaped string", "hygiene",
        notetext::replaceFirst(note, "## Limits\n", std::string("## Limits\n\n") + "sk-" + "ant-api03-abcdefghijklmnop\n"));
    add("new source not cited", "range", subRow(note, "R4-D15", 1, "S998, S725"));
    {
        Case c{"new source lacks feature in informs", "range", note, reg, false, true};
        removeInform(c.reg, "S994", "MG-583");
        out.push_back(std::move(c));
    }
    {
        Case c{"new source lacks owner in informs", "range", note, reg, false, true};
        removeInform(c.reg, "S994", "MG-589");
        out.push_back(std::move(c));
    }
    {
        Case c{"cited source removed from register", "source", note, reg, false, true};
        auto& items = c.reg["sources"].items();
        for (auto it = items.begin(); it != items.end(); ++it)
            if (it->isObj() && it->find("id") && (*it)["id"].isStr() && (*it)["id"].str() == "S1004") {
                items.erase(it);
                break;
            }
        out.push_back(std::move(c));
    }
    out.push_back({"missing note", "", "", reg, true});
    return out;
}

int runFeature(const Context& ctx, const std::string& fid) {
    const Spec& spec = mg583();
    std::string err;
    auto text = notetext::readUtf8(notetext::joinPath(ctx.root, spec.doc), &err);
    if (text) *text = notetext::notePart(*text, "MG-583");
    if (!text) {
        std::cout << "ERROR input: " << err << "\n";
        return kExitError;
    }
    const auto regOpt = notetext::option(ctx.args, "--register");
    auto reg = sreg::loadRegister(regOpt ? pathFromUtf8(*regOpt) : notetext::joinPath(ctx.root, kRegisterParent), &err);
    if (!reg) {
        std::cout << "ERROR input: " << err << "\n";
        return kExitError;
    }
    const auto res = check(spec, fid, *text, *reg);
    for (const auto& e : res.errs) std::cout << e << "\n";
    std::cout << res.summary << "\n";
    return res.errs.empty() ? kExitOk : kExitDefects;
}

bool loadReal(const fs::path& root, std::string* note, py::Value* reg) {
    std::string err;
    auto t = notetext::readUtf8(notetext::joinPath(root, mg583().doc), &err);
    auto r = sreg::loadRegister(notetext::joinPath(root, kRegisterParent), &err);
    if (!t || !r) return false;
    *note = notetext::notePart(*t, "MG-583");
    *reg = std::move(*r);
    return true;
}

int plant(const Context& ctx, const fs::path& out) {
    std::string note;
    py::Value reg;
    if (!loadReal(ctx.root, &note, &reg)) {
        std::cout << "ERROR input: cannot read the note or the register\n";
        return kExitError;
    }
    auto write = [&](const std::string& name, const std::string* text, const py::Value& r) {
        const fs::path dir = out / notetext::caseDir(name);
        if (text) notetext::writeFile(dir, mg583().doc, *text);
        notetext::writeFile(dir, "tools/repo_check/data/research/sources.json", sreg::legacyText(r));
    };
    write("clean copy", &note, reg);
    int n = 1;
    for (const auto& c : cases(note, reg)) {
        write(c.name, c.missingNote ? nullptr : &c.text, c.reg);
        ++n;
    }
    std::cout << "round4 research plant: " << n << " cases written\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (auto out = notetext::option(ctx.args, "--plant")) return plant(ctx, pathFromUtf8(*out));
    const auto fid = notetext::option(ctx.args, "--feature");
    if (!fid || *fid != "MG-583") {
        std::cout << "round4-research: --feature MG-583 is required (choose from 'MG-583')\n";
        return kExitError;
    }
    return runFeature(ctx, *fid);
}

void selfTest(Cases& cs, const Context& ctx) {
    std::string note;
    py::Value reg;
    if (!loadReal(ctx.root, &note, &reg)) {
        cs.expect("inputs", false, "cannot read the Round 4 note or the register");
        return;
    }
    std::vector<std::string> failures;
    const auto base = check(mg583(), "MG-583", note, reg);
    if (!base.errs.empty()) failures.push_back("unmodified copy fails: " + notetext::join(base.errs, "; "));
    int total = 0;
    for (const auto& c : cases(note, reg)) {
        ++total;
        if (c.missingNote) {
            TempTree t("r4");
            t.write("tools/repo_check/data/research/sources.json", sreg::legacyText(reg));
            Context m;
            m.root = t.root();
            m.args = {"--feature", "MG-583"};
            const auto o = runCaptured(run, m);
            if (o.exit != kExitError) failures.push_back("missing note: expected exit 2, got " + std::to_string(o.exit));
            continue;
        }
        if (!c.regMutation && c.text == note) {
            failures.push_back(c.name + ": mutation did not change the note");
            continue;
        }
        const auto res = check(mg583(), "MG-583", c.text, c.reg);
        const std::string out = notetext::join(res.errs, "\n") + "\n" + res.summary;
        if (res.errs.empty() || !contains(out, "ERROR " + c.rule + ":"))
            failures.push_back(c.name + ": expected ERROR " + c.rule + ", got exit " + (res.errs.empty() ? "0" : "1"));
    }
    for (const auto& f : failures) std::cout << "FAIL " << f << "\n";
    int notUnmodified = 0;
    for (const auto& f : failures) notUnmodified += startsWith(f, "unmodified") ? 0 : 1;
    std::cout << "round4 research negative: " << (total - notUnmodified) << "/" << total << " mutations rejected, "
              << failures.size() << " failures\n";
    cs.expect("planted", failures.empty(), "see FAIL lines");
    cs.expect("count", total == 24, "expected 24 planted cases");
}

}  // namespace

MG_REPO_CHECK(onboarding_research, "round4-research", "Round 4 research note (MG-583)", run, selfTest);

}  // namespace mg::repo_check
