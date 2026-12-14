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
    std::string rawFrom;  // replies | reply-original | source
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
// Funk only: sets each row's build date from the credit line inside its delivered MIDI (reads those files; call it after
// the paths passed the holdout guard). Industrial rows keep an empty date.
void fillBuildDates(CorpusScan& scan);
inline constexpr const char* kCorpusManifestHeader = "id\tdialect\traw_reply\teffective_source\tdelivered_midi\traw_from\tbuild_date";
std::string manifestText(const CorpusScan& scan);  // header + rows, LF ended

struct CorpusRow {
    ParityRow parity;
    std::string rawFrom;
    std::string rawFirstPass;       // yes | no | stopped | empty (raw reply missing)
    std::string rawFirstPassCause;  // empty | canonical_differs | build_stopped:<code> | missing_file:raw_reply | rebuilt_empty
};
struct CorpusTotals {
    int songs = 0, matched = 0, mismatched = 0, failed = 0, rawFirstPassYes = 0;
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
std::string corpusTableText(const CorpusRun& run);  // kParityHeader + raw_from, raw_first_pass, raw_first_pass_cause

}  // namespace mg::chart
