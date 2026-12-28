// MG-1970: see include/midigenesis/mgl/name_rules.h.
#include "midigenesis/mgl/name_rules.h"

#include <cstdio>
#include <map>
#include <utility>

#include "midigenesis/mgl/lexer.h"

namespace mg::mgl {

namespace {

struct Range {
    char32_t from, to;
};

constexpr Range kInvisible[] = {
    {0x0000, 0x0008}, {0x000B, 0x001F}, {0x007F, 0x009F}, {0x00AD, 0x00AD}, {0x034F, 0x034F}, {0x061C, 0x061C},
    {0x115F, 0x115F}, {0x1160, 0x1160}, {0x17B4, 0x17B4}, {0x17B5, 0x17B5}, {0x180E, 0x180E}, {0x200B, 0x200F},
    {0x202A, 0x202E}, {0x2060, 0x2064}, {0x2066, 0x206F}, {0x3164, 0x3164}, {0xFE00, 0xFE0F}, {0xFEFF, 0xFEFF},
    {0xFFA0, 0xFFA0}, {0xE0000, 0xE007F},
};

const std::map<char32_t, const char*>& singleNames() {
    static const std::map<char32_t, const char*> names = {
        {0x00AD, "SOFT HYPHEN"},
        {0x034F, "COMBINING GRAPHEME JOINER"},
        {0x061C, "ARABIC LETTER MARK"},
        {0x115F, "HANGUL CHOSEONG FILLER"},
        {0x1160, "HANGUL JUNGSEONG FILLER"},
        {0x17B4, "KHMER VOWEL INHERENT AQ"},
        {0x17B5, "KHMER VOWEL INHERENT AA"},
        {0x180E, "MONGOLIAN VOWEL SEPARATOR"},
        {0x200B, "ZERO WIDTH SPACE"},
        {0x200C, "ZERO WIDTH NON-JOINER"},
        {0x200D, "ZERO WIDTH JOINER"},
        {0x200E, "LEFT-TO-RIGHT MARK"},
        {0x200F, "RIGHT-TO-LEFT MARK"},
        {0x202A, "LEFT-TO-RIGHT EMBEDDING"},
        {0x202B, "RIGHT-TO-LEFT EMBEDDING"},
        {0x202C, "POP DIRECTIONAL FORMATTING"},
        {0x202D, "LEFT-TO-RIGHT OVERRIDE"},
        {0x202E, "RIGHT-TO-LEFT OVERRIDE"},
        {0x2060, "WORD JOINER"},
        {0x2061, "FUNCTION APPLICATION"},
        {0x2062, "INVISIBLE TIMES"},
        {0x2063, "INVISIBLE SEPARATOR"},
        {0x2064, "INVISIBLE PLUS"},
        {0x2066, "LEFT-TO-RIGHT ISOLATE"},
        {0x2067, "RIGHT-TO-LEFT ISOLATE"},
        {0x2068, "FIRST STRONG ISOLATE"},
        {0x2069, "POP DIRECTIONAL ISOLATE"},
        {0x206A, "INHIBIT SYMMETRIC SWAPPING"},
        {0x206B, "ACTIVATE SYMMETRIC SWAPPING"},
        {0x206C, "INHIBIT ARABIC FORM SHAPING"},
        {0x206D, "ACTIVATE ARABIC FORM SHAPING"},
        {0x206E, "NATIONAL DIGIT SHAPES"},
        {0x206F, "NOMINAL DIGIT SHAPES"},
        {0x3164, "HANGUL FILLER"},
        {0xFEFF, "ZERO WIDTH NO-BREAK SPACE"},
        {0xFFA0, "HALFWIDTH HANGUL FILLER"},
        {0xE0001, "LANGUAGE TAG"},
        {0xE007F, "CANCEL TAG"},
    };
    return names;
}

// UTF-8 decode; an invalid byte is skipped (left to the existing rules) and still counts as one column.
std::vector<char32_t> decode(const std::string& s) {
    std::vector<char32_t> out;
    std::size_t i = 0;
    while (i < s.size()) {
        const auto b = static_cast<unsigned char>(s[i]);
        int extra = b < 0x80 ? 0 : (b >> 5) == 0x6 ? 1 : (b >> 4) == 0xE ? 2 : (b >> 3) == 0x1E ? 3 : -1;
        if (extra < 0 || (extra > 0 && i + static_cast<std::size_t>(extra) >= s.size())) {
            out.push_back(0xFFFD);
            ++i;
            continue;
        }
        char32_t c = extra == 0 ? b : b & (0x3F >> extra);
        bool ok = true;
        for (int k = 1; k <= extra; ++k) {
            const auto n = static_cast<unsigned char>(s[i + k]);
            if ((n & 0xC0) != 0x80) ok = false;
            c = (c << 6) | (n & 0x3F);
        }
        if (!ok) {
            out.push_back(0xFFFD);
            ++i;
            continue;
        }
        out.push_back(c);
        i += static_cast<std::size_t>(extra) + 1;
    }
    return out;
}

bool reserved(const std::string& name) {
    if (name.rfind("id:", 0) == 0) return true;
    for (const auto& k : keywords())
        if (k == name) return true;  // exact upper case: "rhythm" is a free name
    return false;
}

template <class Stmt>
bool parentHas(const std::vector<Stmt>& list, const std::string& name) {
    for (const auto& s : list)
        if (s.name == name) return true;
    return false;
}

template <class Stmt>
void walk(const std::vector<Stmt>& list, const std::vector<Stmt>* parentList, const char* kind, const char* member,
          std::vector<NameFinding>& out) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        const std::string& name = list[i].name;
        if (!reserved(name) || (parentList && parentHas(*parentList, name))) continue;
        NameFinding f;
        f.code = kNameReservedCode;
        f.kind = kind;
        f.name = sanitizeText(name, 64);
        f.location = list[i].loc;
        f.path = std::string("/") + member + "/" + std::to_string(i);
        f.message = std::string(kind) + " name " + f.name + " is a reserved MGL word" +
                    (name.rfind("id:", 0) == 0 ? std::string(" (a name starting with id: names an entry by id)") : std::string());
        out.push_back(std::move(f));
    }
}

}  // namespace

const char* invisibleCodePoints() {
    return "U+0000..U+0008, U+000B..U+001F, U+007F..U+009F, U+00AD, U+034F, U+061C, U+115F, U+1160, U+17B4, U+17B5, U+180E, "
           "U+200B..U+200F, U+202A..U+202E, U+2060..U+2064, U+2066..U+206F, U+3164, U+FE00..U+FE0F, U+FEFF, U+FFA0, "
           "U+E0000..U+E007F";
}

bool isInvisibleCodePoint(char32_t c) {
    for (const auto& r : kInvisible)
        if (c >= r.from && c <= r.to) return true;
    return false;
}

std::string codePointText(char32_t c) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "U+%04X", static_cast<unsigned>(c));
    return buf;
}

std::string codePointName(char32_t c) {
    if (!isInvisibleCodePoint(c)) return "";
    if (auto it = singleNames().find(c); it != singleNames().end()) return it->second;
    if (c <= 0x9F) return "CONTROL";
    if (c >= 0xFE00 && c <= 0xFE0F) return "VARIATION SELECTOR-" + std::to_string(c - 0xFE00 + 1);
    if (c >= 0xE0020 && c <= 0xE007E) return std::string("TAG ") + static_cast<char>(c - 0xE0000);
    return "TAG";
}

std::vector<NameFinding> nameFindings(const Document& doc, const Document* parent) {
    std::vector<NameFinding> out;
    if (doc.title && !(parent && parent->title == doc.title)) {
        const auto cps = decode(*doc.title);
        std::vector<NameCodePoint> found;
        for (std::size_t i = 0; i < cps.size(); ++i) {
            if (!isInvisibleCodePoint(cps[i])) continue;
            bool known = false;
            for (auto& f : found)
                if (f.value == cps[i]) {
                    ++f.count;
                    known = true;
                }
            if (!known) found.push_back({cps[i], codePointName(cps[i]), static_cast<int>(i) + 1, 1});
        }
        for (const auto& cp : found) {
            NameFinding f;
            f.code = kNameInvisibleCode;
            f.kind = "title";
            f.name = sanitizeText(*doc.title, 64);
            f.codePoints = {cp};
            f.location = doc.titleLoc;
            f.path = "/title";
            f.message = "title has " + codePointText(cp.value) + " " + cp.name + " at column " + std::to_string(cp.firstColumn) +
                        (cp.count > 1 ? " (" + std::to_string(cp.count) + " times)" : std::string());
            out.push_back(std::move(f));
        }
    }
    walk(doc.tracks, parent ? &parent->tracks : nullptr, "track", "tracks", out);
    walk(doc.sections, parent ? &parent->sections : nullptr, "section", "sections", out);
    walk(doc.themes, parent ? &parent->themes : nullptr, "theme", "themes", out);
    walk(doc.phrases, parent ? &parent->phrases : nullptr, "phrase", "phrases", out);
    walk(doc.harmonies, parent ? &parent->harmonies : nullptr, "harmony", "harmonies", out);
    return out;
}

std::vector<Diagnostic> nameDiagnostics(const std::vector<NameFinding>& findings) {
    std::vector<Diagnostic> out;
    for (const auto& f : findings) {
        // Filled in place, not copied in: GCC 15 (-Werror=maybe-uninitialized) misreads a local Diagnostic here.
        Diagnostic& d = out.emplace_back();
        d.severity = Severity::Warning;
        d.code = f.code;
        d.message = f.message;
        d.path = f.path;
        d.location = f.location;
        d.hint = f.code == kNameInvisibleCode ? "delete the invisible character; a workspace commit refuses it"
                                              : "rename the " + f.kind + "; a workspace commit refuses a reserved name";
    }
    return out;
}

}  // namespace mg::mgl
