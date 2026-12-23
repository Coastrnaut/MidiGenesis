#pragma once
// MG-3661: the song records of a factory run folder and its play-first picks, for the studio's Song factory panel.
// Qt-free and read only: the records are checked with the MG-3659 rules, the picks are read from MG-3664's picks.json.
// Contract: specs/3661-mg-3661-factory-panel/data-model.md.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/factory_record.h"

namespace mg::factory {

inline constexpr const char* kPicksSchema = "mg.factory.picks/1";
inline constexpr int kSongSearchDepth = 3;  // folders at most this many levels below the run folder

struct SongRow {
    std::string rel;    // folder relative to the run folder, '/' separators ("." for the run folder itself)
    std::string state;  // checkRecord's state
    int events = 0;
    bool severalReplies = false;     // MG-3912: joined or continued: not a clean one-reply song
    std::vector<std::string> filledRows;  // MG-4253: the newest attempt's remarks on drum rows filled with rests
    std::vector<std::string> ignoredMarks;  // MG-4188: the newest attempt's "CODE: <count> <unit> on line(s) L" remarks
    std::vector<RecordProblem> problems;
    std::string title;               // the header's brief title ("" when absent)
    std::vector<std::string> files;  // files the events name, first-seen order (relative to the song folder)
};
// Every folder at most kSongSearchDepth levels down (the run folder included) whose record.json has schema
// mg.factory.song/1, sorted by rel (byte order). Symlinked folders are not followed; unreadable folders are skipped.
std::vector<SongRow> listSongs(const std::string& runDir);
// MG-4188: one line per unplayed-control code over the songs, first-seen order: "CODE: <count> <unit> in <n> song(s)".
// Empty when no song has such a remark.
std::vector<std::string> ignoredMarkTotals(const std::vector<SongRow>& songs);

struct Pick {
    int order = 0;  // from 1
    int cell = 0;
    std::string file;
    std::string sha256;
};
// RUN/"0 Play first"/picks.json, else RUN/picks.json, in pick order.
// Errors: factory.picks_missing (neither file), factory.picks_schema (unreadable or another schema).
Result<std::vector<Pick>> readPicks(const std::string& runDir);

}  // namespace mg::factory
