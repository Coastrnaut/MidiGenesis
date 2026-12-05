// Command dispatch for the MG-840 (R6-264) commands: bind, premerge, generated-files, round, amend-round6. Kept apart
// from main.cpp (one line there) so each command family lives in its own source file.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace mgledger {

// Returns true when cmd is one of this file's commands; rc then holds the exit code.
bool dispatchPart4Command(const std::string& cmd, const std::vector<std::string>& args,
                          const std::optional<std::filesystem::path>& root, int& rc);

// One entry point per command family; args are the words after the command name, root the global --root value.
int runBind(const std::vector<std::string>& args, const std::optional<std::filesystem::path>& root);
int runPremerge(const std::vector<std::string>& args, const std::optional<std::filesystem::path>& root);
int runGeneratedFiles(const std::vector<std::string>& args, const std::optional<std::filesystem::path>& root);
int runRound(const std::vector<std::string>& args, const std::optional<std::filesystem::path>& root);
int runAmendRound6(const std::vector<std::string>& args, const std::optional<std::filesystem::path>& root);

}  // namespace mgledger
