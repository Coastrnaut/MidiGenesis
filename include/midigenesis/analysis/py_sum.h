#pragma once
// Round 7 G4 (MG-920..MG-923): CPython 3.12's built-in sum() over floats, so a C++ port of an experiment script adds
// floats in exactly the same way (equivalence-checklist.md, byte-identical results on dev inputs). CPython 3.12 starts
// from the integer 0 (the first float is added exactly), then uses Neumaier's improved Kahan-Babuska summation for
// float items, and adds the compensation once at the end when it is non-zero and finite. Header-only, Qt-free.
#include <cmath>

namespace mg::analysis {

class PySum {
public:
    void add(double x) {
        if (!started_) {  // int 0 + float: exact
            sum_ = x;
            started_ = true;
            return;
        }
        const double t = sum_ + x;
        if (std::fabs(sum_) >= std::fabs(x)) c_ += (sum_ - t) + x;
        else c_ += (x - t) + sum_;
        sum_ = t;
    }
    double value() const {
        if (!started_) return 0.0;
        return (c_ != 0.0 && std::isfinite(c_)) ? sum_ + c_ : sum_;
    }

private:
    double sum_ = 0.0;
    double c_ = 0.0;
    bool started_ = false;
};

template <class It, class F>
double pySum(It first, It last, F f) {
    PySum s;
    for (; first != last; ++first) s.add(f(*first));
    return s.value();
}

}  // namespace mg::analysis
