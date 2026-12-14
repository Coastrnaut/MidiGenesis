// MG-974 (the platform plan HC): test-only C++ port of stored_subset.py (MG-672, plan item 160), the builder and validator of the stored
// Round 5 critique subset (tests/r6/critique/stored/manifest.json), for governance.r6_critique_stored_corpus (FR-008d).
// It reads the loader's records as `midigenesis_studio_core studio corpus read` returns them and only the files those
// records and the committed census name; it contacts no provider and includes no product header. stored_subset.py stays
// for E48 (scripts/experiments/e48/analysis.py imports it).
#pragma once

#include "r6_test_util.h"

#include <filesystem>
#include <string>
#include <vector>

namespace stored {

namespace fs = std::filesystem;
using mgh::JsonValue;

extern const char* const kCensusFile;  // docs/lab/engineering/rounds/round6/results/corpus-census.json

// The loader's view: the repository root and the records of `studio corpus read`.
struct Corpus {
    fs::path root;
    std::vector<JsonValue> records;
};

// Reads the corpus through `studio corpus read --root ROOT [--sources S]`; ok false (with the refusal) when refused.
bool readCorpus(const std::string& studioExe, const fs::path& root, Corpus& out, std::string& error);

std::string canonical(const JsonValue& v);                       // stored_subset.py canonical()
bool resolve(const JsonValue& doc, const std::string& pointer, JsonValue& out);  // resolve(); false when it fails
JsonValue build(const Corpus& corpus);                           // build()
std::string dumps(const JsonValue& manifest);                    // corpus.py dumps(): indent 1, sorted, raw UTF-8, "\n"
std::vector<std::string> validate(const JsonValue& manifest, const Corpus& corpus);  // validate()
bool itemObject(const JsonValue& item, const Corpus& corpus, JsonValue& out, std::string& error);  // item_object()

// The network scan of the builder sources (the C++ form of network_uses): socket, WinSock and HTTP client headers
// and Qt Network includes, one entry per hit ("<file>: <header>").
std::vector<std::string> networkUses(const std::vector<fs::path>& sources);

}  // namespace stored
