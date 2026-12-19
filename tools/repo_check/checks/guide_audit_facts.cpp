// guide-audit-facts (CTest docs.guide_audit_facts, docs.guide_audit_facts_negative; MG-849): user-guide
// facts against recorded evidence and code (RP-178 bug audit F8-02, F8-03). Port of the former
// scripts/guide_audit_facts_check.py with the same checks, defect lines and exit codes; its self-test mutations are the
// planted cases below.
//   mg_repo_check guide-audit-facts [--root DIR] [--self-test] [--plant DIR]
//   F8-02  the song and album guide (folded into docs/guides/ai-composer.md), section "## Budget": cites the recorded real song run
//          (.autonomy/evidence/MG-642/real-song/summary.json, which must exist), and the per-song figure on the
//          "one song" line is at least the recorded campaign_totals.claude.known_cost_usd; the guide no longer says
//          that no real run has been recorded.
//   F8-03  docs/guides/troubleshooting.md: no outdated "cannot recover" text; links architecture/README.md#after-a-crash
//          (the heading must exist in the workspace format part of docs/architecture/README.md), and
//          every recovery prompt it quotes is a string in src/gui/recovery_prompt.cpp. The full copy folded into the
//          same page cites test_studio_recovery (the page's own text cites no tests since RP-186) and the test source
//          must exist.
// Folded parts (owner decision 97, phase 2 wave 1; folded_doc.h) are named `<page>#<part anchor>` and read as the page
// was before the fold.
// Output: one `<ID> <file> <detail>` line per defect, then `guide audit facts: C checks, D defects`. Exit 0 clean,
// 1 defects. --plant DIR writes each planted input set as its own root (parity record). No network, no process start.
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/folded_doc.h"
#include "helpers/py_json.h"
#include "repo_check.h"
#include "ux_json.h"

namespace mg::repo_check {
namespace {

// The public troubleshooting page keeps the recovery text and link, its folded full copy keeps the test citation.
const std::string kSongGuide = "docs/guides/ai-composer.md#reference-making-a-full-song-and-an-album-mg-640";
const std::string kTrouble = "docs/guides/troubleshooting.md";
const std::string kTroubleCited = "docs/guides/troubleshooting.md#reference-troubleshooting";
const std::string kWsFormat = "docs/architecture/README.md#reference-song-workspace-format";
const std::map<std::string, std::string> kParts = {
    {kSongGuide, "## Reference: Making a full song and an album (MG-640)"},
    {kTroubleCited, "## Reference: Troubleshooting"},
    {kWsFormat, "## Reference: Song workspace format"}};
const std::string kCrashLink = "architecture/README.md#after-a-crash";
const std::string kMainWindow = "src/gui/recovery_prompt.cpp";  // MG-1632: the start-up prompts live here
const std::string kRunRecord = ".autonomy/evidence/MG-642/real-song/summary.json";
// Owner 2026-12-05: .autonomy/evidence/ is local only (not in git); without it the tracked byte copy is read.
const std::string kRunRecordCopy = "tests/fixtures/records/MG-642/real-song/summary.json";
const std::string kRecoveryTest = "tests/gui/test_studio_recovery.cpp";
const std::vector<std::string> kStaleRun = {"No real full-song run has been recorded", "no real run is recorded yet",
                                            "no real\n  run is recorded yet"};
const std::vector<std::string> kStaleRecovery = {"does not offer the *Recover* prompt", "cannot load it yet"};
const std::vector<std::string> kPrompts = {"Recover song", "A recovery journal was found. Restore the last autosaved state?"};

using Files = std::map<std::string, std::optional<std::string>>;
using Record = std::optional<py::Value>;  // nullopt: missing, unreadable or JSON null

std::string get(const Files& fs, const std::string& rel) {
    const auto it = fs.find(rel);
    return it == fs.end() || !it->second ? std::string() : *it->second;
}

// Text after the `## <heading>\b...` line up to the next `## ` line ("" when missing).
std::string section(const std::string& text, const std::string& heading) {
    const std::string head = "## " + heading;
    std::size_t p = 0;
    while (p <= text.size()) {
        if (text.compare(p, head.size(), head) == 0) {
            const std::size_t after = p + head.size();
            const bool boundary = after >= text.size() || !(ux::isAlnum(text[after]) || text[after] == '_');
            if (boundary) {
                std::size_t end = text.find('\n', after);
                if (end == std::string::npos) end = text.size();
                // next "^## " in text[end:] (position 0 of the slice counts as a line start)
                std::size_t q = end;
                while (q < text.size()) {
                    if ((q == end || text[q - 1] == '\n') && text.compare(q, 3, "## ") == 0) return text.substr(end, q - end);
                    ++q;
                }
                return text.substr(end);
            }
        }
        const auto nl = text.find('\n', p);
        if (nl == std::string::npos) break;
        p = nl + 1;
    }
    return std::string();
}

std::set<std::string> anchors(const std::string& text) {
    std::set<std::string> out;
    std::size_t p = 0;
    while (p < text.size()) {
        std::size_t e = text.find('\n', p);
        if (e == std::string::npos) e = text.size();
        const std::string line = text.substr(p, e - p);
        std::size_t h = 0;
        while (h < line.size() && line[h] == '#') ++h;
        std::size_t s = h;
        while (s < line.size() && line[s] == ' ') ++s;
        if (h > 0 && s > h) {
            std::string group;
            std::size_t te = line.size();
            while (te > s && ux::isSpace(line[te - 1])) --te;
            if (te > s) group = line.substr(s, te - s);
            else if (s - h >= 2) group = " ";
            if (!group.empty()) {
                std::string slug;
                for (char c : ux::pyLower(group)) {
                    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') slug += c;
                    else if (c == ' ') slug += '-';
                }
                out.insert(slug);
            }
        }
        p = e + 1;
    }
    return out;
}

struct Result {
    int checks = 0;
    std::vector<std::string> defects;
};

// load() records a named folded part that is missing from its kept page under this key prefix (owner decision 97, M1).
const std::string kMissingKey = "#missing:";

Result check(const Files& files, const Record& record) {
    Result r;
    auto need = [&](bool cond, const std::string& fid, const std::string& path, const std::string& detail) {
        ++r.checks;
        if (!cond) r.defects.push_back(fid + " " + path + " " + detail);
    };
    for (const auto& [key, text] : files)
        if (key.rfind(kMissingKey, 0) == 0) r.defects.push_back(text.value_or(key));
    const std::string song = get(files, kSongGuide);
    const std::string budget = section(song, "Budget");
    need(!budget.empty(), "F8-02", kSongGuide, "no '## Budget' section");
    need(budget.find(kRunRecord) != std::string::npos, "F8-02", kSongGuide, "Budget section does not cite " + kRunRecord);
    need(record.has_value(), "F8-02", kRunRecord, "recorded real song run missing or unreadable");
    std::optional<double> recorded;
    if (record) {
        try {
            const py::Value& v = (*record)["campaign_totals"]["claude"]["known_cost_usd"];
            if (v.isNumber()) recorded = v.num();
            else if (v.isStr()) {
                recorded = py::parseFloat(v.str());
                if (!recorded) throw std::runtime_error("ValueError");
            } else throw std::runtime_error("TypeError");
        } catch (const std::exception&) {
            recorded.reset();
            need(false, "F8-02", kRunRecord, "campaign_totals.claude.known_cost_usd missing");
        }
    }
    std::vector<std::string> lines;
    for (const auto& ln : splitLines(budget))
        if (py::strip(ln).rfind("- one song", 0) == 0) lines.push_back(ln);
    need(!lines.empty(), "F8-02", kSongGuide, "Budget section has no '- one song' line");
    if (!lines.empty() && recorded) {
        static const std::regex usd(R"(([0-9]+(?:\.[0-9]+)?) USD)");
        std::vector<double> figures;
        for (std::sregex_iterator m(lines[0].begin(), lines[0].end(), usd), e; m != e; ++m)
            figures.push_back(*py::parseFloat((*m)[1].str()));
        double mx = 0;
        for (std::size_t k = 0; k < figures.size(); ++k) mx = k == 0 ? figures[k] : std::max(mx, figures[k]);
        need(!figures.empty() && mx >= *recorded, "F8-02", kSongGuide,
             "per-song figure " + (figures.empty() ? std::string("none") : py::floatRepr(mx)) + " USD is below the recorded " +
                 py::floatRepr(*recorded) + " USD");
    }
    for (const auto& stale : kStaleRun)
        need(song.find(stale) == std::string::npos, "F8-02", kSongGuide, "outdated statement: " + ux::pyRepr(stale));

    const std::string trouble = get(files, kTrouble);
    need(!trouble.empty(), "F8-03", kTrouble, "missing");
    for (const auto& stale : kStaleRecovery)
        need(trouble.find(stale) == std::string::npos, "F8-03", kTrouble, "outdated statement: " + ux::pyRepr(stale));
    need(trouble.find(kCrashLink) != std::string::npos, "F8-03", kTrouble, "no link to " + kCrashLink);
    need(anchors(get(files, kWsFormat)).count("after-a-crash") != 0, "F8-03", kWsFormat, "no 'After a crash' heading");
    need(get(files, kTroubleCited).find("test_studio_recovery") != std::string::npos, "F8-03", kTroubleCited,
         "does not cite test_studio_recovery");
    const auto rt = files.find(kRecoveryTest);
    need(rt != files.end() && rt->second.has_value(), "F8-03", kRecoveryTest, "cited test source missing");
    const std::string code = get(files, kMainWindow);
    const std::string flat = ux::join(py::split(trouble), " ");
    for (const auto& prompt : kPrompts) {
        if (flat.find(prompt) != std::string::npos)
            need(code.find(prompt) != std::string::npos, "F8-03", kTrouble,
                 "quoted prompt " + ux::pyRepr(prompt) + " is not in " + kMainWindow);
        else
            need(false, "F8-03", kTrouble, "does not name the studio prompt " + ux::pyRepr(prompt));
    }
    return r;
}

const std::vector<std::string>& inputs() {
    static const std::vector<std::string> v = {kSongGuide, kTrouble, kTroubleCited, kWsFormat, kMainWindow, kRecoveryTest};
    return v;
}
std::string baseOf(const std::string& rel) { return rel.substr(0, rel.find('#')); }
std::string headingOf(const std::string& rel) {
    const auto part = kParts.find(rel);
    return part == kParts.end() ? std::string() : part->second;
}

// Reads every input as the page it was before the fold; a missing named part is a defect, never the whole page.
void load(const fs::path& root, Files& files, Record& record) {
    for (const auto& rel : inputs()) {
        files[rel] = ux::readUniversal(root / pathFromUtf8(baseOf(rel)));
        if (!files[rel] || (rel.find('#') == std::string::npos && rel != kTrouble)) continue;
        const folded::Region region = folded::region(*files[rel], headingOf(rel));
        if (region.found) {
            *files[rel] = folded::pageText(region);
        } else {
            files[kMissingKey + rel] = folded::missingPart(baseOf(rel), headingOf(rel));
            files[rel] = std::nullopt;
        }
    }
    record.reset();
    auto raw = readText(root / pathFromUtf8(kRunRecord));
    if (!raw) raw = readText(root / pathFromUtf8(kRunRecordCopy));
    if (!raw) return;
    auto v = py::loads(*raw);
    if (v && !v->isNull()) record = std::move(*v);
}

// ---------------------------------------------------------------------------------------------- planted cases
struct Plant {
    std::string name;
    std::function<void(Files&, Record&)> mutate;
};

std::function<void(Files&, Record&)> sub(const std::string& rel, const std::string& from, const std::string& to) {
    return [=](Files& fs, Record&) { fs[rel] = ux::replaceAll(get(fs, rel), from, to); };
}

const std::vector<Plant>& plants() {
    static const std::vector<Plant> p = {
        {"uncited run record", sub(kSongGuide, kRunRecord, "the run record")},
        {"old per-song estimate",
         [](Files& fs, Record&) {
             // re.sub(r"(?m)^- one song.*$", ...)
             const std::string text = get(fs, kSongGuide);
             std::string res;
             std::size_t pos = 0;
             while (pos <= text.size()) {
                 std::size_t e = text.find('\n', pos);
                 const bool last = e == std::string::npos;
                 if (last) e = text.size();
                 std::string line = text.substr(pos, e - pos);
                 if (line.rfind("- one song", 0) == 0) line = "- one song: about 4 to 7 Claude calls (about 0.10 to 0.25 USD);";
                 res += line;
                 if (last) break;
                 res += '\n';
                 pos = e + 1;
             }
             fs[kSongGuide] = res;
         }},
        {"recorded cost above the guide figure",
         [](Files&, Record& rec) {
             if (rec) (*rec)["campaign_totals"]["claude"].set("known_cost_usd", py::Value::real(1000.0));
         }},
        {"missing run record", [](Files&, Record& rec) { rec.reset(); }},
        {"no real run sentence", sub(kSongGuide, "## Budget\n", "## Budget\n\nNo real full-song run has been recorded yet.\n")},
        {"no Budget section", sub(kSongGuide, "## Budget\n", "## Spending\n")},
        {"cannot recover text",
         sub(kTrouble, "## After a crash\n", "## After a crash\n\nThe studio does not offer the *Recover* prompt at startup.\n")},
        {"missing workspace recovery link", sub(kTrouble, kCrashLink, "architecture/README.md")},
        {"missing After a crash heading", sub(kWsFormat, "## After a crash", "## Crashes")},
        {"uncited recovery test", sub(kTroubleCited, "test_studio_recovery", "a test")},
        {"missing recovery test source", [](Files& fs, Record&) { fs[kRecoveryTest] = std::nullopt; }},
        {"prompt not in code", sub(kMainWindow, "Recover song", "Restore song")},
    };
    return p;
}

// Planted roots are written in the kept form: each planted page is spliced back into its kept page.
int writePlants(const fs::path& root, const fs::path& dir) {
    Files files;
    Record record;
    load(root, files, record);
    std::map<std::string, std::string> kept;
    for (const auto& rel : inputs())
        if (const auto t = ux::readUniversal(root / pathFromUtf8(baseOf(rel)))) kept[baseOf(rel)] = *t;
    int k = 0;
    for (const auto& p : plants()) {
        Files fs = files;
        Record rec = record;
        p.mutate(fs, rec);
        char idx[8];
        std::snprintf(idx, sizeof idx, "%02d", ++k);
        std::string name = idx + std::string("-") + p.name;
        for (char& ch : name)
            if (ch == ' ') ch = '_';
        const fs::path out = dir / pathFromUtf8(name);
        std::error_code ec;
        fs::remove_all(out, ec);
        std::map<std::string, std::optional<std::string>> pages(kept.begin(), kept.end());
        for (const auto& rel : inputs()) {
            const auto it = fs.find(rel);
            if (it == fs.end() || !it->second) {
                if (rel.find('#') == std::string::npos) pages[rel] = std::nullopt;  // a planted missing file
                continue;
            }
            auto& page = pages[baseOf(rel)];
            if (rel.find('#') == std::string::npos && rel != kTrouble) page = *it->second;
            else if (page) {
                const folded::Region region = folded::region(*page, headingOf(rel));
                if (region.found) page = folded::splice(region, *it->second);  // never over the whole kept page
            }
        }
        for (const auto& [rel, text] : pages)
            if (text) ux::writeLf(out / pathFromUtf8(rel), *text);
        if (rec) ux::writeLf(out / pathFromUtf8(kRunRecord), py::dumps(*rec, 2, false) + "\n");
    }
    std::cout << "guide-audit-facts: " << plants().size() << " planted roots written to " << utf8(dir) << "\n";
    return kExitOk;
}

int run(const Context& ctx) {
    for (std::size_t k = 0; k + 1 < ctx.args.size(); ++k)
        if (ctx.args[k] == "--plant") return writePlants(ctx.root, pathFromUtf8(ctx.args[k + 1]));
    Files files;
    Record record;
    load(ctx.root, files, record);
    const auto r = check(files, record);
    for (const auto& d : r.defects) std::cout << d << "\n";
    std::cout << "guide audit facts: " << r.checks << " checks, " << r.defects.size() << " defects\n";
    return r.defects.empty() ? kExitOk : kExitDefects;
}

void selfTest(Cases& c, const Context& ctx) {
    Files files;
    Record record;
    load(ctx.root, files, record);
    const auto base = check(files, record);
    if (!base.defects.empty()) {
        for (const auto& d : base.defects) std::cout << d << "\n";
        std::cout << "guide audit facts selftest: the live documents have defects; fix them first\n";
        c.expect("live documents clean", false, "live documents have defects");
        return;
    }
    int missed = 0;
    for (const auto& p : plants()) {
        Files fs = files;
        Record rec = record;
        p.mutate(fs, rec);
        const bool hit = !check(fs, rec).defects.empty();
        if (!hit) {
            ++missed;
            std::cout << "MISSED " << p.name << "\n";
        }
        c.expect(p.name, hit, "planted defect not detected");
    }
    if (missed) {
        std::cout << "guide audit facts selftest: " << missed << " of " << plants().size() << " defects missed\n";
        return;
    }
    std::cout << "guide audit facts selftest: all " << plants().size() << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(guide_audit_facts, "guide-audit-facts", "RP-178 F8-02/F8-03 user-guide facts against recorded evidence and code",
              run, selfTest);

}  // namespace mg::repo_check
