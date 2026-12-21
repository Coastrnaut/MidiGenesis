// MG-3808: reads one reference file for the originality screen. See screen_reference.h.
#include "midigenesis/workspace/screen_reference.h"

#include <filesystem>
#include <system_error>
#include <utility>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/legacy_import.h"

namespace mg::ws {

Result<analysis::ScreenSource> readScreenReference(const std::string& path) {
    using R = Result<analysis::ScreenSource>;
    const auto format = legacyFormatForPath(path);
    if (!format) return R::fail(kReferenceFormatError, "the file must be .mgl, .json, .mid, .midi, .mgproj or a song text (.txt)");
    const std::filesystem::path file = pathFromUtf8(path);
    std::error_code ec;
    if (!std::filesystem::is_regular_file(file, ec)) return R::fail(kReferenceReadError, "cannot read " + pathToUtf8(file.filename()));
    auto read = readLegacy(path, *format, 1);
    if (!read.ok()) return R::fail(kReferenceParseError, "[" + read.error().code + "] " + read.error().message);
    analysis::ScreenSource s;
    s.identity = Json::object();
    s.identity["file"] = read->fileName;
    s.identity["sha256"] = read->sourceSha256;
    s.lines = analysis::screenLinesOf(read->envelope.score);
    s.score = std::move(read->envelope.score);  // the modes all_voice and combined screen every voice of it
    return s;
}

}  // namespace mg::ws
