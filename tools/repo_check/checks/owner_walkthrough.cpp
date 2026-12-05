// owner-walkthrough (CTest governance.owner_walkthrough, governance.owner_walkthrough_negative; batch R6-271, MG-847):
// MG-569 offline checker for the owner walkthrough checklist (personal audition and usability). Port of the former
// scripts/owner_walkthrough_check.py with the same rules, defect lines and exit codes; its self-test plants are the
// planted cases below.
//   mg_repo_check owner-walkthrough [--root DIR] [--self-test] [--plant DIR]
// Reads docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md. Rejects: a missing required section, part
// time estimate or the evidence-status marker sentence; items whose ID does not match the part (AU, US, AC, HW),
// duplicate IDs, a missing expected item, empty "Do" or "Write down" cells, a reference without an existing file
// (Markdown link target or backticked repository path); a status other than `pending`, `not performed (reason)` or
// `performed (see records/<file>)` naming an existing record file; an owner feedback section without the no-feedback
// sentence and without valid rows, or a row without an ISO date or without a source (`records/<file>` that exists, or
// `owner message YYYY-MM-DD`), or with empty owner words; participant-study and human-result wording (MG-315 list)
// outside `## Forbidden claims` unless negated; e-mail addresses or user-profile paths; a Part D without a link to the
// owner validation guide (docs/lab/owner/owner-validation.md, pinned by a recorded digest and never edited here).
// Exit 0 OK ("owner_walkthrough_check: OK"), 1 defects (one 'ERROR ...' line each), 2 unreadable input. No network,
// no process start; it never runs the owner scripts it references.
#include <algorithm>
#include <iostream>
#include <set>

#include "a11y_text.h"
#include "repo_check.h"
#include "ux_json.h"

namespace mg::repo_check {
namespace {

using a11y::compile;
using a11y::search;

const char* kDoc = "docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md";
const char* kDocDir = "docs/lab/engineering/rounds/round3/evaluation";
const char* kGuide = "docs/lab/owner/owner-validation.md";
const char* kRecDir = "docs/lab/engineering/rounds/round3/evaluation/records";
struct Part {
    std::string heading, prefix;
    int count;
};
const std::vector<Part> kParts = {{"## Part A - Personal audition", "AU", 5},
                                  {"## Part B - Usability walkthrough", "US", 6},
                                  {"## Part C - Accessibility", "AC", 4},
                                  {"## Part D - Hardware and installation", "HW", 3}};
const char* kExempt = "## Forbidden claims";
const char* kMarker = "No owner walkthrough, audition or feedback result is reported in this document.";
const char* kNoFeedback = "No owner feedback has been given for Round 3 yet.";
const std::vector<std::string> kForbidden = {
    R"(\busers preferred\b)", R"(\bparticipants preferred\b)", R"(\busers loved\b)", R"(\busers found\b)",
    R"(\bparticipants found\b)", R"(\bparticipants rated\b)", R"(\busers rated\b)", R"(\buser testing showed\b)",
    R"(\buser research shows\b)", R"(\buser study showed\b)", R"(\bvalidated with users\b)", R"(\busability confirmed\b)",
    R"(\bproven usable\b)", R"(\bour participants\b)", R"(\bour users\b)", R"(\busers told us\b)", R"(\bwe interviewed\b)",
    R"(\bmusicians told us\b)", R"(\bstatistically significant\b)", R"(\bowner (?:confirmed|approved|verified)\b)",
    R"(\bsounds (?:great|good|professional)\b)", R"(\bnarrator[\s-]+(?:verified|confirmed)\b)"};

std::vector<std::string> sections() {
    std::vector<std::string> s = {"## Status", "## Before you start"};
    for (const auto& p : kParts) s.push_back(p.heading);
    for (const char* h : {"## Record form", "## Owner feedback", "## Forbidden claims", "## Evidence status"}) s.push_back(h);
    return s;
}

struct Res {
    std::vector<std::regex> forbidden;
    std::regex neg, email, profile, status, link, path, date, recSrc, ownerMsg;
    Res() {
        for (const auto& p : kForbidden) forbidden.push_back(compile(p, true));
        neg = compile(R"(\b(not|never|no|none|without|neither|nor|cannot|until)\b|n't|instead of|rather than)", true);
        email = compile(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,})");
        // Split so this source file is no profile path itself (same as the Python original).
        profile = compile(std::string(R"([A-Za-z]:[\\/])") + "[Uu]" + R"(sers[\\/]|/)" + "ho" + R"(me/[a-z]|/)" + "Us" +
                          R"(ers/[A-Za-z])");
        status = compile(R"((pending|not performed \(.+\)|performed \(see records/([A-Za-z0-9-]+\.md)\)))");
        link = compile(R"(\]\(([^)#\s]+)(?:#[^)]*)?\))");
        path = compile(R"(`((?:docs|scripts|tests|src|specs|cmake)/[^`\s]+)`)");
        date = compile(R"(\d{4}-\d{2}-\d{2})");
        recSrc = compile(R"(records/([A-Za-z0-9-]+\.md))");
        ownerMsg = compile(R"(owner message \d{4}-\d{2}-\d{2})");
    }
};
const Res& res() {
    static const Res r;
    return r;
}

// Python Path.as_posix() of a path built from the root as given.
std::string posix(const fs::path& p) { return utf8(p); }

int check(const fs::path& root, std::vector<std::string>* outLines) {
    std::vector<std::string> errors;
    const std::string docName = kDoc;
    auto err = [&](const std::string& msg) { errors.push_back("ERROR " + docName + ": " + msg); };
    auto emit = [&](const std::string& line) {
        if (outLines) outLines->push_back(line);
        else std::cout << line << "\n";
    };
    const auto read = ux::readUniversal(root / pathFromUtf8(kDoc));
    if (!read) {
        emit("ERROR " + docName + ": unreadable (" + ux::notFoundError(root / pathFromUtf8(kDoc)) + ")");
        return kExitError;
    }
    const std::string& text = *read;
    const auto sec = a11y::sections(text);
    for (const auto& s : sections())
        if (!sec.has(s)) err("missing section '" + s + "'");
    if (sec.get("## Evidence status").find(kMarker) == std::string::npos) err("evidence status marker sentence missing");
    const auto nlines = splitLines(text).size();
    if (nlines > 200) err("checklist is " + std::to_string(nlines) + " lines; keep it to one page (at most 200)");

    std::set<std::string> seen;
    int items = 0;
    std::error_code ec;
    for (const auto& part : kParts) {
        const std::string body = sec.get(part.heading);
        const std::string label = part.heading.substr(3);
        if (sec.has(part.heading)) {
            bool est = false;
            for (const auto& ln : a11y::splitNl(body))
                if (ux::startsWith(ln, "**Time (estimate):**")) est = true;
            if (!est) err(label + ": time estimate line missing");
        }
        const auto rows = a11y::tableRowsOwner(body);
        std::vector<std::string> ids;
        const std::regex idRe(part.prefix + R"(\d+)");
        for (const auto& r : rows) {
            if (r.size() != 5) {
                err(label + ": row needs 5 cells (ID, Do, Write down, Reference, Status): " + a11y::head(ux::join(r, " | "), 80));
                continue;
            }
            const std::string &iid = r[0], &doCell = r[1], &write = r[2], &ref = r[3], &status = r[4];
            ids.push_back(iid);
            ++items;
            if (!std::regex_match(iid, idRe) || seen.count(iid))
                err(label + ": invalid or duplicate item ID '" + iid + "' (expected " + part.prefix + "<n>)");
            seen.insert(iid);
            if (doCell.empty() || write.empty()) err("item " + iid + ": 'Do' and 'Write down' must not be empty");
            std::vector<fs::path> targets;
            for (const auto& t : a11y::findall(res().link, ref))
                targets.push_back((root / pathFromUtf8(kDocDir) / pathFromUtf8(t)).lexically_normal());
            for (const auto& p : a11y::findall(res().path, ref)) targets.push_back(root / pathFromUtf8(p));
            bool ok = !targets.empty();
            std::vector<std::string> missing;
            for (const auto& t : targets)
                if (!fs::exists(t, ec)) {
                    ok = false;
                    missing.push_back(posix(t));
                }
            if (!ok)
                err("item " + iid + ": reference missing or not found (" +
                    (missing.empty() ? std::string("no link or path") : ux::join(missing, ", ")) + ")");
            std::smatch m;
            if (!std::regex_match(status, m, res().status)) {
                err("item " + iid + ": status must be pending, not performed (reason) or performed (see records/<file>)");
            } else if (m[2].matched && !m[2].str().empty() &&
                       !fs::is_regular_file(root / pathFromUtf8(kRecDir) / pathFromUtf8(m[2].str()), ec)) {
                err("item " + iid + ": record " + m[2].str() + " does not exist");
            }
        }
        for (int i = 1; i <= part.count; ++i) {
            const std::string want = part.prefix + std::to_string(i);
            if (sec.has(part.heading) && std::find(ids.begin(), ids.end(), want) == ids.end())
                err(label + ": item " + want + " missing");
        }
    }

    const std::string fb = sec.get("## Owner feedback");
    const auto rows = a11y::tableRowsOwner(fb);
    const bool noFb = fb.find(kNoFeedback) != std::string::npos;
    if (noFb && !rows.empty()) err("owner feedback: the no-feedback sentence and feedback rows cannot both be present");
    if (!noFb && rows.empty()) err("owner feedback: state that no feedback has been given, or list dated entries");
    for (const auto& r : rows) {
        if (r.size() < 3) {
            err("owner feedback row needs Date, Source, Owner's words: " + a11y::head(ux::join(r, " | "), 80));
            continue;
        }
        if (!std::regex_match(r[0], res().date)) err("owner feedback: date '" + r[0] + "' is not YYYY-MM-DD");
        std::string src = r[1];
        while (!src.empty() && src.front() == '`') src.erase(src.begin());
        while (!src.empty() && src.back() == '`') src.pop_back();
        std::smatch m;
        if (std::regex_match(src, m, res().recSrc)) {
            if (!fs::is_regular_file(root / pathFromUtf8(kRecDir) / pathFromUtf8(m[1].str()), ec))
                err("owner feedback: record " + m[1].str() + " does not exist");
        } else if (!std::regex_match(src, res().ownerMsg)) {
            err("owner feedback: source '" + src + "' must be records/<file> or 'owner message YYYY-MM-DD'");
        }
        if (r[2].empty()) err("owner feedback: the owner's words are empty");
    }

    std::vector<std::string> parts;
    for (const auto& k : sec.order)
        if (k != kExempt) parts.push_back(sec.get(k));
    const std::string scan = a11y::joinLines(parts);
    for (const auto& snt : a11y::splitSentencesOwner(scan))
        for (const auto& re : res().forbidden)
            if (search(re, snt) && !search(res().neg, snt)) err("unsupported claim '" + a11y::head(a11y::strip(snt), 100) + "'");
    if (search(res().email, text)) err("e-mail address");
    if (search(res().profile, text)) err("user-profile path");
    if (sec.get("## Part D - Hardware and installation").find("](../../../../owner/owner-validation.md") == std::string::npos)
        err("Part D must link to docs/lab/owner/owner-validation.md");

    for (const auto& e : errors) emit(e);
    if (!errors.empty()) return kExitDefects;
    emit("owner_walkthrough_check: OK (" + std::to_string(items) + " items, " + std::to_string(rows.size()) +
         " feedback entries)");
    return kExitOk;
}

// ---- planted cases (the former --self-test of the Python script) ----

const char* kFbTable = "| Date | Source | Owner's words | Decision |\n|---|---|---|---|\n";

struct Plant {
    std::string name;
    std::string (*mutate)(const std::string&);
};

std::string sub1(const std::string& t, const char* pattern, const char* fmt) {
    // re.sub(pattern, fmt, t, count=1, flags=re.M) on one line (pattern anchored with ^ in the original).
    std::string out;
    std::size_t start = 0;
    bool done = false;
    const std::regex re(pattern);
    while (start < t.size()) {
        const std::size_t nl = t.find('\n', start);
        const std::size_t end = nl == std::string::npos ? t.size() : nl + 1;
        std::string line = t.substr(start, end - start);
        // Python's re.M `$` matches before the line's newline; only a pattern that consumes the newline sees it.
        const bool keepNl = std::string_view(pattern).ends_with(R"(\n)");
        std::string nlTail;
        if (!keepNl && !line.empty() && line.back() == '\n') {
            line.pop_back();
            nlTail = "\n";
        }
        if (!done) {
            std::smatch m;
            if (std::regex_search(line, m, re, std::regex_constants::match_continuous)) {
                line = m.prefix().str() + m.format(fmt) + m.suffix().str();
                done = true;
            }
        }
        out += line + nlTail;
        start = end;
    }
    return out;
}

const std::vector<Plant>& plants() {
    using a11y::replaceAll;
    using a11y::replaceFirst;
    static const std::vector<Plant> p = {
        {"missing section", [](const std::string& t) { return replaceAll(t, "## Record form", "## Records"); }},
        {"marker", [](const std::string& t) { return replaceAll(t, kMarker, "Nothing yet."); }},
        {"time estimate", [](const std::string& t) { return replaceFirst(t, "**Time (estimate):**", "**Time:**"); }},
        {"bad item id", [](const std::string& t) { return sub1(t, R"(\| AU2 \|)", "| XX2 |"); }},
        {"missing item", [](const std::string& t) { return sub1(t, R"(\| HW3 \|.*\n)", ""); }},
        {"missing reference",
         [](const std::string& t) { return sub1(t, R"((\| US1 \|.*?)\]\(protocol\.md)", "$1](no-such-file.md"); }},
        {"status not pending", [](const std::string& t) { return sub1(t, R"((\| AC2 \|.*\| )pending( \|)$)", "$1passed$2"); }},
        {"performed without record",
         [](const std::string& t) {
             return sub1(t, R"((\| AU1 \|.*\| )pending( \|)$)", "$1performed (see records/AU1-2027-01-01.md)$2");
         }},
        {"feedback without source",
         [](const std::string& t) {
             return replaceAll(t, kNoFeedback, std::string(kFbTable) + "| 2027-01-02 | chat | liked it | none |");
         }},
        {"feedback bad date",
         [](const std::string& t) {
             return replaceAll(t, kNoFeedback, std::string(kFbTable) + "| yesterday | owner message 2027-01-02 | liked it | none |");
         }},
        {"no feedback statement", [](const std::string& t) { return replaceAll(t, kNoFeedback, "Feedback will follow."); }},
        {"claim",
         [](const std::string& t) {
             return replaceFirst(t, "## Record form\n", "## Record form\n\nUsers found the checklist easy.\n");
         }},
        {"email", [](const std::string& t) { return t + "\nContact: someone" + "@" + "example.org\n"; }},
        {"profile path", [](const std::string& t) { return t + "\nC:" + "\\" + "Us" + "ers\\someone\\x\n"; }},
        {"guide link",
         [](const std::string& t) {
             return replaceAll(t, "(../../../../owner/owner-validation.md#", "(../../../../../guides/daw-compatibility.md#");
         }},
    };
    return p;
}

// The copy tree of the Python self-test: the document, the guide, the records folder and every link/path target of
// the document as an empty file.
void writeBase(const fs::path& root, const std::string& base, const std::string& guide) {
    std::error_code ec;
    fs::create_directories(root / pathFromUtf8(kRecDir), ec);
    for (const auto& cell : a11y::findall(res().link, base)) {
        const fs::path tgt = root / pathFromUtf8(kDocDir) / pathFromUtf8(cell);
        fs::create_directories(tgt.parent_path(), ec);
        if (!fs::exists(tgt, ec)) ux::writeLf(tgt, "");
    }
    for (const auto& p : a11y::findall(res().path, base)) {
        const fs::path tgt = root / pathFromUtf8(p);
        fs::create_directories(tgt.parent_path(), ec);
        if (!fs::exists(tgt, ec)) ux::writeLf(tgt, "");
    }
    ux::writeLf(root / pathFromUtf8(kDoc), base);
    ux::writeLf(root / pathFromUtf8(kGuide), guide);
}

std::string slug(const std::string& s) { return ux::replaceAll(s, " ", "_"); }

int writePlants(const fs::path& repo, const fs::path& dir) {
    const auto base = ux::readUniversal(repo / pathFromUtf8(kDoc));
    const auto guide = ux::readUniversal(repo / pathFromUtf8(kGuide));
    if (!base || !guide) {
        std::cout << "owner-walkthrough: cannot read the checklist or the guide\n";
        return kExitError;
    }
    std::error_code ec;
    for (const auto& p : plants()) {
        const fs::path dest = dir / slug(p.name);
        fs::remove_all(dest, ec);
        writeBase(dest, *base, *guide);
        ux::writeLf(dest / pathFromUtf8(kDoc), p.mutate(*base));
    }
    fs::remove_all(dir / "clean_copy", ec);
    writeBase(dir / "clean_copy", *base, *guide);
    std::cout << "owner-walkthrough: " << plants().size() << " planted cases and clean_copy written to " << utf8(dir) << "\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    const auto base = ux::readUniversal(ctx.root / pathFromUtf8(kDoc));
    const auto guide = ux::readUniversal(ctx.root / pathFromUtf8(kGuide));
    if (!base || !guide) {
        std::cout << "ERROR unreadable input (" << ux::notFoundError(ctx.root / pathFromUtf8(base ? kGuide : kDoc)) << ")\n";
        c.expect("read", false, "unreadable input");
        return;
    }
    TempTree t("owner");
    writeBase(t.root(), *base, *guide);
    std::vector<std::string> lines;
    if (check(t.root(), &lines) != kExitOk) {
        std::cout << "self-test: the unmodified document must pass\n";
        c.expect("clean copy", false, lines.empty() ? "" : lines.front());
        return;
    }
    c.expect("clean copy", true);
    int failures = 0;
    for (const auto& p : plants()) {
        const std::string d = p.mutate(*base);
        if (d == *base) {
            std::cout << "self-test: plant '" << p.name << "' did not change anything\n";
            c.expect(p.name, false, "plant changed nothing");
            ++failures;
            continue;
        }
        ux::writeLf(t.root() / pathFromUtf8(kDoc), d);
        lines.clear();
        const bool detected = check(t.root(), &lines) != kExitOk;
        if (!detected) {
            std::cout << "self-test: defect '" << p.name << "' not detected\n";
            ++failures;
        }
        c.expect(p.name, detected, "planted defect not detected");
    }
    if (failures) {
        std::cout << "owner_walkthrough_check self-test: " << failures << " undetected\n";
        return;
    }
    std::cout << "owner_walkthrough_check self-test: OK (" << plants().size() << " planted defects detected)\n";
}

int run(const Context& ctx) {
    for (std::size_t k = 0; k + 1 < ctx.args.size(); ++k)
        if (ctx.args[k] == "--plant") return writePlants(ctx.root, pathFromUtf8(ctx.args[k + 1]));
    return check(ctx.root, nullptr);
}

}  // namespace

MG_REPO_CHECK(owner_walkthrough, "owner-walkthrough", "MG-569 owner walkthrough checklist (items, references, feedback)",
              run, selfTest);

}  // namespace mg::repo_check
