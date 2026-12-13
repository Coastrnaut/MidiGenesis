// handoff (CTest governance.handoff, governance.handoff_negative): MG-581 Round 3 handoff and MG-610/MG-612 Round 4
// handoff against the live ledger. Port of scripts/handoff_check.py (MG-851) with the same rules, lines and
// exit codes; its self-test cases are the planted cases below.
//   mg_repo_check handoff [--root DIR] [--ledger PATH] [--self-test] [--plant DIR]
// Checks docs/lab/engineering/rounds/round3/handoff.md and the newest checkpoint against the ledger:
//   H1 "## Status" names the research preview, the release HOLD and a source revision (hex, 8+ characters)
//   H2 "## Resume" has a fenced block with every resume command
//   H3 the one-shot prompt block names CLAUDE.md, the ledger and the checkpoints, with no attribution text
//   H4 "## Open work" names every ledger feature that is not pass; owner holds (MG-010, MG-135) are marked "hold"
//   H5 "## Owner actions" names every pending or blocked real-validation sub-gate
//   H6 "## Known limitations" rows cite existing evidence paths; required topics present
//   H7 "## Future backlog" has at least 5 numbered items, each naming an MG ID or a repository path
//   H8 the newest checkpoint has a "Next action" line, and a checkpoint links the handoff with the first resume command
//   H9 no user-profile path and no e-mail address in the handoff or the checkpoint
// When the ledger declares Round 4, docs/lab/engineering/rounds/round4/handoff.md is checked the same way (H10..H12),
// covering MG-582..MG-<round5.baseline_count> once Round 5 is declared. IDs listed as open that have passed since are
// 'info' lines. Exit 0 OK, 1 violations ('ERROR H<n> ...' lines), 2 missing input. Read-only, offline.
#include <algorithm>
#include <cstdio>
#include <tuple>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/handoff_text.h"

namespace mg::repo_check {
namespace {

namespace ho = handoff;

constexpr const char* kHandoff = "docs/lab/engineering/rounds/round3/handoff.md";
constexpr const char* kHandoff4 = "docs/lab/engineering/rounds/round4/handoff.md";
constexpr const char* kLegacy3 = "docs/round3/handoff.md";
constexpr const char* kLegacy4 = "docs/round4/handoff.md";
constexpr const char* kSpend = ".autonomy/evidence/real-runs-20261201/spend.md";
constexpr const char* kCheckpoints = ".autonomy/checkpoints";
constexpr const char* kLedger = ".autonomy/ledger.json";
const char* const kHolds[] = {"MG-010", "MG-135"};
// MG-867: the final reconciliation command is no longer required (retired; docs/lab/engineering/rounds/round6/
// retired-checks.md).
const char* const kResume[] = {"git pull --ff-only origin main", "python scripts/ledger.py validate",
                               "mg_repo_check release-readiness verify", "mg_repo_check handoff"};
const char* const kPromptNames[] = {"CLAUDE.md", ".autonomy/ledger.json", ".autonomy/checkpoints/"};
const std::vector<std::pair<std::string, std::string>> kTopics = {
    {"ci", R"(\bCI\b)"},
    {"performance", "performance"},
    {"accessibility", "accessib"},
    {"undocked", "undocked"},
    {"package", "package"},
    {"owner validation", "owner-only|owner validation"},
    {"real-provider runs", "real[- ]provider|MG-375"}};
// The Python order of SECTIONS (dict iteration order of the missing-section loop).
const char* const kSectionOrder[] = {"## Status", "## Resume", "## One-shot prompt for the next session",
                                     "## Open work", "## Owner actions", "## Known limitations", "## Future backlog"};
const char* const kSections4Extra[] = {"## What changed in Round 4", "## Real-run results"};

// REAL_GATES of scripts/ledger.py (keys; verbatim copy, also in tools/ledger/commands.cpp).
const std::set<std::string>& realGates() {
    static const std::set<std::string> g = {
        "MG-063", "MG-070", "MG-071", "MG-072", "MG-073", "MG-074", "MG-075", "MG-092", "MG-093", "MG-098",
        "MG-099", "MG-104", "MG-119", "MG-123", "MG-127", "MG-128", "MG-129", "MG-130", "MG-135", "MG-142",
        "MG-181", "MG-201", "MG-285", "MG-286", "MG-287", "MG-294", "MG-295", "MG-296", "MG-298", "MG-299",
        "MG-302", "MG-314", "MG-351", "MG-375", "MG-429", "MG-431", "MG-496", "MG-521", "MG-523", "MG-526",
        "MG-540", "MG-541", "MG-567", "MG-569", "MG-571", "MG-579", "MG-607", "MG-608", "MG-609", "MG-642"};
    return g;
}

// ROUND4_OWNER_CHECKS keys of the retired final reconciliation (verbatim copy, in order; MG-867).
const char* const kRound4OwnerChecks[] = {"NR-R4",     "HC-R4",      "AX-R4",       "SCREENSHOT-REVIEW",
                                          "LISTENING", "MIDI-DEVICE", "GPU-CONSOLE", "CLEAN-VM",
                                          "POWER-CUT", "ABLETON-IMPORT"};

struct Missing {
    std::string what;
};

bool links(const std::string& text, const std::string& path) {
    const std::string legacy = path == kHandoff ? kLegacy3 : path == kHandoff4 ? kLegacy4 : path;
    return text.find(path) != std::string::npos || text.find(legacy) != std::string::npos;
}

bool isCheckpointName(const std::string& n) {
    static const std::regex rx(R"(^\d{4}-\d{2}-\d{2}-\d{2}\.md$)");
    return std::regex_match(n, rx);
}

bool exists(const fs::path& root, const std::string& rel) {
    // Owner 2026-12-05: .autonomy/evidence/ is local only (not in git); a cited evidence path counts as present.
    if (rel.rfind(".autonomy/evidence/", 0) == 0) return true;
    std::error_code ec;
    return fs::exists(root / pathFromUtf8(rel), ec);
}

std::string strState(const py::Value& f) { return ho::pyStr(f.isObj() ? f.find("state") : nullptr); }
std::string strId(const py::Value& f) { return ho::pyStr(f.isObj() ? f.find("id") : nullptr); }
bool isPass(const py::Value& f) {
    const py::Value* s = f.isObj() ? f.find("state") : nullptr;
    return s && s->isStr() && s->str() == "pass";
}
std::string rvState(const py::Value& f) {
    const py::Value* rv = f.isObj() ? f.find("real_validation") : nullptr;
    if (!rv || !rv->truthy() || !rv->isObj()) return "None";
    return ho::pyStr(rv->find("state"));
}

std::optional<long long> mgNumber(const std::string& id) {
    static const std::regex rx(R"(MG-\d{3,})");
    if (!std::regex_match(id, rx)) return std::nullopt;
    return py::parseInt(id.substr(3));
}

// `|\s*KEY\s*|` anywhere (whitespace may include newlines).
bool keyCell(const std::string& s, const std::string& key) {
    std::size_t pos = 0;
    while ((pos = s.find(key, pos)) != std::string::npos) {
        std::size_t a = pos;
        while (a > 0 && ho::isPySpace(s[a - 1])) --a;
        std::size_t b = pos + key.size();
        while (b < s.size() && ho::isPySpace(s[b])) ++b;
        if (a > 0 && s[a - 1] == '|' && b < s.size() && s[b] == '|') return true;
        ++pos;
    }
    return false;
}

std::string readOrEmpty(const fs::path& p) { return py::readText(p).value_or(std::string()); }

void checkRound4(const fs::path& root, const py::Value& data, const std::string& r3Text,
                 const std::vector<std::string>& cps, std::vector<std::string>& errs, std::vector<std::string>& info) {
    const fs::path rp = root / pathFromUtf8(kHandoff4);
    std::error_code ec;
    if (!fs::is_regular_file(rp, ec)) {
        errs.push_back(std::string("ERROR H10 ") + kHandoff4 + " missing while the ledger declares Round 4");
        return;
    }
    const py::Value& r4 = data["round4"];
    const py::Value* bc = r4.find("baseline_count");
    const long long first = (bc && bc->truthy() ? bc->integer() : 581) + 1;
    const py::Value* block = data.find("round5");
    std::optional<long long> last;
    if (block && block->isObj()) {
        const py::Value* b5 = block->find("baseline_count");
        if (b5 && (b5->isInt() || b5->isBool())) last = b5->integer();
    }
    std::vector<const py::Value*> feats;
    for (const auto& f : data["features"].items()) {
        const auto n = mgNumber(strId(f));
        if (n && *n >= first) feats.push_back(&f);
    }
    if (last) {
        std::vector<const py::Value*> later, keep;
        for (const auto* f : feats) (*mgNumber(strId(*f)) > *last ? later : keep).push_back(f);
        feats = keep;
        if (!later.empty()) {
            char buf[160];
            std::snprintf(buf, sizeof buf, ") are outside the Round 4 handoff (MG-%03lld..MG-%03lld); their plan is autocreator.md",
                          first, *last);
            info.push_back("info: later-round records " + strId(*later.front()) + ".." + strId(*later.back()) + " (" +
                           std::to_string(later.size()) + buf);
        }
    }
    const std::string text = readOrEmpty(rp);
    std::map<std::string, std::optional<std::string>> secs;
    std::vector<std::string> order(std::begin(kSectionOrder), std::end(kSectionOrder));
    order.insert(order.end(), std::begin(kSections4Extra), std::end(kSections4Extra));
    for (const auto& h : order) secs[h] = ho::section(text, h);
    for (const auto& h : order)
        if (!secs[h]) errs.push_back(std::string("ERROR H10 ") + kHandoff4 + ": missing section '" + h + "'");
    const auto body = [&](const std::string& h) { return secs[h].value_or(std::string()); };
    const std::string st = body("## Status");
    if (!ho::hasResearchPreview(st) || st.find("HOLD") == std::string::npos || !ho::hasRevision(st))
        errs.push_back("ERROR H10 Round 4 status must state the research preview, the release HOLD and a source revision");
    const std::string resume = ho::fencedBlocks(body("## Resume"));
    for (const char* c : kResume)
        if (resume.find(c) == std::string::npos) errs.push_back(std::string("ERROR H10 Round 4 resume block lacks '") + c + "'");
    const std::string prompt = ho::fencedBlocks(body("## One-shot prompt for the next session"));
    std::vector<std::string> names(std::begin(kPromptNames), std::end(kPromptNames));
    names.push_back(kHandoff4);
    for (const auto& n : names)
        if (prompt.find(n) == std::string::npos) errs.push_back("ERROR H10 Round 4 one-shot prompt does not name " + n);
    if (ho::hasAttribution(prompt)) errs.push_back("ERROR H10 Round 4 one-shot prompt carries attribution text");
    const std::string openBody = body("## Open work");
    const auto openList = ho::mgIds(openBody);
    const std::set<std::string> openIds(openList.begin(), openList.end());
    std::map<std::string, const py::Value*> byId;
    for (const auto* f : feats) byId[strId(*f)] = f;
    for (const auto* f : feats)
        if (!isPass(*f) && !openIds.count(strId(*f)))
            errs.push_back("ERROR H10 " + strId(*f) + " (" + strState(*f) + ") is not listed under Round 4 '## Open work'");
    for (const auto& fid : openIds) {
        const auto it = byId.find(fid);
        if (it != byId.end() && isPass(*it->second))
            info.push_back("info: " + fid + " is listed as Round 4 open work but has passed since the handoff was written");
    }
    const std::string own = body("## Owner actions");
    const auto ownList = ho::mgIds(own);
    const std::set<std::string> ownIds(ownList.begin(), ownList.end());
    for (const auto* f : feats) {
        const std::string fid = strId(*f), rv = rvState(*f);
        if (realGates().count(fid) && (rv == "pending" || rv == "blocked") && !ownIds.count(fid))
            errs.push_back("ERROR H11 " + fid + " real-validation sub-gate (" + rv +
                           ") is not listed under Round 4 '## Owner actions'");
    }
    for (const char* key : kRound4OwnerChecks)
        if (!keyCell(own, key))
            errs.push_back(std::string("ERROR H11 owner check ") + key + " is not listed under Round 4 '## Owner actions'");
    const auto cited = ho::backticked(body("## Real-run results"));
    if (std::find(cited.begin(), cited.end(), kSpend) == cited.end())
        errs.push_back(std::string("ERROR H10 Round 4 real-run results do not cite ") + kSpend);
    for (const auto& p : cited)
        if (p.find('/') != std::string::npos && !exists(root, p))
            errs.push_back("ERROR H10 Round 4 real-run results cite a missing path " + p);
    const auto rows = ho::tableRows(body("## Known limitations"));
    if (rows.empty()) errs.push_back("ERROR H10 Round 4 known limitations table is empty");
    for (const auto& r : rows) {
        const auto paths = ho::backticked(r.empty() ? std::string() : r.back());
        if (paths.empty())
            errs.push_back("ERROR H10 Round 4 limitation '" + (r.empty() ? std::string() : r[0]) + "' cites no evidence path");
        for (const auto& p : paths)
            if (!exists(root, p)) errs.push_back("ERROR H10 Round 4 limitation '" + r[0] + "' cites a missing path " + p);
    }
    const auto items = ho::numberedItems(body("## Future backlog"));
    if (items.size() < 5)
        errs.push_back("ERROR H10 Round 4 future backlog has " + std::to_string(items.size()) +
                       " numbered items (at least 5)");
    if (r3Text.find("round4/handoff.md") == std::string::npos)
        errs.push_back(std::string("ERROR H12 ") + kHandoff + " does not link the Round 4 handoff (" + kHandoff4 + ")");
    const fs::path cdir = root / kCheckpoints;
    bool linked = cps.empty();  // owner 2026-12-05: checkpoints are no longer kept in git; checked where present
    for (const auto& n : cps) {
        const std::string t = readOrEmpty(cdir / n);
        if (links(t, kHandoff4) && t.find(kResume[0]) != std::string::npos) linked = true;
    }
    if (!linked) errs.push_back(std::string("ERROR H12 no checkpoint links ") + kHandoff4 + " with the resume command");
    int i = 0;
    for (const auto& ln : splitLines(text)) {
        ++i;
        if (ho::hasEmail(ln)) errs.push_back(std::string("ERROR H9 ") + kHandoff4 + ":" + std::to_string(i) + " e-mail address");
        if (ho::hasProfile(ln)) errs.push_back(std::string("ERROR H9 ") + kHandoff4 + ":" + std::to_string(i) + " user-profile path");
    }
}

// handoff_check.check: (errors, info); throws Missing.
std::pair<std::vector<std::string>, std::vector<std::string>> check(const fs::path& root,
                                                                    const std::optional<fs::path>& ledger) {
    std::vector<std::string> errs, info;
    std::error_code ec;
    const fs::path hp = root / pathFromUtf8(kHandoff);
    if (!fs::is_regular_file(hp, ec)) throw Missing{kHandoff};
    const fs::path lp = ledger ? *ledger : root / pathFromUtf8(kLedger);
    if (!fs::is_regular_file(lp, ec)) throw Missing{kLedger};
    std::string err;
    const auto ltext = py::readText(lp);
    std::optional<py::Value> parsed = ltext ? py::loads(*ltext, &err) : std::nullopt;
    if (!parsed) throw Missing{std::string(kLedger) + " unreadable: " + err};
    const py::Value data = *parsed;
    if (!data.isObj() || !data.find("features")) throw Missing{std::string(kLedger) + " unreadable: 'features'"};
    std::vector<const py::Value*> feats;
    for (const auto& f : data["features"].items()) feats.push_back(&f);
    // MG-582: this handoff covers Round 3 (MG-001..MG-<round3 total>); later records are information lines
    long long scope = 0;
    if (const py::Value* r3 = data.find("round3"); r3 && r3->isObj()) {
        const py::Value* b = r3->find("baseline_count");
        const py::Value* nw = r3->find("new_count");
        scope = (b && b->truthy() ? b->integer() : 0) + (nw && nw->truthy() ? nw->integer() : 0);
    }
    if (scope) {
        std::vector<const py::Value*> later, keep;
        for (const auto* f : feats) {
            const auto n = mgNumber(strId(*f));
            (n && *n > scope ? later : keep).push_back(f);
        }
        feats = keep;
        if (!later.empty()) {
            char buf[160];
            std::snprintf(buf, sizeof buf, ") are outside this Round 3 handoff (MG-001..MG-%03lld); their plan is autocreator.md",
                          scope);
            info.push_back("info: later-round records " + strId(*later.front()) + ".." + strId(*later.back()) + " (" +
                           std::to_string(later.size()) + buf);
        }
    }
    const std::string text = readOrEmpty(hp);
    std::map<std::string, std::optional<std::string>> secs;
    for (const char* h : kSectionOrder) secs[h] = ho::section(text, h);
    for (const char* h : kSectionOrder)
        if (!secs[h]) errs.push_back(std::string("ERROR H0 ") + kHandoff + ": missing section '" + h + "'");
    const auto body = [&](const std::string& h) { return secs[h].value_or(std::string()); };
    const std::string st = body("## Status");
    if (!ho::hasResearchPreview(st)) errs.push_back("ERROR H1 status does not state the research preview");
    if (st.find("HOLD") == std::string::npos) errs.push_back("ERROR H1 status does not state the release HOLD");
    if (!ho::hasRevision(st)) errs.push_back("ERROR H1 status names no source revision");
    const std::string resume = ho::fencedBlocks(body("## Resume"));
    for (const char* c : kResume)
        if (resume.find(c) == std::string::npos) errs.push_back(std::string("ERROR H2 resume block lacks '") + c + "'");
    const std::string prompt = ho::fencedBlocks(body("## One-shot prompt for the next session"));
    const bool promptBlank = py::strip(prompt).empty();
    if (promptBlank) errs.push_back("ERROR H3 no fenced one-shot prompt");
    for (const char* n : kPromptNames)
        if (!promptBlank && prompt.find(n) == std::string::npos)
            errs.push_back(std::string("ERROR H3 one-shot prompt does not name ") + n);
    if (ho::hasAttribution(prompt)) errs.push_back("ERROR H3 one-shot prompt carries attribution text");
    const std::string openBody = body("## Open work");
    const auto openList = ho::mgIds(openBody);
    const std::set<std::string> openIds(openList.begin(), openList.end());
    std::map<std::string, const py::Value*> byId;
    for (const auto* f : feats) byId[strId(*f)] = f;
    for (const auto* f : feats) {
        const std::string fid = strId(*f);
        if (!isPass(*f) && !openIds.count(fid))
            errs.push_back("ERROR H4 " + fid + " (" + strState(*f) + ") is not listed under '## Open work' (active task lost)");
    }
    for (const char* fid : kHolds) {
        const auto it = byId.find(fid);
        if (it == byId.end() || strState(*it->second) != "blocked") continue;
        std::string row;
        for (const auto& ln : splitLines(openBody))
            if (ln.find(fid) != std::string::npos) {
                row = ln;
                break;
            }
        if (py::lowerAscii(row).find("hold") == std::string::npos)
            errs.push_back(std::string("ERROR H4 ") + fid + " is an owner hold but its open-work row does not say 'hold'");
    }
    for (const auto& fid : openIds) {
        const auto it = byId.find(fid);
        if (it != byId.end() && isPass(*it->second))
            info.push_back("info: " + fid + " is listed as open work but has passed since the handoff was written");
    }
    const auto ownList = ho::mgIds(body("## Owner actions"));
    const std::set<std::string> ownIds(ownList.begin(), ownList.end());
    for (const auto* f : feats) {
        const std::string fid = strId(*f), rv = rvState(*f);
        if (realGates().count(fid) && (rv == "pending" || rv == "blocked") && !ownIds.count(fid))
            errs.push_back("ERROR H5 " + fid + " real-validation sub-gate (" + rv + ") is not listed under '## Owner actions'");
    }
    const auto rows = ho::tableRows(body("## Known limitations"));
    if (rows.empty()) errs.push_back("ERROR H6 known limitations table is empty");
    for (const auto& r : rows) {
        const auto paths = ho::backticked(r.empty() ? std::string() : r.back());
        if (paths.empty())
            errs.push_back("ERROR H6 limitation '" + (r.empty() ? std::string() : r[0]) + "' cites no evidence path");
        for (const auto& p : paths)
            if (!exists(root, p)) errs.push_back("ERROR H6 limitation '" + r[0] + "' cites a missing path " + p);
    }
    for (const auto& [topic, rx] : kTopics) {
        const std::regex re(rx, std::regex::icase);
        bool found = false;
        for (const auto& r : rows) {
            std::string joined;
            for (std::size_t k = 0; k < r.size() && k < 2; ++k) joined += (k ? " " : "") + r[k];
            if (std::regex_search(joined, re)) {
                found = true;
                break;
            }
        }
        if (!found) errs.push_back("ERROR H6 required limitation topic '" + topic + "' missing");
    }
    const auto items = ho::numberedItems(body("## Future backlog"));
    if (items.size() < 5)
        errs.push_back("ERROR H7 future backlog has " + std::to_string(items.size()) + " numbered items (at least 5)");
    static const std::regex pathRx(R"(`[\w./-]+`)");
    for (const auto& it : items)
        if (ho::mgIds(it).empty() && !std::regex_search(it, pathRx))
            errs.push_back("ERROR H7 backlog item without an MG ID or path: " + py::cpPrefix(it, 80));
    const fs::path cdir = root / kCheckpoints;
    std::vector<std::string> cps;
    if (fs::is_directory(cdir, ec))
        for (fs::directory_iterator d(cdir, ec), end; !ec && d != end; d.increment(ec)) {
            const std::string n = utf8(d->path().filename());
            if (isCheckpointName(n)) cps.push_back(n);
        }
    std::sort(cps.begin(), cps.end());
    std::string ctext;
    if (cps.empty()) {
        // Owner 2026-12-05: .autonomy/checkpoints/ is no longer kept in git (local only); H8/H12 apply where present.
        info.push_back("info: no checkpoint files in this checkout (not kept in git); H8 and H12 not checked");
    } else {
        ctext = readOrEmpty(cdir / cps.back());
        bool next = false;
        for (const auto& ln : splitLines(ctext)) {
            std::size_t k = 0;
            while (k < ln.size() && ln[k] == '*') ++k;
            if (ln.compare(k, 11, "Next action") == 0) next = true;
        }
        if (!next) errs.push_back("ERROR H8 newest checkpoint " + cps.back() + " has no 'Next action' line");
        bool linked = false;
        for (const auto& n : cps) {
            const std::string t = readOrEmpty(cdir / n);
            if (links(t, kHandoff) && t.find(kResume[0]) != std::string::npos) linked = true;
        }
        if (!linked) errs.push_back(std::string("ERROR H8 no checkpoint links ") + kHandoff + " with the resume command");
    }
    for (const auto& [name, t] : std::vector<std::pair<std::string, std::string>>{{kHandoff, text}, {"checkpoint", ctext}}) {
        int i = 0;
        for (const auto& ln : splitLines(t)) {
            ++i;
            if (ho::hasEmail(ln)) errs.push_back("ERROR H9 " + name + ":" + std::to_string(i) + " e-mail address");
            if (ho::hasProfile(ln)) errs.push_back("ERROR H9 " + name + ":" + std::to_string(i) + " user-profile path");
        }
    }
    if (const py::Value* r4 = data.find("round4"); r4 && r4->isObj()) checkRound4(root, data, text, cps, errs, info);
    return {errs, info};
}

std::optional<fs::path> ledgerArg(const Context& ctx) {
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == "--ledger") {
            std::error_code ec;
            return fs::absolute(pathFromUtf8(ctx.args[i + 1]), ec);
        }
    return std::nullopt;
}

int run(const Context& ctx);

// ---- planted cases (the self-test of the former scripts/handoff_check.py) ----

using Mutate = std::function<void(const fs::path&)>;

// fixture(): copies of the live handoffs, ledger, checkpoints and the evidence the limitations cite.
void fixture(const fs::path& dst, const fs::path& repo) {
    gov::copyFile(repo / pathFromUtf8(kHandoff), dst / pathFromUtf8(kHandoff));
    gov::copyFile(repo / pathFromUtf8(kLedger), dst / pathFromUtf8(kLedger));
    std::error_code ec0;
    // An empty folder counts as absent: copying it would leave the planted cases without a checkpoint.
    if (fs::is_directory(repo / kCheckpoints, ec0) && !fs::is_empty(repo / kCheckpoints, ec0)) {
        py::copyTree(repo / kCheckpoints, dst / kCheckpoints);
    } else {
        // Checkpoints are no longer kept in git (owner 2026-12-05): plant one valid checkpoint so the H8/H12 cases
        // still have something to break.
        py::writeText(dst / kCheckpoints / "2026-12-05-01.md",
                      std::string("# Checkpoint\n\n**Next action**: resume.\n\nSee [handoff](../../") + kHandoff +
                          ") and [Round 4 handoff](../../" + kHandoff4 + ").\n\n```\n" + kResume[0] + "\n```\n");
    }
    std::vector<std::string> cited = ho::backticked(ho::sectionOr(readOrEmpty(repo / pathFromUtf8(kHandoff)), "## Known limitations"));
    std::error_code ec;
    if (fs::is_regular_file(repo / pathFromUtf8(kHandoff4), ec)) {
        gov::copyFile(repo / pathFromUtf8(kHandoff4), dst / pathFromUtf8(kHandoff4));
        const std::string t4 = readOrEmpty(repo / pathFromUtf8(kHandoff4));
        const auto more = ho::backticked(ho::sectionOr(t4, "## Known limitations") + ho::sectionOr(t4, "## Real-run results"));
        cited.insert(cited.end(), more.begin(), more.end());
    }
    for (const auto& p : cited) {
        if (p.find('/') == std::string::npos && !exists(repo, p)) continue;
        const fs::path src = repo / pathFromUtf8(p), d = dst / pathFromUtf8(p);
        if (fs::is_regular_file(src, ec)) gov::copyFile(src, d);
        else if (fs::is_directory(src, ec)) fs::create_directories(d, ec);
    }
}

void ledgerEdit(const fs::path& root, const std::function<void(py::Value&)>& fn) {
    const fs::path p = root / pathFromUtf8(kLedger);
    auto d = ho::readLedger(p);
    if (!d) return;
    fn(*d);
    ho::writeLedger(p, *d);
}

// first_open(): a scoped (<= MG-581) feature that is not pass, pending first.
std::string firstOpen(const fs::path& ledgerFile) {
    const auto d = ho::readLedger(ledgerFile);
    if (!d) return {};
    std::vector<std::string> pending, other;
    for (const auto& f : (*d)["features"].items()) {
        const auto n = ho::idNumber(strId(f));
        if (!n || *n > 581) continue;
        const std::string s = strState(f);
        if (s == "pending") pending.push_back(strId(f));
        else if (s != "pass") other.push_back(strId(f));
    }
    pending.insert(pending.end(), other.begin(), other.end());
    return pending.empty() ? std::string() : pending.front();
}

// round4_open_id(): a not-passed Round 4 record (MG-582..MG-611), or the last one the handoff lists, reopened.
std::string round4OpenId(const fs::path& root) {
    const fs::path lp = root / pathFromUtf8(kLedger);
    auto d = ho::readLedger(lp);
    if (!d) return {};
    std::vector<py::Value*> r4;
    for (auto& f : (*d)["features"].items()) {
        const auto n = ho::idNumber(strId(f));
        if (n && *n > 581 && *n <= 611) r4.push_back(&f);
    }
    for (auto* f : r4)
        if (!isPass(*f)) return strId(*f);
    const std::string b = ho::sectionOr(readOrEmpty(root / pathFromUtf8(kHandoff4)), "## Open work");
    py::Value* listed = nullptr;
    for (auto* f : r4)
        if (b.find("| " + strId(*f) + " |") != std::string::npos) listed = f;
    if (!listed) {
        std::cout << "self-test: the Round 4 handoff lists no Round 4 record under Open work\n";
        return {};
    }
    listed->set("state", py::Value::string("pending"));
    listed->set("checks", py::Value::array());
    listed->set("evidence", py::Value::array());
    listed->set("source_revision", py::Value::null());
    ho::writeLedger(lp, *d);
    return strId(*listed);
}

void replaceInCheckpoints(const fs::path& root, const std::string& a, const std::string& a2, const std::string& b,
                          const std::string& b2) {
    for (const auto& p : gov::globExt(root / kCheckpoints, ".md")) {
        std::string t = readOrEmpty(p);
        t = py::replaceAll(py::replaceAll(t, a, a2), b, b2);
        py::writeText(p, t);
    }
}

// re.sub(pattern, repl, s, count=1, flags=re.M) for the three regex edits of the self-test.
void regexEditHold(const fs::path& root) {
    const fs::path p = root / pathFromUtf8(kHandoff);
    const std::string s = readOrEmpty(p);
    static const std::regex rx(R"((\| MG-135 \|[^\n]*?)\bhold\b)");
    const std::string s2 = std::regex_replace(s, rx, "$1open", std::regex_constants::format_first_only);
    if (s2 == s) std::cout << "self-test mutation did not apply: MG-135 hold\n";
    py::writeText(p, s2);
}

void removeLineStartingWith(const fs::path& root, const std::string& prefix) {
    const fs::path p = root / pathFromUtf8(kHandoff);
    std::string s = readOrEmpty(p);
    std::size_t pos = 0;
    while (pos < s.size()) {
        const std::size_t e = s.find('\n', pos);
        if (e == std::string::npos) break;  // the pattern needs the line's newline
        if (s.compare(pos, prefix.size(), prefix) == 0) {
            s.erase(pos, e + 1 - pos);
            py::writeText(p, s);
            return;
        }
        pos = e + 1;
    }
    std::cout << "self-test mutation did not apply: " << prefix << "\n";
}

void replaceLine(const fs::path& root, const std::string& line, const std::string& with) {
    const fs::path p = root / pathFromUtf8(kHandoff);
    std::string s = readOrEmpty(p);
    std::size_t pos = 0;
    while (pos <= s.size()) {
        if (s.compare(pos, line.size(), line) == 0) {
            s.replace(pos, line.size(), with);
            py::writeText(p, s);
            return;
        }
        const std::size_t e = s.find('\n', pos);
        if (e == std::string::npos) break;
        pos = e + 1;
    }
    std::cout << "self-test mutation did not apply: " << line << "\n";
}

std::vector<gov::Plant> plants(const fs::path& repo) {
    const std::string H = kHandoff, H4 = kHandoff4;
    struct C {
        std::string name, rule;
        Mutate mutate;
    };
    const auto edit = [](std::string rel, std::string from, std::string to) -> Mutate {
        return [=](const fs::path& r) { ho::editFile(r, rel, from, to); };
    };
    std::vector<C> cases = {
        {"open_item_dropped", "H4",
         [](const fs::path& r) {
             const std::string fid = firstOpen(r / pathFromUtf8(kLedger));
             ho::dropSectionLines(r, kHandoff, "## Open work", fid);
         }},
        {"ledger_gains_a_pending_feature", "H4",
         [](const fs::path& r) {
             const std::string openBody = ho::sectionOr(readOrEmpty(r / pathFromUtf8(kHandoff)), "## Open work");
             ledgerEdit(r, [&](py::Value& d) {
                 for (auto& x : d["features"].items())
                     if (isPass(x) && !realGates().count(strId(x)) && openBody.find(strId(x)) == std::string::npos) {
                         x.set("state", py::Value::string("pending"));
                         return;
                     }
             });
         }},
        {"hold_not_marked", "H4", regexEditHold},
        {"owner_action_dropped", "H5", [](const fs::path& r) { ho::dropSectionLines(r, kHandoff, "## Owner actions", "MG-351"); }},
        {"status_without_preview", "H1", edit(H, "research preview", "preview")},
        {"status_without_HOLD", "H1", edit(H, "HOLD", "open")},
        {"resume_command_missing", "H2", edit(H, "python scripts/ledger.py validate", "python scripts/ledger.py summary")},
        {"prompt_with_attribution", "H3",
         edit(H, "Read CLAUDE.md", std::string("Co-") + "Authored-" + "By: x\nRead CLAUDE.md")},
        {"prompt_without_ledger", "H3", edit(H, ".autonomy/ledger.json (current", "the ledger (current")},
        {"limitation_path_missing", "H6",
         edit(H, "`docs/lab/engineering/rounds/round3/performance/measured-results.md`",
              "`docs/lab/engineering/rounds/round3/performance/none.md`")},
        {"limitation_topic_missing", "H6", [](const fs::path& r) { removeLineStartingWith(r, "| Undocked"); }},
        {"backlog_too_short", "H7",
         [](const fs::path& r) { replaceLine(r, "## Future backlog\n", "## Future backlog\n\n## Removed\n"); }},
        {"stale_checkpoint", "H8",
         [](const fs::path& r) {
             py::writeText(r / kCheckpoints / "2099-01-01-01.md", "# Checkpoint\n\nNothing.\n");
         }},
        {"checkpoint_does_not_link_the_handoff", "H8",
         [](const fs::path& r) {
             replaceInCheckpoints(r, kHandoff, "docs/lab/engineering/rounds/round3/other.md", kLegacy3, "docs/round3/other.md");
         }},
        {"e-mail", "H9", edit(H, "## Status", std::string("## Status\n\nContact someone") + "@" + "example.org.")},
        {"profile_path", "H9", edit(H, "## Status", std::string("## Status\n\nSee C:") + "\\" + "Users\\someone\\notes.")},
        {"section_missing", "H0", edit(H, "## Owner actions", "## Owner things")},
    };
    std::error_code ec;
    if (fs::is_regular_file(repo / pathFromUtf8(kHandoff4), ec)) {
        const std::vector<C> r4 = {
            {"round_4_open_item_dropped", "H10",
             [](const fs::path& r) {
                 const std::string fid = round4OpenId(r);
                 ho::dropSectionLines(r, kHandoff4, "## Open work", fid);
             }},
            {"round_4_ledger_gains_a_pending_feature", "H10",
             [](const fs::path& r) {
                 ledgerEdit(r, [](py::Value& d) {
                     if (auto* f = ho::featureById(d, "MG-583")) f->set("state", py::Value::string("pending"));
                 });
             }},
            {"round_4_what-changed_section_missing", "H10", edit(H4, "## What changed in Round 4", "## Changes")},
            {"round_4_spend_ledger_not_cited", "H10", edit(H4, std::string("`") + kSpend + "`", "the spend ledger")},
            {"round_4_owner_sub-gate_dropped", "H11",
             [](const fs::path& r) { ho::dropSectionLines(r, kHandoff4, "## Owner actions", "MG-609"); }},
            {"round_4_owner_check_key_dropped", "H11",
             [](const fs::path& r) { ho::dropSectionLines(r, kHandoff4, "## Owner actions", "ABLETON-IMPORT"); }},
            {"round_3_handoff_does_not_link_round_4", "H12",
             [](const fs::path& r) {
                 const fs::path p = r / pathFromUtf8(kHandoff);
                 py::writeText(p, py::replaceAll(readOrEmpty(p), "round4/handoff.md", "round4/other.md"));
             }},
            {"no_checkpoint_links_the_round_4_handoff", "H12",
             [](const fs::path& r) {
                 replaceInCheckpoints(r, kHandoff4, "docs/lab/engineering/rounds/round4/other.md", kLegacy4,
                                      "docs/round4/other.md");
             }},
            {"round_4_profile_path", "H9",
             edit(H4, "## Status", std::string("## Status\n\nSee C:") + "\\" + "Users\\someone\\notes.")},
        };
        cases.insert(cases.end(), r4.begin(), r4.end());
    }
    std::vector<gov::Plant> p;
    p.push_back({"baseline", [](const fs::path& d, const fs::path& rp) { fixture(d, rp); }, 0, {"handoff: OK"}});
    for (const auto& c : cases)
        p.push_back({c.name,
                     [m = c.mutate](const fs::path& d, const fs::path& rp) {
                         fixture(d, rp);
                         m(d);
                     },
                     1, {"ERROR " + c.rule + " "}});
    // a feature recorded as pass after the handoff: info only, no error
    const std::string fid = firstOpen(repo / pathFromUtf8(kLedger));
    p.push_back({"passed_since_is_info_only",
                 [fid](const fs::path& d, const fs::path& rp) {
                     fixture(d, rp);
                     ledgerEdit(d, [&](py::Value& doc) {
                         if (auto* f = ho::featureById(doc, fid)) f->set("state", py::Value::string("pass"));
                     });
                 },
                 0, {"info: " + fid + " ", "handoff: OK"}});
    p.push_back({"missing_handoff",
                 [](const fs::path& d, const fs::path& rp) {
                     fixture(d, rp);
                     std::error_code e;
                     fs::remove(d / pathFromUtf8(kHandoff), e);
                 },
                 2, {"handoff: missing input"}});
    return p;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return gov::writePlants(plants(ctx.root), *dir, ctx.root, "handoff");
    std::vector<std::string> errs, info;
    try {
        std::tie(errs, info) = check(ctx.root, ledgerArg(ctx));
    } catch (const Missing& m) {
        std::cout << "handoff: missing input " << m.what << "\n";
        return kExitError;
    }
    for (const auto& i : info) std::cout << i << "\n";
    for (const auto& e : errs) std::cout << e << "\n";
    if (!errs.empty()) {
        std::cout << "handoff: " << errs.size() << " violation(s)\n";
        return kExitDefects;
    }
    std::cout << "handoff: OK (open work and owner actions complete against the ledger, limitations cite evidence, "
                 "checkpoint current; "
              << info.size() << " item(s) passed since)\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    const int before = c.failed();
    const auto ps = plants(ctx.root);
    gov::runPlants(c, ps, ctx.root, &run);
    if (c.failed() == before) std::cout << "handoff selftest: all " << ps.size() - 1 << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(handoff, "handoff", "MG-581/MG-610 Round 3 and Round 4 handoffs against the ledger", run, selfTest);

}  // namespace mg::repo_check
