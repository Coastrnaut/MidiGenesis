// MG-4342: the public pages and the program's own texts say what private marks do now, with the limits, and nothing more. Qt-free;
// reads the pages of the source tree only. Case: pages <root>.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/ai/private_gate.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "private_canary.h"

using namespace mg;
using namespace mg::ai;
namespace fs = std::filesystem;
namespace pc = private_canary;

namespace {

int g_failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::fprintf(stderr, "CHECK failed: %s\n", what.c_str());
    ++g_failures;
}

// The text with every run of white space as one space, so that a line break doesn't hide a sentence.
std::string flat(const std::string& text) {
    std::string out;
    for (char ch : text) {
        const bool space = ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t';
        if (space && (out.empty() || out.back() == ' ')) continue;
        out += space ? ' ' : ch;
    }
    return out;
}

std::string page(const fs::path& file) {
    auto text = readText(pathToUtf8(file));
    check(text.ok(), "the page can be read: " + pathToUtf8(file));
    return text.ok() ? flat(text.value()) : std::string();
}

struct Page {
    const char* file;
    std::vector<const char*> says;
};

int pages(const fs::path& root) {
    const std::vector<Page> want = {
        {"docs/guides/privacy-security.md",
         {"A song with any mark, however small, is not sent to an AI.", "Models on your own computer are treated the same way.",
          "An assistant that is connected over MCP gets no tool answer about the song", "*Edit > Private parts...*", "**Removing a mark.**",
          "Undo does not remove a mark.", "It does not encrypt the file.", "It does not call back what was sent before you set it.",
          "An assistant that can read files on your computer", "has no place for a mark", "an export can open everything",
          "makes the whole song private until you settle it", "A request that already runs is not stopped."}},
        {"docs/guides/ai-composer.md", {"No AI action runs for a song in which you marked a part private", "It is not what protects private parts"}},
        {"docs/mcp/README.md",
         {"private.refused: This isn't available for this song.", "No tool sets, shows or removes a mark.",
          "An assistant that can also read your files or run commands can open the song without them."}},
        {"docs/cli/README.md",
         {"studio private list", "studio private add", "studio private remove", "studio private settle", "--confirm-visible-to-ai", "--mark-private",
          "`private.confirm_required`", "`private.not_a_person`", "`private.no_json`", "`private.import`"}},
        {"docs/architecture/threat-register.json", {"A song with any private mark is refused on every AI route", "test_private_gate::unknown"}},
    };
    for (const auto& p : want) {
        const std::string text = page(root / p.file);
        for (const char* s : p.says) check(text.find(s) != std::string::npos, std::string(p.file) + " says: " + s);
    }

    // Sentences that were or would be untrue, on every public page.
    const std::vector<const char*> never = {
        "private tracks and regions are never shared",   // the old promise: the library part that no command used
        "Tracks and regions you mark private are",       // the same promise in the composer guide
        "You cannot mark tracks or bars as private",     // true before MG-4303
        "no way to mark tracks or bars as private",
        "privateRegionsNeverShared",                     // proves the library part only, not the marks
        "without its private parts", "with private parts removed",  // stage 2 isn't built
        "private parts will be left out", "a later version will leave",
    };
    std::vector<fs::path> files = {root / "README.md", root / "docs/README.md"};
    for (const char* folder : {"docs/guides", "docs/mcp", "docs/cli", "docs/architecture"})
        for (const auto& e : fs::directory_iterator(root / folder))
            if (e.is_regular_file()) files.push_back(e.path());
    check(files.size() >= 10, "the public pages are found");
    for (const auto& f : files) {
        const std::string text = page(f);
        for (const char* s : never) check(text.find(s) == std::string::npos, pathToUtf8(f.filename()) + " doesn't say: " + s);
    }

    // The program's own summary, which the consent question and the AI settings show.
    for (const auto kind : {ProviderKind::Claude, ProviderKind::LocalCompatible}) {
        PrivacySummaryInput in;
        in.provider = kind;
        in.remote = kind == ProviderKind::Claude;
        int lines = 0;
        for (const auto& st : describeWhatIsSent(in).statements)
            if (st.id == "private_parts") {
                ++lines;
                check(!st.sent && st.text.find("refused as a whole") != std::string::npos, "the summary says that a song with a mark is refused");
            }
        check(lines == 1, "the summary has one line on private parts");
    }
    // ... and the rule behind the sentence.
    for (const auto& song : {pc::withParts(), pc::whole(), pc::unreadable()})
        check(privateRefusal(SongContent::of(song, [m = privateMarksOf(song)] { return m; })).has_value(), "a song with a mark is refused");

    // The library parts for private bars that no window or command uses say that they aren't the marks.
    for (const char* header : {"context_scope.h", "excluded_bars.h", "bar_diff_request.h"})
        check(page(root / "include/midigenesis/ai" / header).find("ai/private_gate.h keeps such a song away from every AI as a whole") != std::string::npos,
              std::string(header) + " names the part that holds the marks");
    return g_failures ? 1 : 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(private_docs_check, int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "pages") {
        const int r = pages(pathFromUtf8(argv[2]));
        if (r == 0) std::printf("private_docs_check pages: OK\n");
        return r;
    }
    std::fprintf(stderr, "usage: private_docs_check pages <root>\n");
    return 2;
}
