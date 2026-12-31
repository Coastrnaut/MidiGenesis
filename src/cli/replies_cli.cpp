// midigenesis replies (MG-4907): what the replies of a finished run delivered: MG-2871's diagnosis of each stored reply and the counts
// of the run. It reads the folders that are named and sends, writes and locks nothing.
// Contract: specs/4907-mg-4907-mg2871-diagnosis-reachable/contracts/replies.md.
// Exit codes: 0 read, 2 usage, 3 a folder that can't be read or is no run folder (then nothing goes to standard output).
#include <iostream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/orchestration/reply_records.h"

using namespace mg;

int runRepliesCommand(int argc, char** argv) {
    bool json = false, wrong = false;
    std::vector<std::string> dirs;
    for (int i = 2; i < argc; ++i) {
        const std::string s = argv[i];
        if (s == "--json" && !json) json = true;
        else if (s.empty() || s.rfind("--", 0) == 0) wrong = true;
        else dirs.push_back(s);
    }
    if (wrong || dirs.empty()) {
        std::cerr << "usage: midigenesis replies RUN_DIR [RUN_DIR ...] [--json]\n"
                     "  What each stored reply of a run delivered: whole, in part or nothing, what cut it off, and how many notes can be\n"
                     "  recovered. RUN_DIR is a song factory run or a run with a wire.jsonl. What the records don't say is 'unknown'.\n"
                     "  Reads only: nothing is sent and no file is changed.\n";
        return 2;
    }
    std::vector<orch::RunReplies> runs;
    for (const auto& dir : dirs) {
        auto run = orch::readRunReplies(pathFromUtf8(dir));
        if (!run.ok()) {
            std::cerr << "error: [" << run.error().code << "] " << run.error().message << "\n";
            return 3;
        }
        runs.push_back(std::move(run).take());
    }
    if (json) std::cout << orch::repliesJson(runs).dump() << "\n";
    else std::cout << orch::repliesText(runs);
    return 0;
}
