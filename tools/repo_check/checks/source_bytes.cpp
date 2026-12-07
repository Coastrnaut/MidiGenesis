// source-bytes (CTest governance.r7_source_bytes, chore C45, Round 7 L5a, WSL finding B3): tracked C++ and CMake
// sources hold no raw CR byte that is not followed by LF and no NUL byte. Editors once wrote lone CRs (CR CR LF line
// ends); git then treats the file as binary (`git ls-files --eol`: i/-text) and GCC counts the lone CR as a line end,
// so its line numbers differ from MSVC's.
//   mg_repo_check source-bytes [--root DIR] [--files FILE]
// Scanned: every listed file whose name ends in .cpp, .h or .cmake, or is CMakeLists.txt (the CTest driver passes the
// `git ls-files` list; without --files the root is walked, pruning build, out and .claude below the root). A CRLF line
// end is fine (CR followed by LF).
// One `DEFECT <file>:<line> <what>` line per offending file, naming the first offending line and the byte counts
// (exit 1); exit 2 when a scanned file cannot be read. Temporary allowlist entries name the feature that fixes the
// file: their hits print as ALLOWED and pass; an entry whose file no longer has a hit prints RESOLVED and never fails
// (remove it in a later change).
#include <iostream>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

struct AllowEntry {
    const char* file;
    const char* successor;  // the feature that fixes the file
    const char* reason;
};

// The three files with lone CR bytes found by the WSL trial of 2026-12-07; MG-985 (mg_core GCC/Clang part 2) normalises
// them. Chore C45 does not edit them.
const std::vector<AllowEntry>& allowlist() {
    static const std::vector<AllowEntry> list = {
        {"src/mgl/diagnostic.cpp", "MG-985", "46 CR CR LF line ends; normalised by MG-985 beside B3"},
        {"src/orchestration/critique_counterfactual.cpp", "MG-985", "lone CR (WSL finding B3); fixed by MG-985"},
        {"tests/core_standalone/mgl_theme_follow_check.cpp", "MG-985", "lone CR (WSL finding B3); fixed by MG-985"},
    };
    return list;
}

bool endsWith(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}

bool scanned(const std::string& rel) {
    const std::string_view base = std::string_view(rel).substr(rel.find_last_of('/') + 1);
    return endsWith(base, ".cpp") || endsWith(base, ".h") || endsWith(base, ".cmake") || base == "CMakeLists.txt";
}

struct Hit {
    int firstLine = 0;
    std::size_t loneCr = 0;
    std::size_t nul = 0;
};

Hit scanBytes(std::string_view text) {
    Hit h;
    int line = 1;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        const bool lone = c == '\r' && (i + 1 >= text.size() || text[i + 1] != '\n');
        if (lone) ++h.loneCr;
        if (c == '\0') ++h.nul;
        if ((lone || c == '\0') && h.firstLine == 0) h.firstLine = line;
        if (c == '\n') ++line;
    }
    return h;
}

int runWith(const Context& ctx, const std::vector<AllowEntry>& allow) {
    Reporter rep;
    std::vector<std::string> allowedLines;
    std::set<std::string> hitFiles;
    std::size_t files = 0;
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        if (!scanned(rel)) continue;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) {
            std::cout << "source-bytes: cannot read " << rel << "\n";
            return kExitError;
        }
        ++files;
        const Hit h = scanBytes(*text);
        if (h.firstLine == 0) continue;
        hitFiles.insert(rel);
        std::string what;
        if (h.loneCr) what = std::to_string(h.loneCr) + " raw CR byte(s) not followed by LF";
        if (h.nul) what += (what.empty() ? "" : ", ") + std::to_string(h.nul) + " NUL byte(s)";
        const AllowEntry* entry = nullptr;
        for (const auto& e : allow)
            if (rel == e.file) entry = &e;
        if (entry)
            allowedLines.push_back("ALLOWED " + rel + ":" + std::to_string(h.firstLine) + " " + what + " (temporary, " +
                                   entry->successor + ": " + entry->reason + ")");
        else
            rep.defect(rel, h.firstLine, what);
    }
    for (const auto& line : allowedLines) std::cout << line << "\n";
    for (const auto& e : allow)
        if (!hitFiles.count(e.file)) std::cout << "RESOLVED " << e.file << " (temporary, " << e.successor << ")\n";
    if (rep.count() == 0)
        std::cout << "source bytes: OK (" << files << " files, " << allowedLines.size() << " allowlisted)\n";
    return rep.finish();
}

int run(const Context& ctx) { return runWith(ctx, allowlist()); }

// ---- self-test ----

const std::vector<AllowEntry> kPlantAllow = {{"src/x/old.cpp", "MG-000", "planted"}};

Outcome plant(const std::vector<std::pair<std::string, std::string>>& files) {
    TempTree tree("source_bytes");
    tree.write("CMakePresets.json", "{\"version\": 6}\n");
    for (const auto& [rel, text] : files) tree.write(rel, text);
    Context k;
    k.root = tree.root();
    const auto runPlant = [](const Context& c) { return runWith(c, kPlantAllow); };
    return runCaptured(+runPlant, k);
}

void selfTest(Cases& c, const Context&) {
    {
        const auto o = plant({{"src/a.cpp", "int a;\r\nint b;\r\n"}, {"src/b.h", "int c;\n"},
                              {"docs/n.md", "lone\rcr in a doc is out of scope\n"}});
        c.expect("crlf-and-lf-pass", o.exit == kExitOk && o.contains("source bytes: OK (2 files, 0 allowlisted)"),
                 "CRLF and LF line ends pass; other file types are not scanned");
    }
    {
        const auto o = plant({{"src/a.cpp", "namespace {\r\r\nint a;\r\r\n"}});
        c.expect("cr-cr-lf-fails",
                 o.exit == kExitDefects && o.contains("DEFECT src/a.cpp:1 2 raw CR byte(s) not followed by LF"),
                 "CR CR LF line ends are refused at their first line");
    }
    {
        const auto o = plant({{"tests/x/CMakeLists.txt", "set(A 1)\nset(B 2)\rset(C 3)\n"}});
        c.expect("lone-cr-in-cmake-fails", o.exit == kExitDefects && o.contains("DEFECT tests/x/CMakeLists.txt:2"),
                 "a lone CR in CMakeLists.txt is refused");
    }
    {
        const auto o = plant({{"cmake/x.cmake", std::string("set(A 1)\n", 9) + std::string(1, '\0') + "\n"},
                              {"src/end.h", "int e;\r"}});
        c.expect("nul-and-trailing-cr-fail",
                 o.exit == kExitDefects && o.contains("DEFECT cmake/x.cmake:2 1 NUL byte(s)") &&
                     o.contains("DEFECT src/end.h:1 1 raw CR byte(s)"),
                 "a NUL byte and a CR at end of file are refused");
    }
    {
        const auto o = plant({{"src/x/old.cpp", "int a;\r\r\n"}});
        c.expect("allowlisted-hit-passes",
                 o.exit == kExitOk && o.contains("ALLOWED src/x/old.cpp:1") && o.contains("(temporary, MG-000: planted)"));
    }
    {
        const auto o = plant({{"src/x/old.cpp", "int a;\r\n"}});
        c.expect("fixed-entry-resolved", o.exit == kExitOk && o.contains("RESOLVED src/x/old.cpp (temporary, MG-000)"),
                 "an allowlisted file without a hit is resolved and never fails");
    }
}

}  // namespace

MG_REPO_CHECK(source_bytes, "source-bytes",
              "chore C45: tracked C++/CMake sources hold no raw CR without LF and no NUL byte", run, selfTest);

}  // namespace mg::repo_check
