// Python value semantics (MG-837, R6-261). See pyfmt.h.
#include "pyfmt.h"

#include "text.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>

namespace mgledger {

namespace {

const char kHex[] = "0123456789abcdef";

std::string hexN(unsigned long v, int n) {
    std::string s;
    for (int k = n - 1; k >= 0; --k) s.push_back(kHex[(v >> (4 * k)) & 0xF]);
    return s;
}

// exact decimal text of an integral double
std::string integralText(double d) {
    char buf[400];
    auto r = std::to_chars(buf, buf + sizeof buf, d, std::chars_format::fixed, 0);
    std::string s(buf, r.ptr);
    if (s == "-0") s = "0";
    return s;
}

bool isIntegral(double d) {
    return std::isfinite(d) && std::floor(d) == d;
}

int nanCounter = 0;

}  // namespace

std::string pyReprString(const std::string& s) {
    std::u32string u = wtf8ToU32(s);
    bool hasSingle = u.find(U'\'') != std::u32string::npos;
    bool hasDouble = u.find(U'"') != std::u32string::npos;
    char32_t q = (hasSingle && !hasDouble) ? U'"' : U'\'';
    std::u32string out;
    out.push_back(q);
    for (char32_t c : u) {
        if (c == q || c == U'\\') {
            out.push_back(U'\\');
            out.push_back(c);
        } else if (c == U'\t') {
            out += U"\\t";
        } else if (c == U'\n') {
            out += U"\\n";
        } else if (c == U'\r') {
            out += U"\\r";
        } else if (c < 0x20 || c == 0x7F) {
            std::string h = "\\x" + hexN(c, 2);
            out.append(h.begin(), h.end());
        } else if (c < 0x7F || isPyPrintable(c)) {
            out.push_back(c);
        } else {
            std::string h = c <= 0xFF ? "\\x" + hexN(c, 2) : c <= 0xFFFF ? "\\u" + hexN(c, 4) : "\\U" + hexN(c, 8);
            out.append(h.begin(), h.end());
        }
    }
    out.push_back(q);
    return u32ToWtf8(out);
}

std::string pyRepr(const Value& v) {
    if (v.kind == Value::Kind::String) return pyReprString(v.text);
    return pyStr(v);
}

std::string pyStr(const Value& v) {
    switch (v.kind) {
    case Value::Kind::Null: return "None";
    case Value::Kind::Bool: return v.b ? "True" : "False";
    case Value::Kind::Int: return v.text;
    case Value::Kind::Float: return floatRepr(v.f);
    case Value::Kind::String: return v.text;
    case Value::Kind::Array: {
        std::string s = "[";
        for (size_t i = 0; i < v.arr.size(); ++i) {
            if (i) s += ", ";
            s += pyRepr(v.arr[i]);
        }
        return s + "]";
    }
    case Value::Kind::Object: {
        std::string s = "{";
        for (size_t i = 0; i < v.obj.size(); ++i) {
            if (i) s += ", ";
            s += pyReprString(v.obj[i].key) + ": " + pyRepr(v.obj[i].value);
        }
        return s + "}";
    }
    }
    return {};
}

bool pyEq(const Value& a, const Value& b) {
    if (a.isNumber() && b.isNumber()) {
        auto asInt = [](const Value& x) -> std::string {
            return x.kind == Value::Kind::Bool ? (x.b ? "1" : "0") : x.text;
        };
        bool af = a.kind == Value::Kind::Float, bf = b.kind == Value::Kind::Float;
        if (!af && !bf) return asInt(a) == asInt(b);
        if (af && bf) return a.f == b.f;
        const Value& fl = af ? a : b;
        const Value& in = af ? b : a;
        if (!isIntegral(fl.f)) return false;
        return integralText(fl.f) == asInt(in);
    }
    if (a.kind != b.kind) return false;
    switch (a.kind) {
    case Value::Kind::Null: return true;
    case Value::Kind::String: return a.text == b.text;
    case Value::Kind::Array:
        if (a.arr.size() != b.arr.size()) return false;
        for (size_t i = 0; i < a.arr.size(); ++i)
            if (!pyEq(a.arr[i], b.arr[i])) return false;
        return true;
    case Value::Kind::Object:
        if (a.obj.size() != b.obj.size()) return false;
        for (const auto& m : a.obj) {
            const Value* o = b.find(m.key);
            if (!o || !pyEq(m.value, *o)) return false;
        }
        return true;
    default: return false;
    }
}

bool pyTruthy(const Value& v) {
    switch (v.kind) {
    case Value::Kind::Null: return false;
    case Value::Kind::Bool: return v.b;
    case Value::Kind::Int: return v.text != "0";
    case Value::Kind::Float: return v.f != 0.0;
    case Value::Kind::String: return !v.text.empty();
    case Value::Kind::Array: return !v.arr.empty();
    case Value::Kind::Object: return !v.obj.empty();
    }
    return false;
}

long long pyIntOfString(const std::string& s) {
    std::u32string u = pyStrip(wtf8ToU32(s));
    size_t i = 0;
    bool neg = false;
    if (i < u.size() && (u[i] == U'+' || u[i] == U'-')) {
        neg = u[i] == U'-';
        ++i;
    }
    if (i >= u.size()) throw PythonError("ValueError: invalid literal for int()");
    long long v = 0;
    bool lastDigit = false;
    bool any = false;
    for (; i < u.size(); ++i) {
        char32_t c = u[i];
        if (c == U'_' && lastDigit && i + 1 < u.size() && isPyDigit(u[i + 1])) {
            lastDigit = false;
            continue;
        }
        if (!isPyDigit(c)) throw PythonError("ValueError: invalid literal for int()");
        any = true;
        lastDigit = true;
        if (v < std::numeric_limits<long long>::max() / 20) v = v * 10 + static_cast<long long>(c - U'0');
    }
    if (!any) throw PythonError("ValueError: invalid literal for int()");
    return neg ? -v : v;
}

std::string pySliceFrom(const std::string& s, size_t start) {
    std::u32string u = wtf8ToU32(s);
    if (start >= u.size()) return {};
    return u32ToWtf8(std::u32string_view(u).substr(start));
}

std::string pySliceTo(const std::string& s, size_t end) {
    std::u32string u = wtf8ToU32(s);
    if (end >= u.size()) return s;
    return u32ToWtf8(std::u32string_view(u).substr(0, end));
}

std::vector<Value> pyIter(const Value& v) {
    switch (v.kind) {
    case Value::Kind::Array: return v.arr;
    case Value::Kind::Object: {
        std::vector<Value> out;
        for (const auto& m : v.obj) out.push_back(Value::str(m.key));
        return out;
    }
    case Value::Kind::String: {
        std::vector<Value> out;
        for (char32_t c : wtf8ToU32(v.text)) out.push_back(Value::str(u32ToWtf8(std::u32string(1, c))));
        return out;
    }
    default: throw PythonError("TypeError: object is not iterable");
    }
}

std::string pyHashKey(const Value& v) {
    switch (v.kind) {
    case Value::Kind::Null: return "N";
    case Value::Kind::Bool: return v.b ? "I1" : "I0";
    case Value::Kind::Int: return "I" + v.text;
    case Value::Kind::Float:
        if (std::isnan(v.f)) return "NaN#" + std::to_string(++nanCounter);
        if (isIntegral(v.f)) return "I" + integralText(v.f);
        return "F" + floatRepr(v.f);
    case Value::Kind::String: return "S" + v.text;
    default: throw PythonError("TypeError: unhashable type");
    }
}

std::vector<Value> pySorted(const std::vector<Value>& items) {
    std::vector<Value> out = items;
    if (out.size() <= 1) return out;
    bool allStr = std::all_of(out.begin(), out.end(), [](const Value& x) { return x.isString(); });
    bool allNum = std::all_of(out.begin(), out.end(), [](const Value& x) { return x.isNumber(); });
    if (allStr) {
        std::stable_sort(out.begin(), out.end(), [](const Value& a, const Value& b) { return a.text < b.text; });
        return out;
    }
    if (allNum) {
        auto num = [](const Value& x) -> long double {
            if (x.kind == Value::Kind::Bool) return x.b ? 1.0L : 0.0L;
            if (x.kind == Value::Kind::Float) return static_cast<long double>(x.f);
            return std::strtold(x.text.c_str(), nullptr);
        };
        std::stable_sort(out.begin(), out.end(), [&](const Value& a, const Value& b) { return num(a) < num(b); });
        return out;
    }
    throw PythonError("TypeError: '<' not supported between instances");
}

const Value* pyGet(const Value& v, std::string_view key) {
    if (!v.isObject()) throw PythonError("AttributeError: object has no attribute 'get'");
    return v.find(key);
}

const Value& pyItem(const Value& v, std::string_view key) {
    if (!v.isObject()) throw PythonError("TypeError: object is not subscriptable by str");
    const Value* p = v.find(key);
    if (!p) throw PythonError("KeyError: '" + std::string(key) + "'");
    return *p;
}

const std::string& pyRequireStr(const Value& v, const char* what) {
    if (!v.isString()) throw PythonError(std::string("TypeError: expected str for ") + what);
    return v.text;
}

}  // namespace mgledger
