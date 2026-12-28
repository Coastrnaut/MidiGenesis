// MG-4915: what in a folder is not as an export wrote it. An export that replaces its own earlier folder removes that folder
// whole, so it asks here first: a file a person added or changed is never removed.
#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mg {

struct NotAsWritten {
    std::string name;      // its place in the folder, "/" between folders; "." for a folder that cannot be read
    bool changed = false;  // the export wrote a file of this name, but its content is another one now
};

// `written`: place in the folder -> SHA-256 of what the export wrote. `own`: further files and folders of the export (its
// manifest, folders that may be empty). A file that is missing is no reason. Links are not followed: a link is never what
// was written. `systemFilesToo`: ".DS_Store", "Thumbs.db" and "desktop.ini" count as well. Sorted by name.
std::vector<NotAsWritten> notAsWritten(const std::filesystem::path& folder, const std::map<std::string, std::string>& written,
                                       const std::set<std::string>& own, bool systemFilesToo);

}  // namespace mg
