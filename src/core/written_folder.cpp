#include "midigenesis/core/written_folder.h"

#include <algorithm>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

namespace mg {

namespace fs = std::filesystem;

std::vector<NotAsWritten> notAsWritten(const fs::path& folder, const std::map<std::string, std::string>& written,
                                       const std::set<std::string>& own, bool systemFilesToo) {
    std::set<std::string> folders;  // those that lead to a written file
    for (const auto& [name, hash] : written)
        for (auto cut = name.rfind('/'); cut != std::string::npos && cut > 0; cut = name.rfind('/', cut - 1)) folders.insert(name.substr(0, cut));
    std::vector<NotAsWritten> found;
    std::vector<fs::path> toRead = {folder};
    while (!toRead.empty()) {
        const fs::path at = toRead.back();
        toRead.pop_back();
        std::error_code ec;
        fs::directory_iterator it(at, ec);
        for (; !ec && it != fs::directory_iterator(); it.increment(ec)) {
            const fs::path entry = it->path();
            const std::string name = pathToGenericUtf8(entry.lexically_relative(folder));
            const std::string last = pathToUtf8(entry.filename());
            std::error_code unknown;
            const auto type = fs::symlink_status(entry, unknown).type();
            if (type == fs::file_type::directory) {
                if (folders.contains(name) || own.contains(name)) toRead.push_back(entry);
                else found.push_back({name});
            } else if (const auto as = written.find(name); as != written.end()) {
                const auto now = type == fs::file_type::regular ? sha256File(pathToUtf8(entry)) : Result<std::pair<std::string, std::uint64_t>>::fail("io.link", "not a file");
                if (!now || now.value().first != as->second) found.push_back({name, true});
            } else if (!(own.contains(name) && type == fs::file_type::regular) &&
                       (systemFilesToo || (last != ".DS_Store" && last != "Thumbs.db" && last != "desktop.ini"))) {
                found.push_back({name});
            }
        }
        if (ec) found.push_back({at == folder ? "." : pathToGenericUtf8(at.lexically_relative(folder))});  // what it holds is not known
    }
    std::sort(found.begin(), found.end(), [](const NotAsWritten& a, const NotAsWritten& b) { return a.name < b.name; });
    return found;
}

}  // namespace mg
