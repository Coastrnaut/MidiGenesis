// MG-950: the run-all journal of scripts/experiments/evidence.py (MG-789) in C++: journal.jsonl with one
// checksummed record per stage start and completion, the verified reuse prefix on resume, the resume record, the
// stage-input hash and the test-only kill-point hook (--test-pause-file / --test-pause-at, inert unless given).
// Portable standard C++; no Qt, no network.
#pragma once

#include "cli.h"
#include "files.h"
#include "midigenesis/core/json.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence::runall {

inline constexpr const char* kResumeSchema = "midigenesis.r6.resume.v1";

// evidence.py point(): `N label` lines in the pause file, `PAUSED N label` at N == at, then a 900 s sleep.
void installPauseHook(const fs::path& file, long long at);

std::string canonJson(const mg::Json& doc);  // json.dumps(sort_keys, separators (",", ":"), ensure_ascii=False)
std::string checksumOf(const mg::Json& rec);  // sha256(canon_json(record without checksum))
std::string stageInputs(const std::string& stage, const mg::Json& base, const mg::Json& upstream);
mg::Json outputsOf(const fs::path& out, const std::vector<fs::path>& paths);  // {rel posix: sha256} of the files
std::vector<fs::path> filesUnder(const fs::path& folder);                     // rglob("*") files

class Journal {
public:
    Journal(const fs::path& out, bool resume, bool verifyOutputs);
    std::optional<std::string> stale;
    mg::Json rec;  // the resume record (data-model.md)
    std::string mode;  // MG-5366: "registered" or "dev", written into the record `start plan`, a new run's first
    void append(const std::string& event, const std::string& stage, const std::string& inputs,
                const mg::Json* outputs = nullptr, const mg::Json* status = nullptr);
    // The verified completion record of a stage in the reuse prefix, or nullopt (the prefix ends here).
    std::optional<mg::Json> reuse(const std::string& stage, const std::string& inputs, const fs::path* folder = nullptr);
    void rerun(const std::string& stage);

private:
    void read();
    void take(const mg::Json& r);
    fs::path out_, path_;
    long long seq_ = 0;
    std::map<std::string, std::optional<mg::Json>> done_;
    bool prefix_ = false;
};

Command runAllCommand();  // runall.cpp: `run-all`

}  // namespace mgevidence::runall
