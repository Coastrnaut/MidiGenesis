// Python-compatible values and output of the independent theory oracle mg_oracle_theory (MG-1049).
// Standard C++20 only; shares no code with the product. The emulated behaviour is written from the CPython 3.12
// documentation and language reference: json.dumps(sort_keys=True, separators=(",", ":"), ensure_ascii=True), float
// repr (shortest round-trip digits, scientific below 1e-4 and from 1e16), round(x, 12) (correctly rounded decimal) and
// the compensated (Neumaier) float sum() of CPython 3.12.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace th {

// A JSON value as the Python reference builds it (int and float are different kinds, as in Python).
class PV {
public:
    enum class Kind { Null, Bool, Int, Float, Str, Arr, Obj };
    Kind kind = Kind::Null;
    bool b = false;
    std::int64_t i = 0;
    double f = 0.0;
    std::string s;
    std::vector<PV> arr;
    std::vector<std::pair<std::string, PV>> obj;  // insertion order; dumps sorts the keys

    PV();
    PV(const PV&);
    PV(PV&&) noexcept;
    PV& operator=(const PV&);
    PV& operator=(PV&&) noexcept;
    ~PV();

    static PV null();
    static PV boolean(bool v);
    static PV integer(std::int64_t v);
    static PV real(double v);
    static PV str(const std::string& v);
    static PV array(std::vector<PV> v = {});
    static PV object();

    // Object access: set replaces an existing key or appends; get returns nullptr when absent.
    PV& set(const std::string& key, PV v);
    const PV* get(const std::string& key) const;
    PV* get(const std::string& key);
};

inline PV::PV() = default;
inline PV::PV(const PV&) = default;
inline PV::PV(PV&&) noexcept = default;
inline PV& PV::operator=(const PV&) = default;
inline PV& PV::operator=(PV&&) noexcept = default;
inline PV::~PV() = default;

// Python repr(float).
std::string floatRepr(double v);
// Python round(v, 12).
double round12(double v);
// CPython 3.12 sum() over floats starting from the int 0 (Neumaier compensation, compensation added when non-zero and
// finite).
double pySum(const std::vector<double>& values);
// json.dumps(v, sort_keys=True, separators=(",", ":")) (ensure_ascii).
std::string dumps(const PV& v);

}  // namespace th
