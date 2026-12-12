// manuscript-markers (CTest governance.r8_manuscript_markers and governance.r8_manuscript_markers_selftest, MG-1120,
// Round 8 F43-D6): the table and number markers that `mg_evidence tables` and the drift check read
// (`<!-- r6:table <id> ... -->`, `<!-- r6:num <id> -->`) may not sit under an `## Appendix` heading of the paper's
// manuscript, nor in any extra file given with --also (research's topic-3 file once MG-1121 lands), because research's
// merge map moves the appendices out of the manuscript. Prints one line per marker
// `MARKER <file>:<line> <kind> <id> section=<heading>` and fails on any marker under an appendix heading or in an
// --also file.
//   mg_repo_check manuscript-markers [--root DIR] [--manuscript REL] [--also REL ...]
// Default manuscript docs/lab/paper/manuscript.md (the path tools/evidence/tables.h names). Reads only; starts no
// process. Exit 0 no defects, 1 defects, 2 input error (a named file cannot be read).
#include <iostream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kManuscript = "docs/lab/paper/manuscript.md";

struct Marker {
    int line = 0;
    std::string kind, id, section;
};

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }

std::vector<Marker> markers(std::string_view text) {
    std::vector<Marker> out;
    std::string section;
    int n = 0;
    for (const auto& line : splitLines(text)) {
        ++n;
        if (startsWith(line, "## ")) section = std::string(trim(line.substr(3)));
        std::size_t pos = 0;
        while ((pos = line.find("<!--", pos)) != std::string::npos) {
            std::string_view rest = std::string_view(line).substr(pos + 4);
            while (!rest.empty() && rest.front() == ' ') rest.remove_prefix(1);
            for (const char* kind : {"r6:table", "r6:num"}) {
                const std::string_view k(kind);
                if (startsWith(rest, k) && rest.size() > k.size() && rest[k.size()] == ' ') {
                    std::string_view id = rest.substr(k.size() + 1);
                    while (!id.empty() && id.front() == ' ') id.remove_prefix(1);
                    std::size_t end = 0;
                    while (end < id.size() && id[end] != ' ') ++end;
                    id = id.substr(0, end);
                    if (id.size() >= 3 && id.substr(id.size() - 3) == "-->") id.remove_suffix(3);
                    out.push_back({n, kind + 3, std::string(id), section});
                }
            }
            pos += 4;
        }
    }
    return out;
}

int run(const Context& ctx) {
    std::string manuscript = optionValue(ctx, "--manuscript");
    if (manuscript.empty()) manuscript = kManuscript;
    std::vector<std::pair<std::string, bool>> files = {{manuscript, false}};
    for (const auto& a : optionValues(ctx, "--also")) files.push_back({a, true});
    Reporter rep;
    int total = 0;
    for (const auto& [rel, extra] : files) {
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) {
            std::cerr << "error: cannot read " << rel << "\n";
            return kExitError;
        }
        for (const auto& m : markers(*text)) {
            ++total;
            std::cout << "MARKER " << rel << ":" << m.line << " " << m.kind << " " << m.id << " section=" << m.section << "\n";
            if (extra)
                rep.defect(rel, m.line, m.kind + " " + m.id + " in a file moved out of the manuscript");
            else if (startsWith(m.section, "Appendix"))
                rep.defect(rel, m.line, m.kind + " " + m.id + " under the heading '" + m.section + "'");
        }
    }
    std::cout << "manuscript-markers: " << total << " markers, " << rep.count() << " defects\n";
    return rep.finish();
}

// ---- self-test on planted roots ----

Outcome runOn(const TempTree& t, std::vector<std::string> args = {}) {
    Context k;
    k.root = t.root();
    k.args = std::move(args);
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    const std::string clean =
        "# Paper\n\n## 5. Results\n\n<!-- r6:table T1 E-01 -->\n| a |\n<!-- /r6:table -->\nValue <!-- r6:num E-01/n --> 3.\n\n"
        "## Appendix A. Notes\n\nPlain text without markers.\n";
    {
        TempTree t("ms_markers_clean");
        t.write(kManuscript, clean);
        const Outcome o = runOn(t);
        c.expect("clean-passes", o.exit == kExitOk && o.contains("MARKER docs/lab/paper/manuscript.md:5 table T1 section=5. Results") &&
                                     o.contains("manuscript-markers: 2 markers, 0 defects"));
    }
    {
        TempTree t("ms_markers_appendix");
        t.write(kManuscript, clean + "\n## Appendix G. Tables\n\n<!-- r6:num E-07/count -->\n");
        const Outcome o = runOn(t);
        c.expect("appendix-marker-fails", o.exit == kExitDefects &&
                                              o.contains("DEFECT docs/lab/paper/manuscript.md:16 num E-07/count under the heading 'Appendix G. Tables'"));
    }
    {
        TempTree t("ms_markers_also");
        t.write(kManuscript, clean);
        t.write("docs/lab/paper/technical-report.md", "# Report\n\n<!-- r6:table T9 E-09 -->\n");
        const Outcome o = runOn(t, {"--also", "docs/lab/paper/technical-report.md"});
        c.expect("moved-file-marker-fails", o.exit == kExitDefects &&
                                                o.contains("DEFECT docs/lab/paper/technical-report.md:3 table T9 in a file moved out of the manuscript"));
    }
    {
        TempTree t("ms_markers_missing");
        c.expect("missing-manuscript-is-input-error", runOn(t).exit == kExitError);
    }
}

}  // namespace

MG_REPO_CHECK(manuscript_markers, "manuscript-markers",
              "MG-1120: no r6:table or r6:num marker under an Appendix heading of the manuscript or in a moved file", run,
              selfTest);

}  // namespace mg::repo_check
