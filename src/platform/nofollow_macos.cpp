// Platform seam noFollowOpenPath on macOS (docs/lab/macos.md MAC-RUN-010, lead decision 2026-12-07). SQLite's
// QSQLITE_OPEN_NOFOLLOW refuses a symbolic link in any part of the path, and on macOS /var, /tmp and /etc are links to
// /private/..., so every workspace under QTemporaryDir (/var/folders/...) was refused. Only those three well-known
// roots, as the first component, are replaced by their canonical folder; any other link in a parent folder is refused
// and named. The last component is left alone (the store checks the database file itself). A path
// with no root link to replace, and SQLite's special names, come back unchanged. Compiled only for Apple
// targets (src/CMakeLists.txt).
#include "midigenesis/core/platform.h"

#include <array>

namespace mg::platform {

std::filesystem::path noFollowOpenPath(const std::filesystem::path& path, std::string& refusedLink) {
    namespace fs = std::filesystem;
    refusedLink.clear();
    // SQLite special names are not files: ":memory:", the empty name (a private temporary database) and "file:" URIs
    // go through unchanged, so the store keeps refusing or handling them itself (test_workspace_durability).
    const std::string text = path.string();
    if (text.empty() || text == ":memory:" || text.rfind("file:", 0) == 0) return path;
    std::error_code ec;
    const fs::path abs = fs::absolute(path, ec).lexically_normal();
    if (ec || !abs.has_filename()) return path;
    std::vector<fs::path> parts;
    for (const auto& part : abs.relative_path()) parts.push_back(part);
    if (parts.empty()) return path;
    static constexpr std::array<std::string_view, 3> kRoots = {"var", "tmp", "etc"};
    fs::path out = abs.root_path();
    bool changed = false;
    for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
        const fs::path next = out / parts[i];
        const fs::file_status st = fs::symlink_status(next, ec);
        if (ec || !fs::is_symlink(st)) {
            ec.clear();
            out = next;
            continue;
        }
        bool root = false;
        for (std::string_view r : kRoots) root = root || (i == 0 && parts[i].native() == r);
        if (root) {
            const fs::path real = fs::canonical(next, ec);
            if (!ec) {
                out = real;
                changed = true;
                continue;
            }
        }
        refusedLink = next.string();
        return path;
    }
    return changed ? out / parts.back() : path;  // no root link replaced: the given text is kept as is
}

}  // namespace mg::platform
