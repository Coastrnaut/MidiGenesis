#pragma once
// Static inventory of the studio's named Qt objects in src/gui (MG-309), shared by ux-capability and ia-catalogue
// (batch R6-268, MG-844; was scripts/ux_gui_inventory.py). Reads source text only.
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace mg::repo_check::ux {

struct GuiItem {
    std::string objectName;
    std::string kind;  // action, dock, control, control-family, window
    std::vector<std::string> files;
};

// Items sorted by object name and the extractor errors (`ERROR <file>: ...`), like inventory(root) of the script.
std::pair<std::vector<GuiItem>, std::vector<std::string>> guiInventory(const std::filesystem::path& root);

// Comment stripping and top-level call argument splitting used by the scan (exposed for the planted cases).
std::string stripComments(const std::string& text);
bool callArgs(const std::string& text, std::size_t openIdx, std::vector<std::string>* args);

}  // namespace mg::repo_check::ux
