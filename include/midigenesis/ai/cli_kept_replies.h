#pragma once
// MG-4903: the answers of Claude Code that the studio keeps as files, listed for a person who looks for them later. Only reads: nothing here
// writes, locks, deletes or sends. Qt-free. Contract: specs/4903-mg-4903-kept-replies-listed/contracts/kept-replies.md.
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr const char* kNoSongProject = "studio-song";  // the project folder of requests without a saved song

enum class CliKeptKind {
    Whole,     // the call ended without a failure
    CutOff,    // the answer ended at a length limit
    NotUsed,   // whole, but the person had cancelled
    Output,    // the raw output of a call that failed or was stopped
    Failed,    // an answer file of a call that ended with any other failure, for example an answer of spaces only
    NoRecord,  // an answer whose call record is missing
};

struct CliKeptReply {
    std::filesystem::path file;
    std::string song;          // the song id, or kNoSongProject
    std::vector<std::string> storedAs;  // the songs that were stored from it (New song with AI, MG-5354)
    CliKeptKind kind = CliKeptKind::Whole;
    std::int64_t call = 0;
    std::string verb, model;   // "" without a record; the model that answered, "" also when none was reported
    std::string asked;         // the model that was asked for, when another one or none was reported; else ""
    std::int64_t at = 0;       // seconds since 1970, UTC: the start of the call, else the time of the file
};

struct CliKeptReplies {
    std::vector<CliKeptReply> replies;  // newest first
    std::size_t unreadableRecords = 0, unreadableFolders = 0;
};

// `projects`: the folder of all project folders of the Claude Code route.
CliKeptReplies readCliKeptReplies(const std::filesystem::path& projects);

// The bytes of an answer file; of raw output the text that the model wrote ("" when there is none).
Result<std::string> readCliKeptText(const CliKeptReply& reply);

}  // namespace mg::ai
