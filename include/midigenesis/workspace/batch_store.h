#pragma once
// MG-3802 (CAP-0044): keeps the batch records of a song in `<song folder>/batches/<key>.json`, one file per record, so a
// batch that was sent is found again after a restart. The files are not part of the song database: archives and backup
// copies do not hold them, and restoring an older copy does not forget one. A record never holds text of a request or an
// answer, a key or a path. Contract: specs/3802-mg-3802-batch-resume-after-restart/contracts/batch-records.md.
// Part of mg_core: no Qt, no network.
#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/ai/batch_send.h"
#include "midigenesis/core/result.h"

namespace mg::ws {

inline constexpr const char* kBatchFolderName = "batches";
inline constexpr std::size_t kMaxBatchRecordBytes = 64u * 1024u;

class BatchStore {
public:
    BatchStore(std::filesystem::path songFolder, bool writable) : dir_(std::move(songFolder) / kBatchFolderName), writable_(writable) {}
    bool writable() const { return writable_; }
    void setWritable(bool on) { writable_ = on; }

    // add: a new file (ws.batch.exists when the key is taken). update: replaces the file of the same key
    // (ws.batch.missing when there is none). Both: ws.batch.read_only, ws.batch.invalid, io.*. A crash leaves the old or
    // the new record. MG-4948: update leaves a closed record (finished, cancelled, refused) as it is when the new state is
    // an open one, and gives ok: another window closed the batch in the meantime.
    Status add(const mg::ai::BatchRecord& record) const;
    Status update(const mg::ai::BatchRecord& record) const;
    bool songFolderThere() const;  // MG-4948: the song's folder exists; the folder of the records may not

    struct Loaded {
        std::vector<mg::ai::BatchRecord> records;  // by time, then key
        std::vector<std::string> damaged;          // file names; the files are left as they are
    };
    Loaded load() const;  // writes nothing; no folder gives an empty list

private:
    Status write(const mg::ai::BatchRecord& record, bool isNew) const;
    std::filesystem::path dir_;
    bool writable_;
};

}  // namespace mg::ws
