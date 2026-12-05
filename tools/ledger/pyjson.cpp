// Python json.dumps variants (MG-839, R6-263). See pyjson.h.
#include "pyjson.h"

#include "pyfmt.h"
#include "text.h"

#include <algorithm>
#include <cmath>

namespace mgledger {

namespace {

const char kHex[] = "0123456789abcdef";

void escU(std::string& out, unsigned v) {
    out += "\\u";
    for (int k = 3; k >= 0; --k) out.push_back(kHex[(v >> (4 * k)) & 0xF]);
}

void encodeString(std::string& out, const std::string& s, bool ascii) {
    out.push_back('"');
    std::u32string u = wtf8ToU32(s);
    for (char32_t cp : u) {
        switch (cp) {
        case U'"': out += "\\\""; continue;
        case U'\\': out += "\\\\"; continue;
        case U'\n': out += "\\n"; continue;
        case U'\r': out += "\\r"; continue;
        case U'\t': out += "\\t"; continue;
        case U'\b': out += "\\b"; continue;
        case U'\f': out += "\\f"; continue;
        default: break;
        }
        if (cp < 0x20) {
            escU(out, cp);
        } else if (!ascii) {
            if (cp >= 0xD800 && cp <= 0xDFFF)
                throw PythonError("UnicodeEncodeError: 'utf-8' codec can't encode a surrogate");
            out += u32ToWtf8(std::u32string(1, cp));
        } else if (cp <= 0x7E) {
            out.push_back(static_cast<char>(cp));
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

void dump(std::string& out, const Value& v, const DumpOptions& o, int level) {
    auto newline = [&](int lv) {
        if (o.indent < 0) return;
        out.push_back('\n');
        out.append(static_cast<size_t>(o.indent * lv), ' ');
    };
    switch (v.kind) {
    case Value::Kind::Null: out += "null"; return;
    case Value::Kind::Bool: out += v.b ? "true" : "false"; return;
    case Value::Kind::Int: out += v.text; return;
    case Value::Kind::Float:
        if (std::isnan(v.f)) out += "NaN";
        else if (std::isinf(v.f)) out += v.f > 0 ? "Infinity" : "-Infinity";
        else out += floatRepr(v.f);
        return;
    case Value::Kind::String: encodeString(out, v.text, o.ensureAscii); return;
    case Value::Kind::Array: {
        if (v.arr.empty()) {
            out += "[]";
            return;
        }
        out.push_back('[');
        bool first = true;
        for (const auto& x : v.arr) {
            if (!first) out += o.itemSep;
            first = false;
            newline(level + 1);
            dump(out, x, o, level + 1);
        }
        newline(level);
        out.push_back(']');
        return;
    }
    case Value::Kind::Object: {
        if (v.obj.empty()) {
            out += "{}";
            return;
        }
        std::vector<const Member*> ms;
        for (const auto& m : v.obj) ms.push_back(&m);
        // Python sorts str keys by code point; WTF-8 byte order is the same order
        if (o.sortKeys)
            std::stable_sort(ms.begin(), ms.end(), [](const Member* a, const Member* b) { return a->key < b->key; });
        out.push_back('{');
        bool first = true;
        for (const Member* m : ms) {
            if (!first) out += o.itemSep;
            first = false;
            newline(level + 1);
            encodeString(out, m->key, o.ensureAscii);
            out += o.keySep;
            dump(out, m->value, o, level + 1);
        }
        newline(level);
        out.push_back('}');
        return;
    }
    }
}

}  // namespace

std::string pyDumps(const Value& v, const DumpOptions& o) {
    std::string out;
    dump(out, v, o, 0);
    return out;
}

std::string pyCanon(const Value& v) {
    DumpOptions o;
    o.sortKeys = true;
    o.ensureAscii = false;
    o.itemSep = ",";
    o.keySep = ":";
    return pyDumps(v, o);
}

std::string pyDumpsIndent2Sorted(const Value& v, bool ensureAscii) {
    DumpOptions o;
    o.indent = 2;
    o.sortKeys = true;
    o.ensureAscii = ensureAscii;
    o.itemSep = ",";
    return pyDumps(v, o);
}

}  // namespace mgledger
