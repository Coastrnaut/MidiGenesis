// MG-2446: see include/midigenesis/workspace/song_folder_check.h.
#include "midigenesis/workspace/song_folder_check.h"

#include <filesystem>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/legacy_import.h"

namespace mg::ws {
namespace fs = std::filesystem;

std::string_view folderKindName(FolderKind k) {
    switch (k) {
        case FolderKind::Song: return "song";
        case FolderKind::InsideSong: return "inside_song";
        case FolderKind::Importable: return "importable";
        case FolderKind::NotSong: return "not_song";
        case FolderKind::Missing: return "missing";
        case FolderKind::NotFolder: return "not_folder";
    }
    return "not_song";
}

namespace {

std::string lastName(const fs::path& p) {
    fs::path q = p;
    if (!q.has_filename() && q.has_parent_path()) q = q.parent_path();  // a trailing separator
    const std::string n = pathToUtf8(q.filename());
    return n.empty() ? std::string("(top folder)") : n;
}

bool holdsMarker(const fs::path& dir, std::string_view marker) {
    std::error_code ec;
    return fs::is_regular_file(dir / pathFromUtf8(std::string(marker)), ec);
}

SongFolderCheck answer(FolderKind kind, const char* code, std::string sentence) {
    SongFolderCheck c;
    c.kind = kind;
    c.code = code;
    c.sentence = std::move(sentence);
    return c;
}

}  // namespace

SongFolderCheck checkSongFolder(const std::string& path, std::string_view markerFile) {
    std::error_code ec;
    fs::path p = pathFromUtf8(path);
    const std::string name = lastName(p);
    if (!fs::exists(p, ec))
        return answer(FolderKind::Missing, "ws.library.folder_missing", "The folder " + name + " does not exist.");
    if (!fs::is_directory(p, ec))
        return answer(FolderKind::NotFolder, "ws.library.not_folder",
                      name + " is a file, not a folder; pick the song's folder (or use Import for a file).");
    if (holdsMarker(p, markerFile)) {
        SongFolderCheck ok;
        ok.kind = FolderKind::Song;
        return ok;
    }
    fs::path abs = fs::absolute(p, ec);
    if (ec) abs = p;
    abs = abs.lexically_normal();
    fs::path up = abs.has_filename() ? abs.parent_path() : abs.parent_path().parent_path();
    for (int level = 0; level < kSongFolderSearchLevels && !up.empty(); ++level) {
        if (holdsMarker(up, markerFile)) {
            SongFolderCheck c = answer(FolderKind::InsideSong, "ws.library.inside_song",
                                       "The folder " + name + " is inside the song folder " + lastName(up) + "; open " +
                                           lastName(up) + " instead.");
            c.songFolder = lastName(up);
            return c;
        }
        if (up == up.parent_path()) break;
        up = up.parent_path();
    }
    std::size_t importable = 0;
    for (const auto& e : fs::directory_iterator(p, fs::directory_options::skip_permission_denied, ec)) {
        std::error_code ec2;
        if (e.is_regular_file(ec2) && legacyFormatForPath(pathToUtf8(e.path())).has_value()) ++importable;
    }
    if (importable > 0) {
        SongFolderCheck c = answer(FolderKind::Importable, "ws.library.importable",
                                   "The folder " + name + " is not a song, but it holds " + std::to_string(importable) +
                                       (importable == 1 ? " file" : " files") +
                                       " that may be imported; use Import to make a song from them.");
        c.importable = importable;
        return c;
    }
    return answer(FolderKind::NotSong, "ws.library.not_song", "The folder " + name + " is not a song folder.");
}

}  // namespace mg::ws
