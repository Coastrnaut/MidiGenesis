#pragma once
// MG-2446 (extends MG-334): what a folder picked by hand is, before a song is opened from it. A song folder (it holds the
// song marker file), a folder inside a song folder (the nearest of 8 parents holds the marker), a folder that is not a
// song but holds files `ws import` reads, any other folder, a missing folder or a file. Every answer but "song" has a
// stable reason code and one plain sentence naming folders by their last name only. Reads names only: it never opens,
// locks or changes a song. Contract: specs/2446-mg-2446-extends-mg-334-library-integration/contracts/song-folder-check.md.
// Part of mg_core: no Qt (the marker file name is passed in).
#include <cstddef>
#include <string>
#include <string_view>

namespace mg::ws {

enum class FolderKind { Song, InsideSong, Importable, NotSong, Missing, NotFolder };
std::string_view folderKindName(FolderKind k);  // song | inside_song | importable | not_song | missing | not_folder

inline constexpr int kSongFolderSearchLevels = 8;

struct SongFolderCheck {
    FolderKind kind = FolderKind::NotSong;
    std::string code;        // empty for a song; ws.library.inside_song | importable | not_song | folder_missing | not_folder
    std::string sentence;    // empty for a song
    std::string songFolder;  // InsideSong: the enclosing song folder's last name
    std::size_t importable = 0;  // Importable: files directly in the folder that `ws import` may read
};

SongFolderCheck checkSongFolder(const std::string& path, std::string_view markerFile);

}  // namespace mg::ws
