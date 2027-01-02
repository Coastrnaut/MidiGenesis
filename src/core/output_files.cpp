#include "midigenesis/core/output_files.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <system_error>
#include <utility>

#include "midigenesis/core/call_guard.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/text.h"

namespace mg {

namespace fs = std::filesystem;

std::string outputClash(const std::vector<NamedFile>& given, const std::vector<NamedFile>& inputs, FileIdentityQuestion ask) {
    std::vector<NamedFile> outputs = given;
    std::error_code ec;
    for (const auto& out : given)
        if (out.keepsBackup && !out.path.empty() && fs::exists(pathFromUtf8(out.path), ec))
            outputs.push_back({"the backup of " + out.what, out.path + ".bak"});
    // Each name is looked up once, so a long list (4096 candidates of `suggest`) asks the disk about few pairs only: one
    // file has one size, and a file that does not exist yet can only be the same by its full name.
    struct Seen {
        NamedFile file;
        fs::path path;
        bool exists = false, known = true;  // known: the disk could say both
        std::uintmax_t size = 0;
        std::string lowerName{}, lowerLast{};  // the full name and its last part
    };
    const auto look = [](const std::vector<NamedFile>& files) {
        std::vector<Seen> all;
        for (const auto& f : files) {
            if (f.path.empty()) continue;
            Seen s{f, pathFromUtf8(f.path)};
            std::error_code asked, sized;
            s.exists = fs::exists(s.path, asked);
            if (s.exists) s.size = fs::file_size(s.path, sized);
            s.known = !asked && !sized;
            s.lowerName = pathToUtf8(fullPathName(s.path));
            for (char& c : s.lowerName)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            s.lowerLast = s.lowerName.substr(s.lowerName.find_last_of("/\\") + 1);
            all.push_back(std::move(s));
        }
        return all;
    };
    const auto compared = [ask](const Seen& a, const Seen& b) {
        // Two new names can be one file only when their last parts are equal (a network path to one folder).
        if (a.known && b.known && (a.exists && b.exists ? a.size != b.size : a.exists != b.exists ? a.lowerName != b.lowerName : a.lowerLast != b.lowerLast))
            return SameFile::No;
        return compareFiles(a.path, b.path, ask);
    };
    const auto unknown = [](const NamedFile& x, const NamedFile& y) {  // MG-4870: never guessed
        return "cannot tell whether " + x.what + " and " + y.what + " are one file: " + x.path + "; choose another name for " + x.what + "; nothing was written";
    };
    const auto written = look(outputs), read = look(inputs);
    for (const auto& out : written)
        for (const auto& in : read)
            if (const auto s = compared(out, in); s != SameFile::No)
                return s == SameFile::Unknown ? unknown(out.file, in.file) : out.file.what + " is " + in.file.what + ": " + out.file.path + "; nothing was written";
    for (std::size_t i = 0; i < written.size(); ++i)
        for (std::size_t k = i + 1; k < written.size(); ++k)
            if (const auto s = compared(written[i], written[k]); s == SameFile::Unknown)
                return unknown(written[k].file, written[i].file);
            else if (s == SameFile::Yes)
                return written[i].file.what + " and " + written[k].file.what + " are the same file: " + written[k].file.path + "; nothing was written";
    return {};
}

namespace {
struct SongEnding {
    const char* ending;
    const char* what;
};
const SongEnding* songEnding(const std::string& name) {
    static constexpr SongEnding kEndings[] = {{".mgproj", "project"}, {".mgl", "plan"}, {".mgchart", "chart"}};
    const std::string lower = text::asciiLower(name);
    for (const auto& e : kEndings)
        if (lower.ends_with(e.ending)) return &e;
    return nullptr;
}

// The file that Windows opens for a typed name: it drops dots and spaces at the end ("song.mgl." is song.mgl), and a colon begins
// a stream of the file ("song.mgl::$DATA"). Elsewhere both are ordinary letters of a name.
fs::path openedFile(const std::string& typed) {
    const fs::path path = pathFromUtf8(typed);
    if constexpr (fs::path::preferred_separator != '\\') return path;
    std::string name = pathToUtf8(path.filename());
    name.resize(std::min(name.size(), name.find(':')));
    while (!name.empty() && (name.back() == '.' || name.back() == ' ')) name.pop_back();
    return name.empty() ? path : path.parent_path() / pathFromUtf8(name);
}
}  // namespace

std::string midiOverSong(const NamedFile& out, const std::string& projectWay) {
    if (out.path.empty()) return {};
    const fs::path file = openedFile(out.path);
    if (const SongEnding* e = songEnding(pathToUtf8(file)))
        return out.what + " " + out.path + " would be a MIDI file with the ending of a " + e->what + " (" + e->ending +
               "); nothing was written. Choose a name that ends in .mid" + projectWay;
    // A project's first line begins with the hash and the format's name (projectTextWith in project.cpp); its plan comes after them.
    std::error_code ec;
    if (!fs::is_regular_file(file, ec)) return {};
    std::string head(512, '\0');
    std::ifstream in(file, std::ios::binary);
    in.read(head.data(), static_cast<std::streamsize>(head.size()));
    head.resize(static_cast<std::size_t>(in.gcount()));
    head.resize(std::min(head.size(), head.find('\n')));
    const std::string advice = "a MIDI file would replace it; nothing was written. Choose another name that ends in .mid" + projectWay;
    if (!head.empty() && head.front() == '{' && head.find("\"midigenesis.project\"") != std::string::npos)
        return out.what + " " + out.path + " is a MidiGenesis project, and " + advice;
    // A link and a short Windows name (OTHER~1.MGC) lead to a file whose own name has the ending.
    const fs::path real = fs::canonical(file, ec);
    if (ec) return {};
    if (const SongEnding* e = songEnding(pathToUtf8(real)))
        return out.what + " " + out.path + " leads to the " + e->what + " " + pathToUtf8(real.filename()) + ", and " + advice;
    return {};
}

std::string fileClash(const std::string& output, const std::vector<std::string>& others, const std::string& same, FileIdentityQuestion ask) {
    if (output.empty()) return same;
    std::string unknown;
    for (const auto& other : others) {
        if (other.empty()) continue;
        const auto answer = compareFiles(pathFromUtf8(output), pathFromUtf8(other), ask);
        if (answer == SameFile::Yes) return same;
        if (answer == SameFile::Unknown && unknown.empty())
            unknown = "cannot tell whether " + output + " and " + other + " are one file; choose another name for " + output + "; nothing was written";
    }
    return unknown;
}

std::string placeText(SameFile answer, const fs::path& target, const std::string& inside) {
    if (answer != SameFile::Unknown) return inside;
    return "cannot tell whether '" + pathToUtf8(target) + "' lies in the song's folder; choose another place; nothing was written";
}

bool insideFolder(const std::string& file, const std::string& folder, FileIdentityQuestion ask) {
    const fs::path root = pathFromUtf8(folder);
    std::error_code ec;
    if (file.empty()) return false;
    if (!fs::exists(root, ec)) return static_cast<bool>(ec);
    if (!fs::is_directory(root, ec)) return false;
    const auto below = [&root, ask](fs::path p) {
        bool nearest = true;
        for (fs::path up = p.parent_path(); up != p; p = up, up = p.parent_path(), nearest = false) {
            const auto answer = compareFiles(up, root, ask);
            if (answer == SameFile::Yes || (nearest && answer == SameFile::Unknown)) return true;  // never guessed
        }
        return false;
    };
    const fs::path name = pathFromUtf8(file);
    return below(fs::absolute(name, ec).lexically_normal()) || below(fullPathName(name));
}

std::vector<std::string> existingFiles(const std::vector<std::string>& paths) {
    std::vector<std::string> found;
    std::error_code ec;
    for (const auto& p : paths)
        if (fs::exists(pathFromUtf8(p), ec)) found.push_back(p);
    return found;
}

namespace {

// One target of the set with its working files, which lie in the same folder so that a rename is enough.
struct Member {
    std::string name;  // as messages give it
    fs::path target;
    std::string bytes;
    fs::path copyFrom;        // a backup: its content is this file's instead of `bytes`
    bool existed = false;
    bool replaced = false;
    fs::perms rights = fs::perms::unknown;  // of the earlier file
    fs::path fresh;           // the new content, complete
    fs::path earlier;         // a copy of the earlier content; empty when there is none to put back
};

std::atomic<unsigned long long> workCounter{0};

fs::path workFile(const fs::path& target, const char* ending) {
    return target.parent_path() / (".mg-" + std::to_string(platform::currentProcessId()) + "-" + std::to_string(++workCounter) + ending);
}

void makeRemovable(const fs::path& p) {
    std::error_code ec;
    fs::permissions(p, fs::perms::owner_write, fs::perm_options::add, ec);
}

void discard(const fs::path& p) {
    std::error_code ec;
    if (!p.empty()) fs::remove(p, ec);
}

std::string named(const Member& m, const std::string& reason) { return "cannot write '" + m.name + "': " + reason; }

// Writes the new content beside the target and, when `keepEarlier`, copies the content it will replace.
Status prepare(Member& m, bool keepEarlier) {
    std::error_code ec;
    if (m.target.filename().empty()) return Status::fail("io.open", named(m, "the path names no file"));
    if (fs::is_directory(m.target, ec)) return Status::fail("io.rename", named(m, "a folder has that name"));
    m.existed = fs::exists(m.target, ec);
    m.fresh = workFile(m.target, ".new");
    if (!m.copyFrom.empty()) {
        fs::copy_file(m.copyFrom, m.fresh, ec);
        if (ec) return Status::fail("io.backup", named(m, ec.message()));
        makeRemovable(m.fresh);
    } else if (const auto st = platform::saveAtomic(m.fresh, m.bytes); !st && st.error().code != "io.folder_flush") {
        // The shared message names the working file; the reason of the system follows "': ".
        const auto& text = st.error().message;
        const auto at = text.find("': ");
        return Status::fail(st.error().code, named(m, at == std::string::npos ? "the new content could not be stored" : text.substr(at + 3)));
    }
    if (!keepEarlier || !m.existed) return okStatus();
    m.rights = fs::status(m.target, ec).permissions();
    m.earlier = workFile(m.target, ".old");
    if (fs::is_symlink(m.target, ec)) {
        fs::copy_symlink(m.target, m.earlier, ec);
        if (!ec) return okStatus();
    }
    fs::copy_file(m.target, m.earlier, ec);
    if (ec) return Status::fail("io.backup", named(m, "its earlier content could not be copied: " + ec.message()));
    makeRemovable(m.earlier);
    return okStatus();
}

// Gives a replaced target its earlier content again, or removes it when there was none.
bool putBack(Member& m, const ReplaceFault& fault) {
    platform::SaveOptions o;
    if (fault) o.failAt = fault(m.name, true);
    std::error_code ec;
    if (!m.existed) return o.failAt == platform::SaveStep::None && (fs::remove(m.target, ec), !ec);
    const bool link = fs::is_symlink(m.earlier, ec);
    if (const auto st = platform::replaceFile(m.earlier, m.target, o); !st && st.error().code != "io.folder_flush") return false;
    if (!link && m.rights != fs::perms::unknown) fs::permissions(m.target, m.rights, ec);
    m.earlier.clear();
    return true;
}

std::string join(const std::vector<std::string>& names) {
    std::string all;
    for (const auto& n : names) all += (all.empty() ? "" : ", ") + n;
    return all;
}

// After a failed replacement: puts everything back and says what each file holds now.
std::string undo(std::vector<Member>& set, const ReplaceFault& fault) {
    std::vector<std::string> isNew, asBefore;
    std::string kept;
    for (auto& m : set) {
        if (!m.replaced || putBack(m, fault)) {
            asBefore.push_back(m.name);
            continue;
        }
        isNew.push_back(m.name);
        if (m.earlier.empty()) continue;
        kept += "; the earlier content of " + m.name + " is kept in " + pathToUtf8(m.earlier);
        m.earlier.clear();  // the only copy: never removed here
    }
    if (isNew.empty()) return "; no file was changed";
    return "; new: " + join(isNew) + "; as before: " + join(asBefore) + kept;
}

}  // namespace

bool filesInPlace(const Status& st) { return st.ok() || st.error().code == "io.folder_flush"; }

Status writeFilesTogether(const std::vector<FileToWrite>& files, const ReplaceFault& fault) {
    if (core::guardWrite("file.save")) return Status::fail("gen.not_read_only", "a GEN tool call may not write files");
    std::vector<Member> set;
    std::error_code ec;
    for (const auto& f : files) {
        const fs::path target = pathFromUtf8(f.path);
        if (f.keepBackup && fs::is_regular_file(target, ec)) {
            Member backup;
            backup.name = f.path + ".bak";
            backup.target = pathFromUtf8(backup.name);
            backup.copyFrom = target;
            set.push_back(std::move(backup));
        }
        Member m;
        m.name = f.path;
        m.target = target;
        m.bytes = f.bytes;
        set.push_back(std::move(m));
    }
    for (std::size_t i = 0; i < set.size(); ++i)
        for (std::size_t k = i + 1; k < set.size(); ++k)
            if (const auto why = fileClash(pathToUtf8(set[k].target), {pathToUtf8(set[i].target)}, "'" + set[i].name + "' and '" + set[k].name + "' are the same file; no file was changed"); !why.empty())
                return Status::fail("io.same_file", why);

    const auto cleanUp = [&set] {
        for (const auto& m : set) {
            if (!m.replaced) discard(m.fresh);
            discard(m.earlier);
        }
    };
    for (std::size_t i = 0; i < set.size(); ++i)
        if (const auto st = prepare(set[i], i + 1 < set.size()); !st) {  // the last one is never put back
            cleanUp();
            return Status::fail(st.error().code, st.error().message + "; no file was changed");
        }

    std::optional<Error> notConfirmed;
    for (auto& m : set) {
        platform::SaveOptions o;
        if (fault) o.failAt = fault(m.name, false);
        const auto st = platform::replaceFile(m.fresh, m.target, o);
        if (!st && st.error().code != "io.folder_flush") {
            const std::string state = undo(set, fault);
            cleanUp();
            return Status::fail(st.error().code, named(m, st.error().message) + state);
        }
        m.replaced = true;
        if (!st) {
            const std::string& said = st.error().message;  // "replaced, but the folder could not be flushed", perhaps with ": " and a reason
            const auto reason = said.find(": ");
            notConfirmed = Error{st.error().code, "'" + m.name + "' was written, but the disk didn't confirm that it is stored" +
                                                      (reason == std::string::npos ? std::string() : said.substr(reason))};
        }
    }
    cleanUp();
    if (notConfirmed) return *notConfirmed;
    return okStatus();
}

std::string withFileNames(const Error& error, const std::vector<FileToWrite>& files) {
    std::string message = error.message;
    if (error.code == "io.folder_flush") message += "; all files are new";
    else if (!message.ends_with("no file was changed")) return message;  // that message names the state of each file itself
    std::vector<std::string> names;
    for (const auto& f : files) names.push_back(f.path);
    return message + " (" + join(names) + ")";
}

}  // namespace mg
