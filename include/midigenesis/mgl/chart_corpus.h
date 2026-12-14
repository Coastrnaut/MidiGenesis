#pragma once
// MG-3574: the MG Chart corpus. scanCorpus lists one dialect's delivered song folders and the factory's reply folders
// and gives the manifest rows (MG-3572 manifest format plus raw_from and build_date); runCorpus runs parity over one or
// more manifests and adds the raw first pass: whether the raw reply alone rebuilds to the delivered music. Reads only.
// Qt-free, offline. Contract: specs/3574-mg-3574-chart-corpus/contracts/chart-corpus-cli.md.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart_parity.h"

namespace mg::chart {

struct CorpusManifestRow {
    ManifestRow row;      // id, dialect, raw reply, effective source, delivered MIDI, build date (absolute paths)
    std::string rawFrom;        // replies | reply-original | source
    std::string buildDateFrom;  // status | delivered | none
};
struct CorpusSkip {
    std::string folder, reason;  // a numbered folder with no MIDI file or several
};
struct CorpusScan {
    std::vector<CorpusManifestRow> rows;  // by song number
    std::vector<CorpusSkip> skipped;
};
// Errors: chart.corpus.dialect (not industrial | funk), chart.corpus.folder (delivered or replies folder missing or
// unreadable).
Result<CorpusScan> scanCorpus(const std::string& dialect, const std::string& deliveredDir, const std::string& repliesDir);
// Funk only: sets each row's build date from the factory's status.tsv (`statusFile`, the date of the row's `time`
// column; source "status") when given and the row is listed, else from the credit line inside the delivered MIDI
// ("delivered"); otherwise empty ("none"). Industrial rows are "none". Reads files: call it after the holdout guard.
// Error: chart.corpus.status (the status file is unreadable or has no number/time columns).
Status fillBuildDates(CorpusScan& scan, const std::string& statusFile = {});
inline constexpr const char* kCorpusManifestHeader = "id\tdialect\traw_reply\teffective_source\tdelivered_midi\traw_from\tbuild_date\tbuild_date_from";
std::string manifestText(const CorpusScan& scan);  // header + rows, LF ended

struct CorpusRow {
    ParityRow parity;
    std::string rawFrom;
    std::string rawFirstPass;       // yes | no | stopped | empty (raw reply missing)
    std::string rawFirstPassCause;  // empty | canonical_differs | build_stopped:<code> | missing_file:raw_reply | rebuilt_empty
    std::string buildDateFrom;      // status | delivered | none (from the manifest)
};
struct CorpusTotals {
    int songs = 0, matched = 0, mismatched = 0, failed = 0, rawFirstPassYes = 0;
    int dateFromStatus = 0, dateFromDelivered = 0, dateFromNone = 0;  // where each row's build date came from
};
struct CorpusRun {
    std::vector<CorpusRow> rows;  // manifest order, manifests in the order given
    CorpusTotals industrial, funk, all;
};
// Reads each manifest (chart.parity.manifest_io / chart.parity.manifest errors name the file and line).
Result<std::vector<CorpusManifestRow>> readCorpusManifest(const std::string& path);
CorpusRow corpusSong(const CorpusManifestRow& row);
CorpusRun runCorpus(const std::vector<CorpusManifestRow>& rows);
// Exact canonical matches over at least one row.
bool corpusAllMatched(const CorpusRun& run);
std::string corpusTableText(const CorpusRun& run);  // kParityHeader + raw_from, raw_first_pass, raw_first_pass_cause, build_date_from

}  // namespace mg::chart
