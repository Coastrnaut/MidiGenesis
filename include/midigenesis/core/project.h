#pragma once
// Atomic versioned project persistence, undo snapshots and recovery journal (MG-020, MG-122).
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg {

// Project file = canonical composition JSON wrapped with a format header and content hash.
Status saveProject(const std::string& path, const Composition& c);
// The exact bytes saveProject writes (format header line + canonical body), for callers that write elsewhere (MG-332).
std::string projectText(const Composition& c);
Result<Composition> loadProject(const std::string& path);

// Writes text atomically: temp file + flush + rename; the previous file is kept as <path>.bak.
Status writeTextAtomic(const std::string& path, const std::string& text, bool keepBackup = true);
Result<std::string> readText(const std::string& path, std::size_t maxBytes = 256u * 1024u * 1024u);

std::string sha256Hex(const std::string& data);
std::string sha256Hex(const std::vector<std::uint8_t>& data);
// MG-347: streams a file (UTF-8 path) through SHA-256 in 1 MiB chunks; the hex digest and the byte count. Error io.read.
Result<std::pair<std::string, std::uint64_t>> sha256File(const std::string& path);

class UndoHistory {
public:
    explicit UndoHistory(std::size_t capacity = 200) : capacity_(capacity) {}
    void push(const Composition& c, std::string label);
    bool canUndo() const { return cursor_ > 0; }
    bool canRedo() const { return cursor_ + 1 < states_.size(); }
    const Composition* undo();
    const Composition* redo();
    const Composition* current() const { return states_.empty() ? nullptr : &states_[cursor_].comp; }
    std::string currentLabel() const { return states_.empty() ? std::string() : states_[cursor_].label; }
    std::size_t size() const { return states_.size(); }
    // MG-548: byte cap on the kept copies (estimateBytes per entry; 0 = no cap, only the step count). When exceeded,
    // the oldest steps are dropped (the current state is always kept, even alone above the cap); applied at once.
    void setByteCap(std::uint64_t bytes);
    std::uint64_t byteCap() const { return byteCap_; }
    std::uint64_t bytes() const { return bytes_; }                  // estimated bytes of the kept copies
    std::size_t droppedForMemory() const { return droppedForMemory_; }  // steps dropped by the byte cap so far

private:
    struct Entry { Composition comp; std::string label; std::uint64_t bytes = 0; };
    void dropOldest();
    void enforceCap();
    std::size_t capacity_;
    std::vector<Entry> states_;
    std::size_t cursor_ = 0;
    std::uint64_t byteCap_ = 0;
    std::uint64_t bytes_ = 0;
    std::size_t droppedForMemory_ = 0;
};

// Append-only journal of full snapshots. Each record is length-prefixed and hashed; a torn tail
// record (simulated crash) is ignored on recovery and the last complete snapshot is returned.
class RecoveryJournal {
public:
    explicit RecoveryJournal(std::string path) : path_(std::move(path)) {}
    Status append(const Composition& c);
    Result<Composition> recoverLatest() const;
    Status clear();
    const std::string& path() const { return path_; }

private:
    std::string path_;
};

}  // namespace mg
