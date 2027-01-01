// MG-2238: see include/midigenesis/mgl/input_kind.h.
#include "midigenesis/mgl/input_kind.h"

#include <fstream>
#include <iterator>

#include "midigenesis/core/json.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"

namespace mg::mgl {

namespace {
bool endsWithTxt(std::string_view p) {
    if (p.size() < 4) return false;
    std::string e(p.substr(p.size() - 4));
    for (auto& c : e) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
    return e == ".txt";
}

// The text from its first character that is not blank and not in a comment (// or /* */), after a BOM.
std::string_view firstContent(std::string_view t) {
    std::size_t i = t.rfind("\xEF\xBB\xBF", 0) == 0 ? 3 : 0;
    while ((i = t.find_first_not_of(" \t\r\n", i)) != std::string_view::npos) {
        const bool block = t.substr(i, 2) == "/*";
        if (!block && t.substr(i, 2) != "//") return t.substr(i);
        i = block ? t.find("*/", i + 2) : t.find_first_of("\r\n", i);
        if (i == std::string_view::npos) break;
        i += block ? 2 : 1;
    }
    return {};
}
}  // namespace

InputKind classifyInput(std::string_view bytes, std::string_view path) {
    if (bytes.rfind("MThd", 0) == 0) return InputKind::Midi;
    const std::string_view first = firstContent(bytes);
    if (first.rfind("MGL ", 0) == 0 && first.size() > 4 && first[4] >= '0' && first[4] <= '9') {
        if (parseText(bytes).document) return InputKind::MglText;
    } else if (!first.empty() && first[0] == '{') {
        auto j = Json::parse(bytes.rfind("\xEF\xBB\xBF", 0) == 0 ? bytes.substr(3) : bytes);
        if (j.ok() && j.value().isObject()) {
            auto m = migrateJson(j.value());
            if (m.ok() && fromJson(*m.json).document) return InputKind::MglJson;
        }
    }
    if (endsWithTxt(path)) return InputKind::SongText;
    return InputKind::Unknown;
}

InputKind classifyFile(const std::string& path) {
    std::ifstream in(pathFromUtf8(path), std::ios::binary);
    if (!in) return InputKind::Unknown;
    std::string bytes(4, '\0');  // a MIDI file is known by its first four bytes; nothing more is read
    in.read(bytes.data(), 4);
    bytes.resize(static_cast<std::size_t>(in.gcount()));
    if (bytes == "MThd") return InputKind::Midi;
    std::string rest(8u << 20, '\0');
    in.read(rest.data(), static_cast<std::streamsize>(rest.size()));
    rest.resize(static_cast<std::size_t>(in.gcount()));
    bytes += rest;
    return classifyInput(bytes, path);
}

const char* inputKindName(InputKind k) {
    switch (k) {
        case InputKind::Midi: return "midi";
        case InputKind::SongText: return "song_text";
        case InputKind::MglText: return "mgl_text";
        case InputKind::MglJson: return "mgl_json";
        case InputKind::Unknown: break;
    }
    return "unknown";
}

}  // namespace mg::mgl
