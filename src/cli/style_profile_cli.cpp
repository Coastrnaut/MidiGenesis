// midigenesis style-profile (MG-1440): derives a style profile (midigenesis.style_profile/1) from the musician's own MIDI
// folder after they declare that they own the files or may use them. Simple statistics only; no model is trained. The
// declaration is checked before any file is read; the profile is written only after every file was read.
// Exit codes: 0 ok, 2 usage (also: no declaration), 3 I/O, 4 invalid MIDI, 5 no MIDI file or more than 500.
// Contract: specs/1440-mg-1440-brief-adherence-report-musician-create/contracts/style-profile.md.
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#include "midigenesis/analysis/style_profile.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

namespace {

int styleUsage(const std::string& why) {
    if (!why.empty()) std::cerr << "error: " << why << "\n";
    std::cerr << "usage: midigenesis style-profile --from DIR --declare-own-files --out PROFILE.json\n"
                 "  --declare-own-files states that you own the MIDI files in DIR or may use them (required; not verified).\n"
                 "  Reads every .mid/.midi file in DIR (not sub-folders, at most 500) and writes simple statistics\n"
                 "  (tempo range, key, notes per bar, instrument programs) with each file's name and SHA-256. No model is\n"
                 "  trained. Use the profile with: midigenesis generate --style-profile PROFILE.json ...\n";
    return 2;
}

bool isMidiName(const std::filesystem::path& p) {
    std::string ext = pathToUtf8(p.extension());
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return ext == ".mid" || ext == ".midi";
}

}  // namespace

int runStyleProfileCommand(int argc, char** argv) {
    std::string from, out;
    bool declared = false;
    for (int i = 2; i < argc; ++i) {
        const std::string s = argv[i];
        if (s == "--from" && i + 1 < argc && from.empty()) from = argv[++i];
        else if (s == "--out" && i + 1 < argc && out.empty()) out = argv[++i];
        else if (s == "--declare-own-files" && !declared) declared = true;
        else return styleUsage("unknown, repeated or incomplete option " + s);
    }
    if (!declared)
        return styleUsage("--declare-own-files is required: declare that you own the files or may use them; nothing was read");
    if (from.empty() || out.empty()) return styleUsage("--from and --out are required");
    std::error_code ec;
    std::vector<std::filesystem::path> files;
    for (std::filesystem::directory_iterator it(pathFromUtf8(from), ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec) && isMidiName(it->path())) files.push_back(it->path());
    if (ec) {
        std::cerr << "error: cannot read the folder " << from << ": " << ec.message() << "\n";
        return 3;
    }
    std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) { return pathToUtf8(a.filename()) < pathToUtf8(b.filename()); });
    if (files.empty()) {
        std::cerr << "error: no .mid or .midi file in " << from << "; no profile was written\n";
        return 5;
    }
    if (files.size() > analysis::kMaxStyleSources) {
        std::cerr << "error: more than 500 MIDI files in " << from << "; no profile was written\n";
        return 5;
    }
    std::vector<Composition> songs;
    std::vector<analysis::StyleSource> sources;
    songs.reserve(files.size());
    for (const auto& f : files) {
        const std::string path = pathToUtf8(f), name = pathToUtf8(f.filename());
        auto hash = sha256File(path);
        auto bytes = midi::readFileBytes(path);
        if (!hash || !bytes) {
            std::cerr << "error: cannot read " << name << "; no profile was written\n";
            return 3;
        }
        auto smf = midi::readSmf(bytes.value());
        midi::ImportReport rep;
        auto c = smf ? midi::smfToComposition(smf.value(), rep) : Result<Composition>(smf.error());
        if (!c) {
            std::cerr << "error: " << name << " is not a valid MIDI file (" << c.error().message << "); no profile was written\n";
            return 4;
        }
        songs.push_back(std::move(c.value()));
        sources.push_back({name, hash.value().first, nullptr});
    }
    for (std::size_t i = 0; i < songs.size(); ++i) sources[i].song = &songs[i];
    const auto profile = analysis::deriveStyleProfile(sources);
    auto w = writeTextAtomic(out, analysis::styleProfileJson(profile).dump(1) + "\n", false);
    if (!w) {
        std::cerr << "error: cannot write " << out << ": " << w.error().message << "\n";
        return 3;
    }
    std::cout << "style profile: " << files.size() << " files -> " << out << "\n";
    return 0;
}
