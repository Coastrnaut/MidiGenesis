// Python number formatting helpers for the independent statistics oracles (MG-863, R6-287). Standard C++20 only.
#pragma once

#include <optional>
#include <string>

namespace oracle {

std::string pyRepr(double x);                       // repr(float): shortest round trip, Python's notation rules
std::string pyReprOpt(const std::optional<double>& x);  // "None" when empty
double pyRound(double x, int digits);               // round(x, digits) (correctly rounded decimal)
std::string fixed(double x, int digits);            // "%.<digits>f"
std::string padRight(const std::string& s, std::size_t width);  // f"{s:<width>s}"
double fsum(const double* v, std::size_t n);        // math.fsum (exactly rounded sum)

}  // namespace oracle
