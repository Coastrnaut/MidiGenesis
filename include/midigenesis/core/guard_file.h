#pragma once
// MG-4833 (ruling 294): one reader for the files that guard money, a consent or an approval. Such a file is never guessed: when it
// cannot be read, or is missing although other records show that it existed, the caller stops its paid sends, names the file and
// writes nothing over it. The program goes on only after the person has decided, and that decision is recorded beside the file.
// A file that was never there is a first start, not a problem. Contract: specs/4833-mg-4833-guard-files/contracts/guard-file.md.
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::guard {

enum class State {
    Never,       // no file, and nothing shows that there was one: a first start
    Readable,    // `text` holds the whole file
    Unreadable,  // the file is there; `reason` says why it does not count
    Gone,        // no file, although other records show that there was one
};

struct Look {
    State state = State::Never;
    std::string text;    // Readable only
    std::string reason;  // Unreadable only: "it can't be opened", "it is too large", or what `problem` said
    bool usable() const { return state == State::Never || state == State::Readable; }
};

// Reads `file` and changes nothing. `usedBefore` is asked only when the file is missing: true when other records show that it
// existed (also when that cannot be told). `problem` gets the text and answers what is wrong with it, "" when nothing is.
Look look(const std::filesystem::path& file, std::size_t maxBytes, const std::function<bool()>& usedBefore = {},
          const std::function<std::string(const std::string&)>& problem = {});

// `what` and the full path, and what is the matter: "the cost record C:\...\x.jsonl can't be read (it is damaged)", or "... is
// missing, although earlier records show that it was there". "" when the look is usable. The caller adds what the person can do.
std::string sentence(const Look& look, const std::filesystem::path& file, const std::string& what);

// Only after the person has decided to go on without the file: gives it the first free name "<file>.unreadable-1", -2, ... It
// never replaces a file and never deletes one. Returns the new path.
Result<std::filesystem::path> keepAside(const std::filesystem::path& file);

// Appends the person's decision to "<file>.decisions.jsonl", on the disk before this returns: {schema, file, decision, details, at}.
// Call it before the new file is written; without this line the program does not go on.
Status recordDecision(const std::filesystem::path& file, const std::string& decision, const Json& details, std::int64_t at);
std::filesystem::path decisionsFile(const std::filesystem::path& file);

}  // namespace mg::guard
