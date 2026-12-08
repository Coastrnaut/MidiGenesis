// Python value semantics over mg::Json for the MG-915 runner ports (run_experiment.py): repr() and str() of any loaded
// JSON value, ==/!= with Python's bool-is-int rule, ordering (TypeError reported as "not comparable"), truthiness and
// the `in` operator. Objects are walked in key order (mg::Json maps; research D3 of MG-914).
#pragma once
#include "midigenesis/core/json.h"
#include <optional>
#include <string>

namespace mgevidence::py {

std::string repr(const mg::Json& v);  // repr(): 'text', 1, 0.5, None, True, [..], {'k': v}
std::string str(const mg::Json& v);   // str(): strings as is, everything else as repr
bool eq(const mg::Json& a, const mg::Json& b);
std::optional<bool> less(const mg::Json& a, const mg::Json& b);  // nullopt: Python raises TypeError
std::optional<bool> contains(const mg::Json& container, const mg::Json& item);  // `item in container`
bool truthy(const mg::Json& v);
bool isNumber(const mg::Json& v);  // run_experiment.is_number: int or finite float, not bool

}  // namespace mgevidence::py
