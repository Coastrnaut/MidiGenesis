#pragma once
// Atomic versioned project persistence, undo snapshots and recovery journal (MG-020, MG-122).
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg {

// Project import bounds (MG-551 follow-up, 2026-12-01). The general Json::Limits default (64 MiB, 10,000,000 elements)
// refused a 1,000,000-note project (~9,000,000 elements, over 64 MiB of indented text). The project reader has its own
// hard bounds instead: the file and its JSON text at most 256 MiB, nesting at most 128, and a number of elements that keeps
// the parse memory of a foreign file bounded. MG-4922: in the form written here every element has its own line, at least 4
// levels deep, so at least 7 bytes; a file of this program reaches the size limit first.
inline constexpr std::size_t kMaxProjectFileBytes = 256u * 1024u * 1024u;
inline constexpr std::size_t kMaxProjectJsonElements = kMaxProjectFileBytes / 7 + 1;
// The JSON bounds of a project body: kMaxProjectFileBytes, depth 128, kMaxProjectJsonElements.
Json::Limits projectJsonLimits();
// MG-4922: 1 MiB = 1048576 bytes, rounded up to a tenth ("64.1 MiB"), so a size above a limit never reads like the limit.
std::string mebibytesText(std::uint64_t bytes);
// MG-4922: refuses the text of a project file that loadProject would refuse for its size. Asked before anything is written.
// Error project.too_large, with size and limit.
Status checkProjectText(const std::string& text);
// Tests only: the size limit for writing project files, kept edits and journal records and for the part of a journal that is
// read. 0 sets kMaxProjectFileBytes again.
void setProjectFileLimitForTest(std::size_t bytes);

// MG-4263 (FR-012): the entry of the song that only its stored versions keep: which questions of an earlier limited merge the
// person has answered. It is in no project file and no export folder.
inline constexpr const char* kStoredVersionsOnlyKey = "merge.decided";
Composition withoutStoredOnly(Composition c);

// Project file = canonical composition JSON wrapped with a format header and content hash. Error project.too_large (nothing
// is written) as checkProjectText.
Status saveProject(const std::string& path, const Composition& c);
// The exact bytes saveProject writes (format header line + canonical body), for callers that write elsewhere (MG-332).
std::string projectText(const Composition& c);
std::string projectText(const Composition& c, const std::string& mglPlan);  // as saveProject with a plan, below
Result<Composition> loadProject(const std::string& path);
Result<Composition> loadProjectText(const std::string& text);  // the bytes of a project file (MG-5271)
// MG-1398: the same file with the MGL plan text it was compiled from in the header line ("mglPlan"). The composition and
// its content hash are unchanged and readers that do not know the field ignore it; an empty plan writes the plain file.
Status saveProject(const std::string& path, const Composition& c, const std::string& mglPlan);
// The plan text of the header, empty when the project has none. Errors as loadProject for the file and its header.
Result<std::string> projectPlan(const std::string& path);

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
    // MG-1576 read-only access to past steps (scoped undo): step i holds the song after its label; 0 is the oldest kept.
    std::size_t cursor() const { return cursor_; }
    const Composition* stateAt(std::size_t i) const { return i < states_.size() ? &states_[i].comp : nullptr; }
    std::string labelAt(std::size_t i) const { return i < states_.size() ? states_[i].label : std::string(); }
    // MG-548: byte cap on the kept copies (estimateBytes per entry; 0 = no cap, only the step count). When exceeded,
    // the oldest steps are dropped (the current state is always kept, even alone above the cap); applied at once.
    void setByteCap(std::uint64_t bytes);
    std::uint64_t byteCap() const { return byteCap_; }
    std::uint64_t bytes() const { return bytes_; }                  // estimated bytes of the kept copies
    std::size_t droppedForMemory() const { return droppedForMemory_; }  // steps dropped by the byte cap so far
    // MG-4465: the shown step counted from the first step ever pushed, so a remembered step stays comparable after old
    // steps were dropped (capacity or byte cap); dropped(): the steps dropped from the oldest end so far.
    std::uint64_t position() const { return dropped_ + cursor_; }
    std::uint64_t dropped() const { return dropped_; }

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
    std::uint64_t dropped_ = 0;  // MG-4465
};

// Append-only journal of full snapshots. Each record is length-prefixed and hashed; a torn tail
// record (simulated crash) is ignored on recovery and the last complete snapshot is returned.
// MG-4496: append() writes nothing when the song equals the last record. Above kRecoveryTrimBytes it replaces the file, in one
// step, by the newest whole record and the new one. A file above kMaxProjectFileBytes is read from its end. Error
// journal.too_large: the song alone could not be read back, by its bytes or by the element limit of a project file (ruling 510, R2).
inline constexpr std::uint64_t kRecoveryTrimBytes = 64u * 1024u * 1024u;
class RecoveryJournal {
public:
    // `readLimits`: what reading takes back (maxBytes of the file's end, then the song's JSON by these limits); append() refuses a song
    // that they couldn't give back (FR-007). The product uses projectJsonLimits(); tests make them small.
    explicit RecoveryJournal(std::string path, Json::Limits readLimits = projectJsonLimits())
        : path_(std::move(path)), limits_(readLimits) {}
    Status append(const Composition& c);
    Result<Composition> recoverLatest() const;
    Status clear();
    const std::string& path() const { return path_; }

private:
    std::string path_;
    Json::Limits limits_;
};

}  // namespace mg
