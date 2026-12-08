// MG-974 (Round 7 HC): test-only C++ port of make_tree() of the old tests/r6/corpus/test_corpus_loader.py: a small
// recorded run shaped like the MG-286 cell, plan, wire and result schemas (2 accepted LLM cells, 1 failed cell, 1 A4
// cell, 3 calls of which one has no result, a result.json copy of call #1) and its source list, plus the planted
// variants of the old test. Files are written in Python's json.dumps layout (sorted keys); the loader compares parsed
// records, never these bytes, so only the plan files (hashed by the cells) must match byte for byte, and they do.
#pragma once

#include <filesystem>
#include <string>

namespace ctree {

extern const char* const kRun;  // ev/MG-286/real-claude-20261201T2103Z

void makeTree(const std::filesystem::path& root);

// Planted variants on a tree made by makeTree.
void plantIdenticalDuplicate(const std::filesystem::path& root);   // the first cell row appended again
void plantConflictingDuplicate(const std::filesystem::path& root); // result.json copy of call #1 with output_tokens 1
void plantHashMismatch(const std::filesystem::path& root);         // plan A changed after the cell recorded its hash
void plantUnknownSource(const std::filesystem::path& root);        // a source of kind chat_export ("mystery")
void plantMissingSourcePath(const std::filesystem::path& root);    // the source path renamed to a folder that is absent
void plantUnlistedDir(const std::filesystem::path& root);          // an unlisted recorded folder ev/MG-286/real-other

}  // namespace ctree
