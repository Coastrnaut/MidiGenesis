// Python-style values for defect lines of the independent file-format oracles (MG-861, R6-286).
// The production oracle compares values with Python equality (1 == 1.0, list != tuple) and prints them with Python
// repr, so its `MISMATCH <what>: got <repr> want <repr>` lines read exactly like the reference oracle's. Standard C++20.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "../metric_family/json.h"

namespace oracle {

struct Py {
    enum class K { None, Bool, Int, Float, Str, List, Tuple };
    K k = K::None;
    bool b = false;
    std::int64_t i = 0;
    double f = 0.0;
    std::string s;
    std::vector<Py> items;

    static Py none() { return {}; }
    static Py boolean(bool v) { Py p; p.k = K::Bool; p.b = v; return p; }
    static Py integer(std::int64_t v) { Py p; p.k = K::Int; p.i = v; return p; }
    static Py real(double v) { Py p; p.k = K::Float; p.f = v; return p; }
    static Py str(std::string v) { Py p; p.k = K::Str; p.s = std::move(v); return p; }
    static Py list(std::vector<Py> v) { Py p; p.k = K::List; p.items = std::move(v); return p; }
    static Py tuple(std::vector<Py> v) { Py p; p.k = K::Tuple; p.items = std::move(v); return p; }

    bool isNumber() const { return k == K::Bool || k == K::Int || k == K::Float; }
    double num() const { return k == K::Bool ? (b ? 1.0 : 0.0) : k == K::Int ? double(i) : f; }
};

bool pyEq(const Py& a, const Py& b);
std::string pyRepr(const Py& v);
// JSON value to Python value (integer tokens become int, other numbers float, arrays lists, objects unsupported).
Py fromJson(const JValue& v);

}  // namespace oracle
