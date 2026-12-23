#pragma once
// MG-4149: the person's private list of artist, band and song names that must not appear in an AI plan. Contract:
// specs/4149-mg-4149-name-list-used-for-ai-plans/contracts/name-list.md. One plain text file, one name per line; '#' starts a
// remark. The list is only read, never written: no song, export, log, result or request holds a name of it.
// Part of mg_core: no Qt, no network.
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::ws {

inline constexpr const char* kNameListEnv = "MIDIGENESIS_NAME_LIST";
inline constexpr const char* kNameListEnvNone = "none";  // the value for "no list"
inline constexpr const char* kNameListFileName = "name-list.txt";
inline constexpr const char* kNameListUnreadable = "ws.name_list.unreadable";
inline constexpr std::uintmax_t kMaxNameListBytes = 256 * 1024;

struct NameList {
    bool present = false;            // a file was there (it may hold 0 names)
    std::vector<std::string> names;  // names of one character are left out
};

// Reads the list: name-list.txt beside an explicit settings file of the studio window; else the file that
// MIDIGENESIS_NAME_LIST names (none = no list); else name-list.txt in the settings folder of MidiGenesis. Only one place counts. No file there
// is no list, but a file that the environment names must exist. A file that cannot be read as plain UTF-8 text is the
// error ws.name_list.unreadable with its path and the cause, never an empty list.
Result<NameList> readNameList(const std::string& settingsFileUtf8 = {});

}  // namespace mg::ws
