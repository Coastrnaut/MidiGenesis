#pragma once
// MG-4538: the mark that every stand-in for the claude program carries in its program file. A real_validation --mock yes run
// needs no approval, so it starts a program only when it finds this mark in the file. A stand-in prints it for --stand-in,
// which also keeps the text in the file.
#include <cstdio>
#include <cstring>

namespace mg::clibridge {
inline constexpr char kClaudeStandInMark[] = "midigenesis stand-in for the claude program, answers only from fixtures/1";

inline bool printsStandInMark(int argc, char** argv) {
    if (argc != 2 || std::strcmp(argv[1], "--stand-in") != 0) return false;
    std::puts(kClaudeStandInMark);
    return true;
}
}  // namespace mg::clibridge
