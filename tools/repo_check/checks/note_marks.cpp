// note-marks (CTest governance.research_note_marks and governance.research_note_marks_selftest, MG-3459): the page of
// research notes holds each of its notes exactly once. Other checks take one note of the page by its line
// `<!-- note: MG-nnn -->` (notetext::notePart); a missing, doubled, unknown or damaged line would hide a note from them.
//   mg_repo_check note-marks [--root DIR] [--page FILE]
// Reads one file; starts no process. Exit 0 no defects, 1 defects, 2 the page cannot be read.
#include <iostream>
#include <map>

#include "checks/note_text.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* const kPage = "docs/lab/engineering/research/studio-research-notes.md";
// A new note gets its id here in the same change.
const std::vector<std::string> kNotes = {
    "MG-304", "MG-305", "MG-306", "MG-307", "MG-308", "MG-310", "MG-314", "MG-315", "MG-316", "MG-337",
    "MG-339", "MG-351", "MG-355", "MG-495", "MG-496", "MG-521", "MG-551", "MG-568", "MG-569", "MG-571",
    "MG-580", "MG-581", "MG-583", "MG-588", "MG-613", "MG-622", "MG-623", "MG-635"};

int run(const Context& ctx) {
    const std::string given = optionValue(ctx, "--page");
    const std::string page = given.empty() ? kPage : given;
    const auto text = readText(ctx.root / pathFromUtf8(page));
    if (!text) {
        std::cerr << "error: cannot read " << page << "\n";
        return kExitError;
    }
    const std::string open = "<!-- note: ", close = " -->";
    std::map<std::string, int> seen;  // id, number of marks
    for (const auto& id : kNotes) seen[id] = 0;
    Reporter rep;
    int n = 0;
    for (const auto& line : splitLines(*text)) {
        ++n;
        if (!notetext::contains(line, "<!-- note")) continue;
        const bool whole = notetext::startsWith(line, open) && notetext::endsWith(line, close) &&
                           line.size() > open.size() + close.size();
        const std::string id = whole ? line.substr(open.size(), line.size() - open.size() - close.size()) : "";
        const auto it = seen.find(id);
        if (!whole)
            rep.defect(page, n, "damaged note line: " + line);
        else if (it == seen.end())
            rep.defect(page, n, "note " + id + " is not in the list of this check");
        else if (++it->second == 2)
            rep.defect(page, n, "note " + id + " is marked twice");
    }
    for (const auto& [id, count] : seen)
        if (count == 0) rep.defect(page, 0, "note " + id + " has no mark");
    if (rep.count() == 0) std::cout << "note marks: OK, " << kNotes.size() << " notes\n";
    return rep.finish();
}

void selfTest(Cases& c, const Context&) {
    std::string page = "# Notes\n";
    for (const auto& id : kNotes) page += "<!-- note: " + id + " -->\n## Note of " + id + "\ntext\n";
    const std::string mark = "<!-- note: MG-622 -->";
    TempTree t("note_marks");
    auto with = [&](const std::string& text) {
        t.write(kPage, text);
        Context k;
        k.root = t.root();
        return runCaptured(&run, k);
    };
    auto replaced = [&](const std::string& by) {
        std::string s = page;
        return s.replace(s.find(mark), mark.size(), by);
    };
    const Outcome ok = with(page);
    c.expect("clean", ok.exit == kExitOk && ok.contains("note marks: OK, 28 notes"));
    const Outcome gone = with(replaced(""));
    c.expect("own-mark-missing", gone.exit == kExitDefects && gone.contains("note MG-622 has no mark"));
    const Outcome twice = with(page + mark + "\nmore\n");
    c.expect("mark-doubled", twice.exit == kExitDefects && twice.contains("note MG-622 is marked twice"));
    const Outcome unknown = with(page + "<!-- note: MG-999 -->\n");
    c.expect("unknown-note", unknown.exit == kExitDefects && unknown.contains("note MG-999 is not in the list"));
    const Outcome damaged = with(replaced("<!-- note MG-622 -->"));
    c.expect("damaged-line", damaged.exit == kExitDefects && damaged.contains("damaged note line"));
    t.remove(kPage);
    Context none;
    none.root = t.root();
    c.expect("page-missing", runCaptured(&run, none).exit == kExitError);

    // notePart itself: the part of one feature, and nothing when its mark is missing or doubled.
    const std::string part = notetext::notePart(page, "MG-622");
    c.expect("part-is-the-own-note", notetext::contains(part, "Note of MG-622") && !notetext::contains(part, "MG-623"));
    c.expect("part-own-mark-missing", notetext::notePart(replaced(""), "MG-622").empty());
    c.expect("part-mark-doubled", notetext::notePart(page + mark + "\nmore\n", "MG-622").empty());
    c.expect("part-of-a-single-note-file", notetext::notePart("# One note\n", "MG-622") == "# One note\n");
}

}  // namespace

MG_REPO_CHECK(note_marks, "note-marks", "MG-3459: every note of the research notes page is marked exactly once", run,
              selfTest);

}  // namespace mg::repo_check
