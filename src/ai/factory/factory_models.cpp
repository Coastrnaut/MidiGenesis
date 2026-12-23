// MG-3909: the no-send model catalogue of the installed Claude Code CLI (see midigenesis/ai/factory.h and
// specs/3909-mg-3909-factory-model-alias/contracts/factory-models.md). It reads only the package file, in bounded chunks,
// and for the version only the names and sizes in its versions folder or the package.json beside a cli.js. It starts no
// program, opens no network connection and never opens the person's .claude folder, credentials or settings. The ids
// found are a hint: the CLI resolves an alias at send time, and every cell records the model that answered.
#include <algorithm>
#include <cctype>
#include <fstream>
#include <set>
#include <sstream>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

constexpr std::size_t kChunk = std::size_t{8} << 20;
constexpr std::size_t kOverlap = 64;  // longer than any id, so an id cut by a chunk edge is still seen whole

bool isDigit(char c) { return c >= '0' && c <= '9'; }

// The numeric parts of an id after "claude-<family>-": "5-6" -> {5, 6}. Empty when a part has 8 digits (a date).
std::vector<long long> versionParts(const std::string& id, const std::string& family) {
    std::vector<long long> parts;
    const std::string prefix = "claude-" + family + "-";
    if (id.rfind(prefix, 0) != 0) return parts;
    std::stringstream ss(id.substr(prefix.size()));
    std::string p;
    while (std::getline(ss, p, '-')) {
        if (p.empty() || p.size() >= 8 || !std::all_of(p.begin(), p.end(), isDigit)) return {};
        parts.push_back(std::stoll(p));
    }
    return parts;
}

std::string lowerName(const fs::path& p) {
    std::string s = pathToUtf8(p.filename());
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// A version-like file name: digits and dots only, at least one dot ("2.1.355").
bool versionName(const std::string& s) {
    return !s.empty() && s.find('.') != std::string::npos && std::all_of(s.begin(), s.end(), [](char c) { return isDigit(c) || c == '.'; });
}

// atEnd false: an id running into the end of `bytes` may continue in the next chunk, so it is left for that window.
void collect(std::string_view bytes, std::vector<std::string>& out, bool atEnd);

}  // namespace

void collectModelIds(std::string_view bytes, std::vector<std::string>& out) { collect(bytes, out, true); }

namespace {
void collect(std::string_view bytes, std::vector<std::string>& out, bool atEnd) {
    static const char* const kFamilies[] = {"opus", "sonnet", "haiku"};
    std::size_t pos = 0;
    while ((pos = bytes.find("claude-", pos)) != std::string_view::npos) {
        const std::size_t start = pos;
        pos += 7;
        for (const char* fam : kFamilies) {
            const std::string_view f(fam);
            if (bytes.substr(pos, f.size()) != f || pos + f.size() >= bytes.size() || bytes[pos + f.size()] != '-') continue;
            std::size_t end = pos + f.size() + 1;
            while (end < bytes.size() && (isDigit(bytes[end]) || bytes[end] == '-')) ++end;
            if (end == bytes.size() && !atEnd) break;
            std::string id(bytes.substr(start, end - start));
            while (!id.empty() && id.back() == '-') id.pop_back();
            if (id.size() > 7 + f.size() + 1 && isDigit(id.back())) out.push_back(id);
            break;
        }
    }
}
}  // namespace

std::string likelyModel(const std::vector<std::string>& ids, const std::string& family) {
    std::string best;
    std::vector<long long> bestParts;
    for (const auto& id : ids) {
        auto parts = versionParts(id, family);
        if (parts.empty()) continue;
        if (best.empty() || parts > bestParts) {
            best = id;
            bestParts = std::move(parts);
        }
    }
    return best;
}

ModelCatalog scanCliPackage(const fs::path& package, std::uintmax_t cap) {
    ModelCatalog c;
    c.package = package;
    if (package.empty()) return c;
    std::error_code ec;
    if (!fs::is_regular_file(package, ec)) return c;
    const std::uintmax_t size = fs::file_size(package, ec);
    std::ifstream in(package, std::ios::binary);
    if (!in || ec) return c;
    c.filesRead.push_back(package);
    std::vector<std::string> found;
    std::string buf;
    std::string tail;
    while (c.bytesRead < cap && in) {
        const std::size_t want = static_cast<std::size_t>(std::min<std::uintmax_t>(kChunk, cap - c.bytesRead));
        buf.resize(want);
        in.read(buf.data(), static_cast<std::streamsize>(want));
        const std::size_t got = static_cast<std::size_t>(in.gcount());
        if (got == 0) break;
        buf.resize(got);
        c.bytesRead += got;
        const std::string window = tail + buf;
        const bool last = !in || in.peek() == std::char_traits<char>::eof() || c.bytesRead >= cap;
        collect(window, found, last);
        tail = window.size() > kOverlap ? window.substr(window.size() - kOverlap) : window;
    }
    c.readable = c.bytesRead > 0 || size == 0;
    std::sort(found.begin(), found.end());
    found.erase(std::unique(found.begin(), found.end()), found.end());
    c.ids = found;
    c.likelyOpus = likelyModel(c.ids, "opus");
    c.likelySonnet = likelyModel(c.ids, "sonnet");
    c.likelyHaiku = likelyModel(c.ids, "haiku");

    // The version: a versions folder names its files by version; a launcher beside it is a byte copy of one of them (the
    // same size is taken as the match, read by size only); an npm bundle has a package.json beside cli.js.
    const fs::path dir = package.parent_path();
    if (lowerName(dir) == "versions" && versionName(pathToUtf8(package.filename()))) {
        c.version = pathToUtf8(package.filename());
        c.versionSource = "versions_folder";
        return c;
    }
    const fs::path versions = dir.parent_path() / "share" / "claude" / "versions";
    if (fs::is_directory(versions, ec)) {
        std::vector<std::string> same;
        for (const auto& e : fs::directory_iterator(versions, ec)) {
            std::error_code e2;
            if (e.is_regular_file(e2) && versionName(pathToUtf8(e.path().filename())) && fs::file_size(e.path(), e2) == size && !e2)
                same.push_back(pathToUtf8(e.path().filename()));
        }
        if (same.size() == 1) {
            c.version = same.front();
            c.versionSource = "versions_same_size";
            return c;
        }
    }
    if (lowerName(package) == "cli.js") {
        const fs::path manifest = dir / "package.json";
        if (auto t = platform::readLimited(manifest, std::size_t{1} << 20); t.ok()) {
            c.filesRead.push_back(manifest);
            if (auto j = Json::parse(t.value()); j.ok() && j.value().isObject() && j.value()["version"].isString()) {
                c.version = j.value()["version"].asString();
                c.versionSource = "package_json";
            }
        }
    }
    return c;
}

fs::path findCliPackage(const std::string& pathVar) {
#ifdef _WIN32
    const char sep = ';';
#else
    const char sep = ':';
#endif
    std::stringstream ss(pathVar);
    std::string part;
    std::error_code ec;
    while (std::getline(ss, part, sep)) {
        if (part.empty()) continue;
        const fs::path d = pathFromUtf8(part);
        for (const char* name : {"claude.exe", "claude"})
            if (fs::is_regular_file(d / name, ec)) return d / name;
        if (fs::is_regular_file(d / "claude.cmd", ec)) {  // an npm shim: the bundle is the package
            const fs::path bundle = d / "node_modules" / "@anthropic-ai" / "claude-code" / "cli.js";
            return fs::is_regular_file(bundle, ec) ? bundle : d / "claude.cmd";
        }
    }
    return {};
}

Json ModelCatalog::json() const {
    JsonArray idList, files;
    for (const auto& i : ids) idList.push_back(Json(i));
    for (const auto& f : filesRead) files.push_back(Json(pathToUtf8(f)));
    return Json(JsonObject{{"schema", Json(kModelsSchema)},
                           {"package", Json(pathToUtf8(package))},
                           {"readable", Json(readable)},
                           {"version", Json(version)},
                           {"version_source", Json(versionSource)},
                           {"ids", Json(std::move(idList))},
                           {"likely", Json(JsonObject{{"opus", Json(likelyOpus)}, {"sonnet", Json(likelySonnet)}, {"haiku", Json(likelyHaiku)}})},
                           {"bytes_read", Json(static_cast<std::int64_t>(bytesRead))},
                           {"files_read", Json(std::move(files))},
                           {"sent", Json(false)},
                           {"started", Json(false)},
                           {"note", Json("the CLI resolves the alias at send time; each cell records the model that answered")}});
}

std::string ModelCatalog::text() const {
    std::ostringstream o;
    o << "factory models: nothing was sent and no program was started\n";
    if (package.empty()) o << "package none (no claude program found on PATH; give --claude PATH)\n";
    else if (!readable) o << "package " << pathToUtf8(package) << " unreadable\n";
    else o << "package " << pathToUtf8(package) << " (" << bytesRead << " bytes read)\n";
    o << "cli version " << version << " (" << versionSource << ")\n";
    if (!ids.empty()) {
        o << "ids";
        for (const auto& i : ids) o << " " << i;
        o << "\n";
    }
    const std::pair<const char*, const std::string*> fams[] = {{"opus", &likelyOpus}, {"sonnet", &likelySonnet}, {"haiku", &likelyHaiku}};
    for (const auto& [name, id] : fams)
        if (!id->empty()) o << "alias " << name << ": likely " << *id << "\n";
    o << "the CLI resolves the alias at send time; each cell records the model that answered\n";
    return o.str();
}

}  // namespace mg::ai::factory
