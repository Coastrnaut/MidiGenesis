// MG-4149: the person's private name list (see name_list.h).
#include "midigenesis/workspace/name_list.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <optional>
#include <string_view>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/text.h"
#include "midigenesis/orchestration/plan_artist_scan.h"
#include "midigenesis/workspace/consent_store.h"

namespace fs = std::filesystem;

namespace mg::ws {

namespace {

Result<NameList> unreadable(const fs::path& path, const std::string& cause) {
    return Result<NameList>::fail(kNameListUnreadable, "the name list " + pathToUtf8(path) + " cannot be read: " + cause +
                                                           ". Repair the file or take it away; no AI is asked for a plan until then");
}

// One character, however many bytes it takes: it would match ordinary words.
bool oneCharacter(std::string_view name) {
    return std::count_if(name.begin(), name.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }) < 2;
}

}  // namespace

Result<NameList> readNameList(const std::string& settingsFileUtf8) {
    fs::path path;
    bool mustExist = false;
    if (!settingsFileUtf8.empty()) {
        path = pathFromUtf8(settingsFileUtf8).parent_path() / kNameListFileName;
    } else if (const std::optional<fs::path> named = environmentPath(kNameListEnv); named && !userSettingsFolderIsSet()) {
        if (*named == fs::path(kNameListEnvNone)) return NameList{};
        path = *named;
        mustExist = true;
    } else {
        path = userSettingsFolder() / kNameListFileName;
    }

    std::error_code ec;
    const fs::file_status status = fs::status(path, ec);
    if (status.type() == fs::file_type::not_found) {
        if (mustExist) return unreadable(path, "MIDIGENESIS_NAME_LIST names it, but it is not there");
        return NameList{};
    }
    if (ec) return unreadable(path, "it cannot be opened");
    if (!fs::is_regular_file(status)) return unreadable(path, "it is not a file");
    const std::uintmax_t size = fs::file_size(path, ec);
    if (ec) return unreadable(path, "it cannot be opened");
    if (size > kMaxNameListBytes) return unreadable(path, "it is larger than 256 KiB");
    std::ifstream in(path, std::ios::binary);
    if (!in) return unreadable(path, "it cannot be opened");
    const std::string bytes{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    if (in.bad() || bytes.size() < size) return unreadable(path, "it could not be read to its end");

    std::string_view text = bytes;
    if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);  // the mark some editors put before UTF-8 text
    if (text.find('\0') != std::string_view::npos || !mg::text::isValidUtf8(text))
        return unreadable(path, "it is not plain UTF-8 text (save it as UTF-8)");

    NameList list;
    list.present = true;
    list.names = orch::artistDenyListFromText(text);
    list.names.erase(std::remove_if(list.names.begin(), list.names.end(), oneCharacter), list.names.end());
    return list;
}

}  // namespace mg::ws
