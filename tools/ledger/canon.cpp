// See canon.h. Strings are UTF-8 (lone surrogates as 3-byte sequences); with ensure_ascii=False Python escapes only
// quote, backslash, newline, CR, tab, BS, FF and the other control characters below U+0020 (as a 6-character
// u-escape); everything else is written as is. Keys sort by code point, which equals UTF-8 byte order.
#include "canon.h"

#include <algorithm>
#include <cmath>

namespace mgledger {

namespace {

const char kHex[] = "0123456789abcdef";

void escU(std::string& out, unsigned v) {
    out += "\\u";
    out.push_back(kHex[(v >> 12) & 0xF]);
    out.push_back(kHex[(v >> 8) & 0xF]);
    out.push_back(kHex[(v >> 4) & 0xF]);
    out.push_back(kHex[v & 0xF]);
}

unsigned nextCp(const std::string& s, size_t& i) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) {
        ++i;
        return c;
    }
    int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : 1;
    unsigned cp = c & (n == 3 ? 0x07u : n == 2 ? 0x0Fu : 0x1Fu);
    ++i;
    for (int k = 0; k < n && i < s.size(); ++k, ++i) cp = (cp << 6) | (static_cast<unsigned char>(s[i]) & 0x3Fu);
    return cp;
}

void str(std::string& out, const std::string& s, bool ensureAscii) {
    out.push_back('"');
    size_t i = 0;
    while (i < s.size()) {
        size_t start = i;
        unsigned cp = nextCp(s, i);
        switch (cp) {
        case '"': out += "\\\""; continue;
        case '\\': out += "\\\\"; continue;
        case '\n': out += "\\n"; continue;
        case '\r': out += "\\r"; continue;
        case '\t': out += "\\t"; continue;
        case '\b': out += "\\b"; continue;
        case '\f': out += "\\f"; continue;
        default: break;
        }
        if (cp < 0x20) {
            escU(out, cp);
        } else if (!ensureAscii || cp <= 0x7E) {
            out.append(s, start, i - start);
        } else if (cp >= 0x10000) {
            unsigned v = cp - 0x10000;
            escU(out, 0xD800 | (v >> 10));
            escU(out, 0xDC00 | (v & 0x3FF));
        } else {
            escU(out, cp);
        }
    }
    out.push_back('"');
}

void dump(std::string& out, const Value& v, bool sortKeys, bool ensureAscii) {
    switch (v.kind) {
    case Value::Kind::Null: out += "null"; return;
    case Value::Kind::Bool: out += v.b ? "true" : "false"; return;
    case Value::Kind::Int: out += v.text; return;
    case Value::Kind::Float:
        if (std::isnan(v.f)) out += "NaN";
        else if (std::isinf(v.f)) out += v.f > 0 ? "Infinity" : "-Infinity";
        else out += floatRepr(v.f);
        return;
    case Value::Kind::String: str(out, v.text, ensureAscii); return;
    case Value::Kind::Array: {
        out.push_back('[');
        for (size_t i = 0; i < v.arr.size(); ++i) {
            if (i) out.push_back(',');
            dump(out, v.arr[i], sortKeys, ensureAscii);
        }
        out.push_back(']');
        return;
    }
    case Value::Kind::Object: {
        std::vector<const Member*> ms;
        for (const auto& m : v.obj) ms.push_back(&m);
        if (sortKeys)
            std::stable_sort(ms.begin(), ms.end(), [](const Member* a, const Member* b) { return a->key < b->key; });
        out.push_back('{');
        for (size_t i = 0; i < ms.size(); ++i) {
            if (i) out.push_back(',');
            str(out, ms[i]->key, ensureAscii);
            out.push_back(':');
            dump(out, ms[i]->value, sortKeys, ensureAscii);
        }
        out.push_back('}');
        return;
    }
    }
}

}  // namespace

std::string dumpCompact(const Value& v, bool sortKeys, bool ensureAscii) {
    std::string out;
    dump(out, v, sortKeys, ensureAscii);
    return out;
}

}  // namespace mgledger
