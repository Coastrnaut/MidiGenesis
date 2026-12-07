// track-b-runbook (CTest docs.r7_track_b_runbook, MG-993, Round 7 L4): the Track B runbook states the rules the
// reproduction plan relies on and links the research-owned comparison rules.
//   mg_repo_check track-b-runbook [--root DIR] [--runbook REL]
// Default page: docs/lab/engineering/rounds/round7/track-b-runbook.md. Requirements: a relative link to
// reproduction-rules.md that resolves, every relative link and anchor on the page resolves, and these phrases
// (case-insensitive): "run of record is windows only", "any patch invalidates", "after the windows run of record",
// "mg_evidence bundle compare", "equiv compare", "midigenesis-out", "library_unspecified".
// Defects (`DEFECT <file>:<line> <text>`, exit 1); exit 2 when the page cannot be read.
#include <array>
#include <iostream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kRunbookRel = "docs/lab/engineering/rounds/round7/track-b-runbook.md";

struct Phrase {
    const char* text;
    const char* why;
};
constexpr std::array<Phrase, 7> kPhrases = {{
    {"run of record is windows only", "the statement that the run of record is Windows only"},
    {"any patch invalidates", "the no-patch rule (any patch invalidates the track)"},
    {"after the windows run of record", "the order (Track B runs after the Windows run of record)"},
    {"mg_evidence bundle compare", "the bundle comparator"},
    {"equiv compare", "the equivalence comparator"},
    {"midigenesis-out", "the private results repository for outputs"},
    {"library_unspecified", "the library_unspecified mismatch cause"},
}};

std::string argValue(const Context& ctx, std::string_view name) {
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == name) return ctx.args[i + 1];
    return {};
}

bool endsWith(const std::string& s, std::string_view p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}

int run(const Context& ctx) {
    std::string rel = argValue(ctx, "--runbook");
    if (rel.empty()) rel = kRunbookRel;
    const auto text = readText(ctx.root / pathFromUtf8(rel));
    if (!text) {
        std::cout << "track-b-runbook: cannot read " << rel << "\n";
        return kExitError;
    }
    Reporter rep;
    // Flatten line breaks so a phrase wrapped across two lines still counts.
    std::string flat = asciiLower(*text);
    for (auto& ch : flat)
        if (ch == '\n' || ch == '\r') ch = ' ';
    std::string squeezed;
    for (const char ch : flat)
        if (!(ch == ' ' && !squeezed.empty() && squeezed.back() == ' ')) squeezed += ch;
    for (const auto& p : kPhrases)
        if (squeezed.find(p.text) == std::string::npos)
            rep.defect(rel, 1, std::string("runbook lacks ") + p.why + " ('" + p.text + "')");

    bool rulesLink = false;
    for (const auto& l : markdownLinks(*text)) {
        std::string target = l.target.substr(0, l.target.find('#'));
        if (endsWith(target, "reproduction-rules.md")) rulesLink = true;
    }
    const auto broken = brokenLinks(ctx.root, rel);
    for (const auto& d : broken) rep.defect(d.file, d.line, d.text);
    if (!rulesLink)
        rep.defect(rel, 1, "runbook lacks a link to reproduction-rules.md (the comparison rules)");
    if (rep.count() == 0)
        std::cout << "track b runbook: OK requirements=" << (kPhrases.size() + 1) << "\n";
    return rep.finish();
}

// ---- self-test ----

const char* kGood =
    "# Track B runbook\n\nComparison rules: [reproduction-rules.md](../rules/reproduction-rules.md).\n"
    "The run of record is Windows only. Any patch invalidates the track. Track B runs after the Windows run of\n"
    "record. Comparators: `mg_evidence bundle compare` and `equiv compare`. Outputs go to MidiGenesis-out.\n"
    "Causes include library_unspecified.\n";

Outcome runPage(const std::string& page) {
    TempTree tree("track_b_runbook");
    tree.write("docs/rules/reproduction-rules.md", "# Rules\n");
    tree.write("docs/book/runbook.md", page);
    Context k;
    k.root = tree.root();
    k.args = {"--runbook", "docs/book/runbook.md"};
    return runCaptured(&run, k);
}

std::string without(std::string page, const std::string& cut) {
    const auto at = page.find(cut);
    if (at != std::string::npos) page.erase(at, cut.size());
    return page;
}

void selfTest(Cases& c, const Context&) {
    {
        const auto o = runPage(kGood);
        c.expect("complete-runbook-passes", o.exit == kExitOk && o.contains("track b runbook: OK"));
    }
    {
        const auto o = runPage(without(kGood, "[reproduction-rules.md](../rules/reproduction-rules.md)"));
        c.expect("missing-rules-link-fails", o.exit == kExitDefects && o.contains("lacks a link to reproduction-rules.md"));
    }
    {
        const auto o = runPage(without(kGood, "The run of record is Windows only. "));
        c.expect("missing-windows-only-statement-fails",
                 o.exit == kExitDefects && o.contains("the run of record is Windows only"));
    }
    {
        std::string page = kGood;
        page.replace(page.find("../rules/reproduction-rules.md"), 30, "../rulez/reproduction-rules.md");
        const auto o = runPage(page);
        c.expect("broken-rules-link-fails", o.exit == kExitDefects && !o.contains("lacks a link"),
                 "a link that does not resolve is a defect even when it names the rules file");
    }
    {
        TempTree tree("track_b_runbook_missing");
        Context k;
        k.root = tree.root();
        c.expect("unreadable-runbook-exit-2", runCaptured(&run, k).exit == kExitError);
    }
}

}  // namespace

MG_REPO_CHECK(track_b_runbook, "track-b-runbook",
              "MG-993: the Track B runbook links reproduction-rules.md and states the Windows-only record rules", run,
              selfTest);

}  // namespace mg::repo_check
