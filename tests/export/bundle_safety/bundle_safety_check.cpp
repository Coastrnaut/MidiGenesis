// MG-1041 (Round 8 F11-5, R8F12-AC04 and the bundle part of R8F11): bundle staging, replace consent, safe names and
// repeat-export byte identity. Every case prints one outcome line; the lines are compared with the hand-typed
// expected.txt (argv[1]) and any difference fails the check. Scratch folder: argv[2] (removed first).
//   mg_core_tests bundle_safety_check EXPECTED.txt SCRATCH
// Amendment 001 adds the interrupted-replace and one-revision cases (bundle_interrupted_cases.cpp).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <aclapi.h>
#endif

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/json.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/song.h"

#include "bundle_interrupted_cases.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}
void writeAll(const fs::path& p, const std::string& text) {
    std::ofstream out(p, std::ios::binary);
    out << text;
}

// relative path -> sha256 of every file under dir
std::map<std::string, std::string> hashTree(const fs::path& dir) {
    std::map<std::string, std::string> m;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return m;
    for (const auto& e : fs::recursive_directory_iterator(dir, ec))
        if (e.is_regular_file()) m[pathToUtf8(fs::relative(e.path(), dir))] = sha256Hex(readAll(e.path()));
    return m;
}

// helper folders left by an export (".partial-<token>" or ".previous-<token>")
bool noHelpers(const fs::path& parent) {
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(parent, ec)) {
        const std::string n = pathToUtf8(e.path().filename());
        if (n.find(".partial-") != std::string::npos || n.find(".previous-") != std::string::npos) return false;
    }
    return true;
}
bool isEmptyDir(const fs::path& d) {
    std::error_code ec;
    return fs::is_directory(d, ec) && fs::directory_iterator(d, ec) == fs::directory_iterator();
}

// Read-only parent: creating entries is denied (Windows: a deny ACE for the current user on adding files and folders,
// because the read-only attribute does not stop that on a folder; elsewhere: the owner's write bit is removed).
#ifdef _WIN32
struct DenyCreate {
    fs::path dir;
    PACL oldDacl = nullptr;
    PSECURITY_DESCRIPTOR sd = nullptr;
    bool active = false;
    explicit DenyCreate(const fs::path& d) : dir(d) {
        if (GetNamedSecurityInfoW(dir.c_str(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, &oldDacl, nullptr, &sd) != ERROR_SUCCESS) return;
        EXPLICIT_ACCESSW ea{};
        BuildExplicitAccessWithNameW(&ea, const_cast<LPWSTR>(L"CURRENT_USER"), FILE_ADD_FILE | FILE_ADD_SUBDIRECTORY, DENY_ACCESS, NO_INHERITANCE);
        PACL newDacl = nullptr;
        if (SetEntriesInAclW(1, &ea, oldDacl, &newDacl) != ERROR_SUCCESS) return;
        active = SetNamedSecurityInfoW(const_cast<LPWSTR>(dir.c_str()), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, newDacl, nullptr) == ERROR_SUCCESS;
        LocalFree(newDacl);
    }
    ~DenyCreate() {
        if (active) SetNamedSecurityInfoW(const_cast<LPWSTR>(dir.c_str()), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, oldDacl, nullptr);
        if (sd) LocalFree(sd);
    }
};
#else
struct DenyCreate {
    fs::path dir;
    bool active = false;
    explicit DenyCreate(const fs::path& d) : dir(d) {
        std::error_code ec;
        fs::permissions(dir, fs::perms::owner_read | fs::perms::owner_exec, fs::perm_options::replace, ec);
        active = !ec;
    }
    ~DenyCreate() {
        std::error_code ec;
        if (active) fs::permissions(dir, fs::perms::owner_all, fs::perm_options::replace, ec);
    }
};
#endif

Composition song(const std::string& title) {
    gen::ComposeRequest r;
    r.title = title;
    r.preset = "synthwave";
    r.seed = 1041;
    r.form = "intro:2,verse:4";
    auto c = gen::composeSong(r);
    if (!c) throw std::runtime_error("composeSong: " + c.error().message);
    return c.value();
}

exporter::BundleOptions quick() {
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    bo.includeVariations = false;
    return bo;
}

// MG-3483: a sound backend that plays like the oscillator but reports a planted SoundFont (no FluidSynth, no real SoundFont).
class PlantedSoundFontBackend : public exporter::SynthBackend {
public:
    PlantedSoundFontBackend(fs::path file, std::string rendererVersion) : file_(std::move(file)), version_(std::move(rendererVersion)) {}
    std::string name() const override { return "planted-synth/" + pathToUtf8(file_.filename()); }
    bool available(std::string* = nullptr) const override { return true; }
    Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& opt) const override { return audio::render(c, opt); }
    std::optional<exporter::SoundFontUse> soundFont() const override {
        return exporter::SoundFontUse{pathToUtf8(file_.filename()), sha256Hex(readAll(file_)), "CC0 (planted)",
                                      exporter::soundFontFileVersion(pathToUtf8(file_))};
    }
    std::string rendererVersion() const override { return version_; }

private:
    fs::path file_;
    std::string version_;
};

// A planted SoundFont 2 header: RIFF sfbk, LIST INFO with an optional ifil 2.01, an INAM name and filler bytes.
void writePlantedSoundFont(const fs::path& p, bool withIfil, const std::string& filler) {
    const auto le32 = [](std::uint32_t v) { std::string b(4, '\0'); for (int i = 0; i < 4; ++i) b[i] = char((v >> (8 * i)) & 0xffu); return b; };
    std::string info = "INFO";
    if (withIfil) info += std::string("ifil") + le32(4) + std::string("\x02\x00\x01\x00", 4);
    info += std::string("INAM") + le32(8) + std::string("planted\0", 8);
    std::string body = "sfbk" + std::string("LIST") + le32(std::uint32_t(info.size())) + info + filler;
    writeAll(p, "RIFF" + le32(std::uint32_t(body.size())) + body);
}

exporter::BundleOptions withSound(const exporter::SynthBackend* backend) {
    exporter::BundleOptions bo;
    bo.includeVariations = false;
    bo.includeMusicXml = false;
    bo.audioBackend = backend;
    return bo;
}

std::string code(const Result<exporter::BundleResult>& r) { return r ? std::string("ok") : r.error().code; }
}  // namespace

MG_TEST_MAIN_ARGS(bundle_safety_check, int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--child") return bundle_interrupted::runChild(argc, argv);
    if (argc != 3) {
        std::fprintf(stderr, "usage: bundle_safety_check EXPECTED.txt SCRATCH\n");
        return 2;
    }
    const fs::path root = pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);
    std::vector<std::string> got;
    try {
        const Composition a = song("Original"), b = song("Changed");
        // US1: collision without and with replace
        {
            const fs::path p = root / "collision";
            fs::create_directories(p);
            auto first = exporter::exportBundle(a, nullptr, pathToUtf8(p), "song", quick());
            if (!first) throw std::runtime_error("first export: " + first.error().message);
            const auto before = hashTree(p / "song");
            auto again = exporter::exportBundle(b, nullptr, pathToUtf8(p), "song", quick());
            got.push_back("collision_no_replace " + code(again) + (hashTree(p / "song") == before ? " old_unchanged" : " old_changed"));
            auto bo = quick();
            bo.replace = true;
            auto rep = exporter::exportBundle(b, nullptr, pathToUtf8(p), "song", bo);
            const bool isNew = rep && readAll(p / "song" / "manifest.json").find("\"Changed\"") != std::string::npos;
            got.push_back("collision_replace " + code(rep) + (isNew ? " new_bundle" : " old_bundle") + (noHelpers(p) ? " no_helpers" : " helpers_left"));
        }
        // US1: folders named like the old fixed helper folders belong to the user and are never touched
        {
            const fs::path p = root / "user";
            fs::create_directories(p / "song.partial");
            fs::create_directories(p / "song.previous");
            writeAll(p / "song.partial" / "mine.txt", "user data 1");
            writeAll(p / "song.previous" / "mine.txt", "user data 2");
            auto bo = quick();
            bo.replace = true;
            auto r1 = exporter::exportBundle(a, nullptr, pathToUtf8(p), "song", bo);
            auto r2 = exporter::exportBundle(b, nullptr, pathToUtf8(p), "song", bo);
            const bool partialOk = readAll(p / "song.partial" / "mine.txt") == "user data 1";
            const bool previousOk = readAll(p / "song.previous" / "mine.txt") == "user data 2";
            got.push_back("user_folders " + (r1 ? code(r2) : code(r1)) + (partialOk ? " song.partial_untouched" : " song.partial_changed") +
                          (previousOk ? " song.previous_untouched" : " song.previous_changed") + (noHelpers(p) ? " no_helpers" : " helpers_left"));
        }
        // US1: a failure after the old bundle moved aside restores it
        {
            const fs::path p = root / "swap";
            fs::create_directories(p);
            if (!exporter::exportBundle(a, nullptr, pathToUtf8(p), "song", quick())) throw std::runtime_error("swap: first export failed");
            const auto before = hashTree(p / "song");
            auto bo = quick();
            bo.replace = true;
            bo.failAfterSwap = true;
            auto r = exporter::exportBundle(b, nullptr, pathToUtf8(p), "song", bo);
            got.push_back("fail_after_swap " + code(r) + (hashTree(p / "song") == before ? " old_restored" : " old_lost") + (noHelpers(p) ? " no_helpers" : " helpers_left"));
        }
        // FR-008: a write that fails while staging is bundle.io; only this call's staging is removed, the old bundle stays
        {
            const fs::path p = root / "write";
            fs::create_directories(p);
            if (!exporter::exportBundle(a, nullptr, pathToUtf8(p), "song", quick())) throw std::runtime_error("write: first export failed");
            const auto before = hashTree(p / "song");
            auto bo = quick();
            bo.replace = true;
            bo.failAfterFile = "chord_progression.json";
            auto r = exporter::exportBundle(b, nullptr, pathToUtf8(p), "song", bo);
            got.push_back("write_failure " + code(r) + (hashTree(p / "song") == before ? " old_unchanged" : " old_changed") + (noHelpers(p) ? " no_helpers" : " helpers_left"));
        }
        // US1: a file with the bundle's name is never replaced, even with replace
        {
            const fs::path p = root / "file";
            fs::create_directories(p);
            writeAll(p / "song", "not a bundle");
            auto bo = quick();
            bo.replace = true;
            auto r = exporter::exportBundle(a, nullptr, pathToUtf8(p), "song", bo);
            got.push_back("target_file " + code(r) + (readAll(p / "song") == "not a bundle" && fs::is_regular_file(p / "song") ? " file_unchanged" : " file_changed"));
        }
        // US2: names made safe
        {
            const fs::path p = root / "names";
            fs::create_directories(p);
            const std::pair<const char*, std::string> names[] = {
                {"name_reserved", "CON"},
                {"name_reserved_ext", "aux.txt"},
                {"name_unicode", "Caf\xC3\xA9 \xC3\x9Cn\xC3\xAF" "code"},
                {"name_invalid", "a:b*c?"},
                {"name_separator", "AC/DC"},
            };
            for (const auto& [label, name] : names) {
                auto r = exporter::exportBundle(a, nullptr, pathToUtf8(p), name, quick());
                const std::string folder = r ? pathToUtf8(pathFromUtf8(r.value().directory).filename()) : std::string("-");
                const bool child = r && pathFromUtf8(r.value().directory).parent_path() == p;
                got.push_back(std::string(label) + " " + code(r) + " " + folder + (r && !child ? " not_a_direct_child" : ""));
            }
        }
        // the same parent folder written with a trailing separator
        {
            const fs::path p = root / "slash";
            fs::create_directories(p);
            auto r = exporter::exportBundle(a, nullptr, pathToGenericUtf8(p) + "/", "song", quick());
            got.push_back("name_parent_slash " + code(r) + (fs::exists(p / "song" / "manifest.json") ? " song" : " -"));
        }
        // US2: traversal refused before anything is written
        {
            const fs::path p = root / "traversal" / "inner";
            fs::create_directories(p);
            const std::pair<const char*, std::string> names[] = {
                {"traversal_backslash", "..\\..\\escape"}, {"traversal_slash", "../escape"}, {"traversal_dots", ".."}};
            for (const auto& [label, name] : names) {
                auto r = exporter::exportBundle(a, nullptr, pathToUtf8(p), name, quick());
                const bool nothing = isEmptyDir(p) && !fs::exists(root / "traversal" / "escape") && !fs::exists(root / "escape");
                got.push_back(std::string(label) + " " + code(r) + (nothing ? " nothing_written" : " something_written"));
            }
        }
        // missing parent
        {
            const fs::path p = root / "missing";
            auto r = exporter::exportBundle(a, nullptr, pathToUtf8(p), "song", quick());
            got.push_back("missing_parent " + code(r) + (!fs::exists(p) ? " nothing_written" : " something_written"));
        }
        // read-only parent
        {
            const fs::path p = root / "readonly";
            fs::create_directories(p);
            std::string c;
            {
                DenyCreate deny(p);
                if (!deny.active) throw std::runtime_error("cannot make the parent read-only");
                c = code(exporter::exportBundle(a, nullptr, pathToUtf8(p), "song", quick()));
            }
            got.push_back("readonly_parent " + c + (isEmptyDir(p) ? " nothing_written" : " something_written"));
        }
        // US3: repeat export on one build, with audio and variations: every .mid, .json and .musicxml file identical
        {
            const fs::path p1 = root / "repeat1", p2 = root / "repeat2";
            fs::create_directories(p1);
            fs::create_directories(p2);
            exporter::BundleOptions full;  // defaults: audio, variations, MusicXML
            auto r1 = exporter::exportBundle(a, nullptr, pathToUtf8(p1), "song", full);
            auto r2 = exporter::exportBundle(a, nullptr, pathToUtf8(p2), "song", full);
            if (!r1 || !r2) throw std::runtime_error("repeat export failed");
            const auto h1 = hashTree(p1 / "song"), h2 = hashTree(p2 / "song");
            bool same = h1.size() == h2.size() && !h1.empty();
            int compared = 0;
            for (const auto& [rel, h] : h1) {
                const std::string ext = pathToUtf8(pathFromUtf8(rel).extension());
                if (ext != ".mid" && ext != ".json" && ext != ".musicxml") continue;
                ++compared;
                auto it = h2.find(rel);
                if (it == h2.end() || it->second != h) { same = false; std::cout << "differs: " << rel << "\n"; }
            }
            const bool wavSame = h1.count("preview.wav") && h2.count("preview.wav") && h1.at("preview.wav") == h2.at("preview.wav");
            std::cout << "repeat: " << compared << " MIDI/JSON/MusicXML files compared; preview.wav " << (wavSame ? "equal" : "different")
                      << " (outside the MIDI identity)\n";
            const std::string man = readAll(p1 / "song" / "manifest.json");
            const bool identity = man.find("\"identity\"") != std::string::npos && man.find("\"byte_identical\"") != std::string::npos &&
                                  man.find("\"build_dependent\"") != std::string::npos;
            got.push_back(std::string("repeat_identity ok ") + (same && compared > 0 ? "mid_json_musicxml_identical" : "files_differ") +
                          (h1.count("preview.wav") ? " wav_reported_separately" : " no_wav") + (identity ? " identity_block" : " no_identity_block"));
            std::string paths1, paths2;  // the sorted path lists, so a missing or extra file of any type is a difference
            for (const auto& [rel, h] : h1) paths1 += rel + "\n";
            for (const auto& [rel, h] : h2) paths2 += rel + "\n";
            got.push_back(std::string("repeat_path_lists ") + (paths1 == paths2 && !paths1.empty() ? "same_paths" : "paths_differ"));
            // planted: one MIDI byte changed in the second export must be detected by the same comparison
            const fs::path mid = p2 / "song" / "full_composition.mid";
            std::string bytes = readAll(mid);
            bytes[bytes.size() / 2] = static_cast<char>(bytes[bytes.size() / 2] ^ 0x01);
            writeAll(mid, bytes);
            got.push_back(std::string("planted_byte_change ") + (hashTree(p2 / "song") != h1 ? "detected" : "missed"));
        }
        // MG-3483: the manifest's renderer entry and the bundle check's rule for it
        {
            const fs::path p = root / "renderer";
            fs::create_directories(p);
            writePlantedSoundFont(p / "a.sf2", true, "first");
            writePlantedSoundFont(p / "b.sf2", true, "second");
            writePlantedSoundFont(p / "noifil.sf2", false, "third");
            const PlantedSoundFontBackend sa(p / "a.sf2", "2.3.4"), sb(p / "b.sf2", "2.3.4"), sn(p / "noifil.sf2", "");
            const auto exportWith = [&](const exporter::SynthBackend* be, const std::string& name) {
                auto r = exporter::exportBundle(a, nullptr, pathToUtf8(p), name, withSound(be));
                if (!r) throw std::runtime_error("renderer export " + name + ": " + r.error().message);
                return p / name;
            };
            const auto manifestOf = [](const fs::path& dir) {
                auto j = Json::parse(readAll(dir / "manifest.json"));
                if (!j) throw std::runtime_error("manifest not JSON");
                return j.value();
            };
            const auto checkCode = [](const fs::path& dir) {
                auto st = exporter::checkBundleFiles(pathToUtf8(dir));
                return st.ok() ? std::string("ok") : st.error().code;
            };
            const fs::path da = exportWith(&sa, "a"), da2 = exportWith(&sa, "a2"), db = exportWith(&sb, "b"), dn = exportWith(&sn, "n");
            const fs::path dosc = exportWith(nullptr, "osc");
            const Json ma = manifestOf(da);
            const Json& e = ma["audio"]["renderer"];
            const bool hashOk = e["soundfont"]["sha256"].asString() == sha256Hex(readAll(p / "a.sf2"));
            const bool nameOk = e["name"].asString() == "planted-synth/a.sf2";
            got.push_back("renderer_entry " + checkCode(da) + (nameOk ? " name" : " wrong_name") + " version=" + e["version"].asString() +
                          " soundfont=" + e["soundfont"]["name"].asString() + (hashOk ? " sha256" : " wrong_sha256") +
                          " sfversion=" + e["soundfont"]["version"].asString());
            const Json mn = manifestOf(dn);
            const Json& en = mn["audio"]["renderer"];
            got.push_back("renderer_unknown_versions " + checkCode(dn) + " version=" + en["version"].asString() + " sfversion=" +
                          en["soundfont"]["version"].asString());
            const bool differ = manifestOf(db)["audio"]["renderer"].dump(0) != e.dump(0);
            const bool repeatSame = readAll(da / "manifest.json") == readAll(da2 / "manifest.json");
            got.push_back(std::string("renderer_other_soundfont ") + (differ ? "entries_differ" : "entries_equal") +
                          (repeatSame ? " repeat_same_bytes" : " repeat_differs"));
            // planted: entry removed (manifest.json is not in its own file list, so the hashes still match)
            {
                Json m = manifestOf(da2);
                Json au = Json::object();
                for (const auto& [k, v] : m["audio"].asObject())
                    if (k != "renderer") au[k] = v;
                m["audio"] = au;
                writeAll(da2 / "manifest.json", m.dump(1) + "\n");
                auto st = exporter::checkBundleFiles(pathToUtf8(da2));
                const bool says = !st.ok() && st.error().message.find("no complete renderer entry") != std::string::npos;
                got.push_back("planted_entry_removed " + checkCode(da2) + (says ? " says_missing" : " silent"));
            }
            // planted: the entry names another SoundFont hash
            {
                Json m = manifestOf(db);
                const std::string recordHash = m["audio"]["renderer"]["soundfont"]["sha256"].asString();
                const std::string other = sha256Hex(readAll(p / "a.sf2"));
                m["audio"]["renderer"]["soundfont"]["sha256"] = other;
                writeAll(db / "manifest.json", m.dump(1) + "\n");
                auto st = exporter::checkBundleFiles(pathToUtf8(db));
                const bool both = !st.ok() && st.error().message.find(other) != std::string::npos &&
                                  st.error().message.find(recordHash) != std::string::npos;
                got.push_back("planted_other_soundfont " + checkCode(db) + (both ? " names_both" : " names_not_both"));
            }
            const Json mo = manifestOf(dosc);
            got.push_back("renderer_oscillator " + checkCode(dosc) + (mo["audio"].contains("renderer") ? " has_entry" : " no_entry") +
                          (fs::exists(dosc / "preview.wav.soundfont.json") ? " record" : " no_record"));
        }
        bundle_interrupted::runCases(argv[0], root / "interrupted", got);
    } catch (const std::exception& e) {
        std::cout << "bundle_safety_check: exception: " << e.what() << "\n";
        return 1;
    }
    std::ifstream in(pathFromUtf8(argv[1]), std::ios::binary);
    std::vector<std::string> want;
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) want.push_back(line);
    }
    int bad = 0;
    for (std::size_t i = 0; i < std::max(got.size(), want.size()); ++i) {
        const std::string g = i < got.size() ? got[i] : "<none>", w = i < want.size() ? want[i] : "<none>";
        std::cout << (g == w ? "ok   " : "FAIL ") << g << (g == w ? "" : "   (expected: " + w + ")") << "\n";
        if (g != w) ++bad;
    }
    std::error_code e2;
    fs::remove_all(root, e2);
    if (bad) {
        std::cout << "bundle_safety_check: " << bad << " of " << want.size() << " outcomes differ\n";
        return 1;
    }
    std::cout << "bundle_safety_check: OK " << got.size() << " outcomes as expected\n";
    return 0;
}
