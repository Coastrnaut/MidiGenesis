// midigenesis seam-preview (MG-3021): the four takes of one section seam (untouched, tension, texture, combined) as
// whole-song and audition MIDI files plus midigenesis.seam_preview/1 JSON, written into a new or empty folder. Offline
// and read-only on the song; nothing is overwritten and nothing contacts a model.
// Exit codes: 0 written, 2 usage or refused preview, 3 I/O, 4 the song cannot be read. Contract:
// specs/3021-mg-3021-cap-arrangement-structure-seam-edit-preview-eng/contracts/seam-preview.md.
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "midigenesis/arrange/seam_preview.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "command_usage.h"

using namespace mg;
namespace fs = std::filesystem;

void writeSeamPreviewUsage(std::ostream& os) {
    os << "usage: midigenesis seam-preview --seam N [--bars B] --out DIR FILE.mid|FILE.mgproj\n"
                 "  Seam N is the start of section N+1 (1 <= N < sections); B bars before it (1..4, default 1) are edited.\n"
                 "  Writes untouched, tension, texture and combined takes (whole song and audition window) and\n"
                 "  seam-preview.json into DIR, which must be new or empty. Offline and read-only on FILE.\n";
}

namespace {

int seamPreviewUsage(const std::string& why) {
    if (!why.empty()) std::cerr << "error: " << why << "\n";
    writeSeamPreviewUsage(std::cerr);
    return 2;
}

Result<Composition> loadSong(const std::string& path) {
    if (path.size() > 7 && path.substr(path.size() - 7) == ".mgproj") return loadProject(path);
    auto bytes = midi::readFileBytes(path);
    if (!bytes) return bytes.error();
    auto smf = midi::readSmf(bytes.value());
    if (!smf) return smf.error();
    midi::ImportReport rep;
    return midi::smfToComposition(smf.value(), rep);
}

// MG-4760: true only when the whole file is on the disk; on a failure the error names the file and no part of it stays.
bool writeBytes(const fs::path& p, const std::string& bytes) {
    const Status st = platform::saveAtomic(p, bytes);
    if (!st && st.error().code == "io.folder_flush") {  // the file is in place
        std::cerr << "note: " << st.error().message << "\n";
        return true;
    }
    if (!st) std::cerr << "error: cannot write " << pathToUtf8(p.filename()) << " into " << pathToUtf8(p.parent_path()) << "\n";
    return st.ok();
}

// Writes the song as MIDI and, on standard error, what the file could not keep (MG-4193).
bool writeMidi(const fs::path& p, const Composition& c, std::string& sha256) {
    midi::SmfExportReport midiReport;
    const std::vector<std::uint8_t> b = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3, &midiReport));
    const std::string bytes(b.begin(), b.end());
    if (!writeBytes(p, bytes)) return false;
    sha256 = sha256Hex(bytes);
    exporter::printMidiExportReport(std::cerr, p.filename().string(), midiReport);
    return true;
}

}  // namespace

int runSeamPreviewCommand(int argc, char** argv) {
    arrange::SeamPreviewOptions opt;
    std::string out, file;
    bool haveSeam = false;
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if ((a == "--seam" || a == "--bars" || a == "--out") && i + 1 < argc) {
            const std::string v = argv[++i];
            if (a == "--out") {
                out = v;
                continue;
            }
            std::size_t used = 0;
            int n = 0;
            try {
                n = std::stoi(v, &used);
            } catch (const std::exception&) {
                used = 0;
            }
            if (used != v.size()) return seamPreviewUsage(a + " needs a whole number");
            (a == "--seam" ? opt.seam : opt.windowBars) = n;
            haveSeam = haveSeam || a == "--seam";
        } else if (!a.empty() && a[0] != '-' && file.empty()) {
            file = a;
        } else {
            return seamPreviewUsage("unexpected argument " + a);
        }
    }
    if (!haveSeam || out.empty() || file.empty()) return seamPreviewUsage("--seam, --out and a song file are required");
    auto song = loadSong(file);
    if (!song) {
        std::cerr << "error: " << song.error().code << ": " << song.error().message << "\n";
        return 4;
    }
    auto p = arrange::seamEditPreview(song.value(), opt);
    if (!p) {
        std::cerr << "error: " << p.error().code << ": " << p.error().message << "\n";
        return 2;
    }
    if (const std::string bad = arrange::checkSeamPreview(song.value(), p.value()); !bad.empty()) {
        std::cerr << "error: seam.check: " << bad << "\n";
        return 2;
    }
    std::error_code ec;
    const fs::path dir = fs::path(std::u8string(out.begin(), out.end()));
    if (fs::exists(dir, ec) && (!fs::is_directory(dir, ec) || !fs::is_empty(dir, ec))) {
        std::cerr << "error: " << out << " exists and is not an empty folder; nothing was written\n";
        return 3;
    }
    fs::create_directories(dir, ec);
    if (ec) {
        std::cerr << "error: cannot create " << out << ": " << ec.message() << "\n";
        return 3;
    }
    Json report = arrange::seamPreviewToJson(p.value());
    JsonArray takes = report["takes"].asArray();
    for (std::size_t i = 0; i < p.value().takes.size(); ++i) {
        const arrange::Take& t = p.value().takes[i];
        const std::string name = arrange::takeKindName(t.kind);
        std::string whole, cut;
        if (!writeMidi(dir / (name + ".mid"), t.song, whole) ||
            !writeMidi(dir / ("audition-" + name + ".mid"), arrange::auditionCopy(t.song, t.auditionStart, t.auditionEnd), cut)) {
            return 3;
        }
        takes[i]["file"] = name + ".mid";
        takes[i]["audition_file"] = "audition-" + name + ".mid";
        takes[i]["sha256"] = whole;
        takes[i]["audition_sha256"] = cut;
    }
    report["takes"] = Json(takes);
    const std::string text = report.dump(1) + "\n";
    if (!writeBytes(dir / "seam-preview.json", text)) return 3;
    std::cout << text;
    return 0;
}
