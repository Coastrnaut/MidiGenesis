// MG-1615 backlog.cap_0224.ac01_unicode_title_valid_folder: six long Unicode titles of about 256 bytes (Greek, Japanese,
// Arabic, Devanagari, emoji, Latin letters with combining accents) each give a proposed song folder name of at most 80
// characters and 128 bytes, cut at a whole character, valid text with no forbidden character, no trailing space or
// period and no device name; the folder is created in a scratch folder and found by the same name; the song made with
// the title keeps the full title, never the folder name. A device name whose " song" passes the byte limit is cut to
// fit (FR-003); short titles keep today's names. Qt-free, offline.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/file_names.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

std::string repeat(const char* piece, int times) {
    std::string s;
    for (int i = 0; i < times; ++i) s += piece;
    return s;
}

std::size_t chars(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s) n += (c & 0xC0) != 0x80;
    return n;
}

bool forbidden(unsigned char c) {
    return c < 0x20 || c == 0x7F || c == '<' || c == '>' || c == ':' || c == '"' || c == '/' || c == '\\' || c == '|' || c == '?' ||
           c == '*';
}

struct Scratch {
    std::filesystem::path dir;
    Scratch() {
        std::error_code ec;
        dir = std::filesystem::temp_directory_path(ec) / ("mg-1615-" + std::to_string(static_cast<long long>(std::filesystem::file_time_type::clock::now().time_since_epoch().count())));
        std::filesystem::create_directories(dir, ec);
    }
    ~Scratch() {
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }
};

int checkTitle(const std::string& title, const std::filesystem::path& parent) {
    const std::string f = composer::proposeFolderName(title);
    std::fprintf(stderr, "unicode_title_folder_check: title %zu bytes -> folder %zu bytes, %zu characters\n", title.size(), f.size(), chars(f));
    CHECK(!f.empty() && f != composer::kUntitledFolder);
    CHECK(f.size() <= 128 && chars(f) <= 80);
    CHECK(mgl::isValidUtf8(f));
    for (unsigned char c : f) CHECK(!forbidden(c));
    CHECK(f.back() != ' ' && f.back() != '.');
    CHECK(!mg::isReservedDeviceName(f));
    // a whole-character cut: the name is a prefix of the title's own characters
    CHECK(title.compare(0, f.size(), f) == 0);
    std::error_code ec;
    const std::filesystem::path folder = parent / std::filesystem::path(std::u8string(f.begin(), f.end()));
    CHECK(std::filesystem::create_directory(folder, ec) && !ec);
    bool found = false;
    for (const auto& e : std::filesystem::directory_iterator(parent, ec))
        if (std::filesystem::equivalent(e.path(), folder, ec)) found = true;
    CHECK(found && std::filesystem::exists(folder, ec));
    std::filesystem::remove(folder, ec);

    ws::MemoryWorkspaceStore store;
    auto song = ws::WorkspaceService::create(store, title);
    CHECK(song.ok());
    CHECK(song->info().title == title && song->info().title != f);
    return 0;
}

}  // namespace

MG_TEST_MAIN(unicode_title_folder_check) {
    Scratch scratch;
    CHECK(std::filesystem::is_directory(scratch.dir));
    const std::vector<std::string> titles = {
        repeat("\xCE\xB1", 128),          // Greek alpha, 256 bytes
        repeat("\xE9\x9F\xB3", 85),       // Japanese 音, 255 bytes
        repeat("\xD8\xB9", 128),          // Arabic ain, 256 bytes
        repeat("\xE0\xA4\x95", 85),       // Devanagari ka, 255 bytes
        repeat("\xF0\x9F\x8E\xB5", 64),   // emoji 🎵, 256 bytes
        repeat("e\xCC\x81", 85),          // Latin e with a combining acute accent, 255 bytes
    };
    for (const auto& t : titles) {
        CHECK(t.size() >= 255 && t.size() <= 256);
        if (int r = checkTitle(t, scratch.dir)) return r;
    }

    // FR-003 exception: a device name whose " song" would pass 128 bytes is cut to fit.
    const std::string con = "CON." + repeat("\xF0\x9F\x8E\xB5", 31);
    CHECK(con.size() == 128);
    const std::string cf = composer::proposeFolderName(con);
    CHECK(cf.size() <= 128 && mgl::isValidUtf8(cf) && !mg::isReservedDeviceName(cf));
    CHECK(cf.rfind("CON song.", 0) == 0);
    CHECK(con.compare(3, cf.size() - 8, cf.substr(8)) == 0);  // " song" + the extension cut at a whole character

    // FR-003: titles of 128 bytes or less keep today's names.
    CHECK(composer::proposeFolderName("Morning song") == "Morning song");
    CHECK(composer::proposeFolderName("CON") == "CON song");
    CHECK(composer::proposeFolderName("NUL.txt") == "NUL song.txt");
    const std::string greek64 = repeat("\xCE\xB1", 64);  // 128 bytes, 64 characters: unchanged
    CHECK(composer::proposeFolderName(greek64) == greek64);
    std::printf("unicode_title_folder_check: OK\n");
    return 0;
}
