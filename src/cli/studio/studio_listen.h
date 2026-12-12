// MG-1140: internal helpers shared by studio_listen.cpp (packet) and studio_listen_sheet.cpp (sheet v2, unblind).
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "studio_core.h"

namespace mg::studio {

namespace listen {

std::string lowerAscii(std::string s);
bool forbiddenPath(const std::string& p);
double roundTo(double x, int digits);
Result<std::string> readBytes(const std::string& path, std::size_t limit);
Status writeBytes(const std::filesystem::path& p, const std::string& bytes);

// Sheet v2 (b5 section 9). Strict on choices, ratings, items and provenance (listen.sheet); lenient on time stamps.
struct SheetRow {
    char part = 'A';
    std::string item, fileA, fileB, choice, rating, timeEst, reason;
};
struct Sheet {
    std::string packetId, provenance, sessionStart, pauseStart, pauseEnd, sessionEnd, partBStoppedAfter;
    std::vector<SheetRow> rows;
};
Result<Sheet> parseSheet(const std::string& bytes);
// "HH:MM:SS" or "HH:MM" (24 h) as seconds after midnight; nullopt when malformed.
std::optional<int> parseClock(const std::string& s);

}  // namespace listen

Result<Json> cmdUnblind(Invocation& inv);

}  // namespace mg::studio
