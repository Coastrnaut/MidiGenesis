// MG-984/MG-985 (the platform plan L1): portable-source scan of mg_core for the Linux build (GCC with libstdc++, Clang with
// libstdc++ or libc++). A review aid, not a compiler: it finds constructs that would stop a Linux build, and passing it
// does not prove that a Linux build succeeds (the Linux build is first run by the Linux CI job MG-993).
//
// Rules (comments and string, character and raw-string literals are never scanned):
//   win-header      #include of a Windows-only header (windows.h, io.h, direct.h, Winsock, ...)
//   msvc-construct  __declspec, __forceinline, __int64, __assume, __debugbreak, #pragma warning, #pragma comment
//   ms-crt          Microsoft-only CRT names (secure _s functions, _stricmp, _wfopen, _popen, _countof, ...)
//   platform-macro  _WIN32, _WIN64, _MSC_*, _M_*, __MINGW* outside the part's allowlist (a stale allowlist entry, whose
//                   file no longer uses one, is itself a finding)
//   std-header      a standard-library name on the checked list used without its header in the file's include
//                   closure (the file plus the repository headers it includes, transitively; angle-bracket includes are
//                   standard headers and are not expanded; a quoted include that does not resolve is ignored).
//                   MSVC's library includes many headers from others; libstdc++ and libc++ do not guarantee that.
//   unspecified-order  (MG-2769, its own mode) an ordering function or container whose result order the standard leaves
//                   open for equal elements or keys, not listed with a reason in tests/core_standalone/order_sites.tsv
//                   std::size_t, std::initializer_list and std::begin/end/size/data are not checked (the standard
//                   makes them available through the container and C-library headers).
// Header-only, Qt-free, standard C++20; used by r7_linux_build_check.cpp.
#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace mg::r7portable {

namespace fs = std::filesystem;

struct Finding {
    std::string file;  // repository-relative, '/' separators
    int line = 0;
    std::string rule;
    std::string detail;
    bool operator<(const Finding& o) const {
        return std::tie(file, line, rule, detail) < std::tie(o.file, o.line, o.rule, o.detail);
    }
};

// Replaces comments and string, character and raw-string literals by spaces, keeping every newline and the length of
// every line, so line numbers and columns stay valid.
inline std::string stripCode(const std::string& src) {
    std::string out = src;
    const std::size_t n = src.size();
    auto blank = [&](std::size_t from, std::size_t to) {
        for (std::size_t k = from; k < to && k < n; ++k)
            if (out[k] != '\n') out[k] = ' ';
    };
    std::size_t i = 0;
    while (i < n) {
        const char c = src[i];
        if (c == '/' && i + 1 < n && src[i + 1] == '/') {
            std::size_t e = src.find('\n', i);
            if (e == std::string::npos) e = n;
            blank(i, e);
            i = e;
        } else if (c == '/' && i + 1 < n && src[i + 1] == '*') {
            std::size_t e = src.find("*/", i + 2);
            e = e == std::string::npos ? n : e + 2;
            blank(i, e);
            i = e;
        } else if (c == 'R' && i + 1 < n && src[i + 1] == '"' &&
                   (i == 0 || !(std::isalnum(static_cast<unsigned char>(src[i - 1])) || src[i - 1] == '_') ||
                    (i >= 1 && (src[i - 1] == 'u' || src[i - 1] == 'U' || src[i - 1] == 'L' || src[i - 1] == '8')))) {
            const std::size_t open = src.find('(', i + 2);
            if (open == std::string::npos) { ++i; continue; }
            const std::string delim = ")" + src.substr(i + 2, open - (i + 2)) + "\"";
            std::size_t e = src.find(delim, open + 1);
            e = e == std::string::npos ? n : e + delim.size();
            blank(i + 1, e);
            i = e;
        } else if (c == '"' || c == '\'') {
            // A quote between two alphanumerics is a digit separator (1'000), not a literal.
            if (c == '\'' && i > 0 && i + 1 < n && std::isxdigit(static_cast<unsigned char>(src[i - 1])) &&
                std::isxdigit(static_cast<unsigned char>(src[i + 1]))) {
                ++i;
                continue;
            }
            std::size_t e = i + 1;
            while (e < n && src[e] != c && src[e] != '\n') e += src[e] == '\\' ? 2 : 1;
            e = std::min(n, e + 1);
            blank(i + 1, e - 1);
            i = e;
        } else {
            ++i;
        }
    }
    return out;
}

inline std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start <= s.size()) {
        std::size_t e = s.find('\n', start);
        if (e == std::string::npos) e = s.size();
        std::string l = s.substr(start, e - start);
        if (!l.empty() && l.back() == '\r') l.pop_back();
        lines.push_back(std::move(l));
        if (e == s.size()) break;
        start = e + 1;
    }
    return lines;
}

struct Include {
    int line = 0;
    std::string target;
    bool angle = false;
};

// #include directives of a source: the directive is found in the stripped text (so a commented-out include does not
// count) and the target read from the original line at the same position.
inline std::vector<Include> includesOf(const std::string& original, const std::string& stripped) {
    std::vector<Include> res;
    const auto ol = splitLines(original);
    const auto sl = splitLines(stripped);
    for (std::size_t k = 0; k < sl.size() && k < ol.size(); ++k) {
        const std::string& s = sl[k];
        std::size_t p = s.find_first_not_of(" \t");
        if (p == std::string::npos || s[p] != '#') continue;
        p = s.find_first_not_of(" \t", p + 1);
        if (p == std::string::npos || s.compare(p, 7, "include") != 0) continue;
        const std::string& o = ol[k];
        std::size_t q = o.find_first_of("<\"", p + 7);
        if (q == std::string::npos) continue;
        const char close = o[q] == '<' ? '>' : '"';
        const std::size_t e = o.find(close, q + 1);
        if (e == std::string::npos) continue;
        res.push_back({int(k + 1), o.substr(q + 1, e - q - 1), o[q] == '<'});
    }
    return res;
}

struct Token {
    int line = 0;
    std::string name;     // identifier
    bool stdName = false; // the identifier followed std::
};

inline std::vector<Token> tokensOf(const std::string& stripped) {
    std::vector<Token> res;
    int line = 1;
    const std::size_t n = stripped.size();
    std::size_t i = 0;
    auto isId0 = [](char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; };
    auto isId = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
    while (i < n) {
        const char c = stripped[i];
        if (c == '\n') { ++line; ++i; continue; }
        if (std::isdigit(static_cast<unsigned char>(c))) {  // numbers (and their suffixes) are not identifiers
            while (i < n && (isId(stripped[i]) || stripped[i] == '.' || stripped[i] == '\'')) ++i;
            continue;
        }
        if (!isId0(c)) { ++i; continue; }
        std::size_t e = i;
        while (e < n && isId(stripped[e])) ++e;
        std::string id = stripped.substr(i, e - i);
        // std::<name>: the name is the first identifier after "std" and "::" (std::chrono::x gives chrono).
        bool qualifiedByStd = false;
        if (id == "std") {
            std::size_t k = e;
            while (k < n && (stripped[k] == ' ' || stripped[k] == '\t')) ++k;
            if (k + 1 < n && stripped[k] == ':' && stripped[k + 1] == ':') {
                k += 2;
                while (k < n && (stripped[k] == ' ' || stripped[k] == '\t')) ++k;
                std::size_t e2 = k;
                while (e2 < n && isId(stripped[e2])) ++e2;
                if (e2 > k) {
                    res.push_back({line, stripped.substr(k, e2 - k), true});
                    i = e2;
                    qualifiedByStd = true;
                }
            }
        }
        if (qualifiedByStd) continue;
        // Members and other qualified names (a.x, p->x, ns::x) are not free identifiers.
        std::size_t b = i;
        while (b > 0 && (stripped[b - 1] == ' ' || stripped[b - 1] == '\t')) --b;
        const bool member = b > 0 && (stripped[b - 1] == '.' || (b > 1 && stripped[b - 1] == '>' && stripped[b - 2] == '-') ||
                                      (b > 1 && stripped[b - 1] == ':' && stripped[b - 2] == ':'));
        if (!member) res.push_back({line, id, false});
        i = e;
    }
    return res;
}

// ---------------------------------------------------------------------------------------------------------------
// rule tables

inline const std::set<std::string>& windowsHeaders() {
    static const std::set<std::string> s = {"windows.h", "winbase.h", "windef.h", "winnt.h", "winuser.h", "io.h",
                                            "direct.h", "conio.h", "tchar.h", "intrin.h", "process.h", "share.h",
                                            "winsock.h", "winsock2.h", "ws2tcpip.h", "mswsock.h", "shlobj.h",
                                            "shellapi.h", "shlwapi.h", "objbase.h", "combaseapi.h", "wincrypt.h",
                                            "dpapi.h", "crtdbg.h", "sys/utime.h", "versionhelpers.h"};
    return s;
}

inline const std::set<std::string>& msvcConstructs() {
    static const std::set<std::string> s = {"__declspec", "__forceinline", "__int64", "__int32", "__int16", "__int8",
                                            "__assume", "__debugbreak", "__cdecl", "__stdcall", "__fastcall"};
    return s;
}

inline bool isMsCrt(const std::string& id) {
    static const std::set<std::string> s = {
        "sprintf_s", "snprintf_s", "vsprintf_s", "strcpy_s", "strncpy_s", "strcat_s", "strncat_s", "fopen_s", "freopen_s",
        "localtime_s", "gmtime_s", "ctime_s", "asctime_s", "sscanf_s", "fscanf_s", "scanf_s", "memcpy_s", "memmove_s",
        "strtok_s", "getenv_s", "_dupenv_s", "wcscpy_s", "_stricmp", "_strnicmp", "_wcsicmp", "_wfopen", "_popen", "_pclose",
        "_fileno", "_isatty", "_access", "_mkdir", "_rmdir", "_getcwd", "_chdir", "_snprintf", "_vsnprintf", "_itoa",
        "_ltoa", "_ultoa", "_atoi64", "_strtoi64", "_strtoui64", "_countof", "_mkgmtime", "_tzset", "_getpid", "_unlink",
        "_strdup", "_fseeki64", "_ftelli64", "_stat64", "_wstat", "_setmode", "_O_BINARY", "_MAX_PATH"};
    return s.count(id) > 0 || id.rfind("_byteswap_", 0) == 0 || id.rfind("_BitScan", 0) == 0 ||
           id.rfind("_InterlockedCompare", 0) == 0;
}

inline bool isPlatformMacro(const std::string& id) {
    return id == "_WIN32" || id == "_WIN64" || id.rfind("_MSC_", 0) == 0 || id.rfind("_M_", 0) == 0 ||
           id.rfind("__MINGW", 0) == 0;
}

// Standard name -> headers any one of which provides it (the first one is the header to include).
inline const std::map<std::string, std::vector<std::string>>& stdNameHeaders() {
    static const std::map<std::string, std::vector<std::string>> m = [] {
        std::map<std::string, std::vector<std::string>> r;
        auto add = [&r](std::vector<std::string> headers, std::initializer_list<const char*> names) {
            for (const char* nm : names) r[nm] = headers;
        };
        add({"cstdint", "stdint.h", "cinttypes", "inttypes.h"},
            {"uint8_t", "uint16_t", "uint32_t", "uint64_t", "int8_t", "int16_t", "int32_t", "int64_t", "uintptr_t",
             "intptr_t", "intmax_t", "uintmax_t", "uint_least32_t", "uint_fast32_t"});
        add({"cstring", "string.h"}, {"memcpy", "memcmp", "memset", "memmove", "memchr", "strlen", "strcmp", "strncmp",
                                      "strchr", "strrchr", "strstr", "strerror"});
        add({"algorithm"}, {"sort", "stable_sort", "find", "find_if", "find_if_not", "count", "count_if", "any_of",
                            "all_of", "none_of", "remove_if", "remove_copy_if", "unique", "reverse", "lower_bound",
                            "upper_bound", "binary_search", "min_element", "max_element", "minmax_element", "clamp",
                            "transform", "for_each", "partial_sort", "nth_element", "rotate", "shuffle", "equal_range",
                            "set_difference", "set_intersection", "set_union", "set_symmetric_difference", "includes",
                            "mismatch", "search", "replace", "replace_if", "copy_if", "copy_n", "is_sorted",
                            "is_permutation", "next_permutation", "prev_permutation", "merge", "inplace_merge",
                            "adjacent_find", "max", "min", "minmax", "fill", "fill_n", "generate", "generate_n",
                            "stable_partition", "partition", "lexicographical_compare", "find_first_of", "find_end",
                            "search_n", "reverse_copy", "unique_copy", "copy_backward", "equal", "copy"});
        add({"algorithm", "cstdio"}, {"remove"});
        add({"limits", "climits"}, {"numeric_limits"});
        add({"functional"}, {"function", "less", "greater", "less_equal", "greater_equal", "equal_to", "not_equal_to",
                             "plus", "minus", "multiplies", "ref", "cref", "invoke", "bind", "mem_fn", "reference_wrapper",
                             "not_fn", "identity"});
        add({"functional", "string", "string_view", "optional", "variant", "memory", "bitset", "thread",
             "system_error", "filesystem", "typeindex", "coroutine"},
            {"hash"});
        add({"optional"}, {"optional", "nullopt", "make_optional", "nullopt_t", "bad_optional_access"});
        add({"memory"}, {"unique_ptr", "shared_ptr", "make_unique", "make_shared", "weak_ptr", "enable_shared_from_this",
                         "allocator", "addressof", "unique_ptr", "default_delete", "static_pointer_cast"});
        add({"sstream"}, {"ostringstream", "istringstream", "stringstream", "basic_ostringstream"});
        add({"iomanip"}, {"setw", "setprecision", "setfill", "put_time", "get_time", "quoted"});
        add({"ios", "iostream", "sstream", "fstream", "ostream", "istream", "iomanip"},
            {"fixed", "scientific", "hex", "dec", "boolalpha", "noshowpoint", "showpoint", "ios_base", "streamsize",
             "defaultfloat", "uppercase"});
        add({"array"}, {"array", "to_array"});
        add({"cmath", "math.h"},
            {"sqrt", "pow", "exp", "log", "log2", "log10", "floor", "ceil", "round", "lround", "llround", "fabs", "fmod",
             "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "isnan", "isfinite", "isinf", "hypot", "trunc",
             "nearbyint", "lgamma", "tgamma", "erfc", "erf", "tanh", "sinh", "cosh", "cbrt", "fmin", "fmax", "copysign",
             "signbit", "exp2", "expm1", "log1p", "nextafter", "frexp", "ldexp", "modf", "remainder", "fma", "rint",
             "lrint", "isnormal", "fpclassify"});
        add({"numeric"}, {"accumulate", "iota", "inner_product", "partial_sum", "gcd", "lcm", "reduce",
                          "adjacent_difference", "transform_reduce", "exclusive_scan", "inclusive_scan", "midpoint"});
        add({"stdexcept"}, {"runtime_error", "logic_error", "invalid_argument", "out_of_range", "length_error",
                            "domain_error", "overflow_error", "range_error", "underflow_error"});
        add({"variant"}, {"variant", "visit", "holds_alternative", "get_if", "monostate", "variant_size",
                          "variant_alternative", "bad_variant_access"});
        add({"string_view", "string"}, {"string_view", "basic_string_view"});
        add({"map"}, {"map", "multimap"});
        add({"set"}, {"set", "multiset"});
        add({"unordered_map"}, {"unordered_map", "unordered_multimap"});
        add({"unordered_set"}, {"unordered_set", "unordered_multiset"});
        add({"vector"}, {"vector"});
        add({"deque"}, {"deque"});
        add({"list"}, {"list"});
        add({"forward_list"}, {"forward_list"});
        add({"queue"}, {"queue", "priority_queue"});
        add({"stack"}, {"stack"});
        add({"tuple"}, {"tuple", "make_tuple", "tie", "tuple_size", "tuple_element", "forward_as_tuple", "apply",
                        "tuple_cat", "ignore"});
        add({"charconv"}, {"to_chars", "from_chars", "chars_format", "to_chars_result", "from_chars_result"});
        add({"filesystem"}, {"filesystem"});
        add({"fstream"}, {"ifstream", "ofstream", "fstream", "basic_ifstream", "basic_ofstream"});
        add({"iostream"}, {"cout", "cerr", "cin", "clog", "wcout", "wcerr"});
        add({"chrono"}, {"chrono"});
        add({"cctype", "ctype.h", "locale"}, {"isdigit", "isalpha", "isalnum", "isspace", "isupper", "islower",
                                              "toupper", "tolower", "isxdigit", "ispunct", "isprint", "iscntrl",
                                              "isgraph", "isblank"});
        add({"cstdlib", "stdlib.h"}, {"strtod", "strtof", "strtol", "strtoul", "strtoll", "strtoull", "atoi", "atol",
                                      "atof", "exit", "getenv", "abort", "qsort", "llabs", "labs", "malloc", "free",
                                      "system", "div", "EXIT_SUCCESS", "EXIT_FAILURE", "quick_exit", "_Exit"});
        add({"cstdio", "stdio.h"}, {"snprintf", "printf", "fprintf", "fopen", "fclose", "fread", "fwrite", "fputs",
                                    "fputc", "fgets", "fgetc", "fflush", "puts", "sprintf", "FILE", "rename", "fseek",
                                    "ftell", "perror", "vsnprintf", "putchar", "getchar", "tmpfile", "sscanf", "EOF",
                                    "stdout", "stderr", "stdin"});
        add({"span"}, {"span", "dynamic_extent"});
        add({"bitset"}, {"bitset"});
        add({"regex"}, {"regex", "smatch", "cmatch", "regex_search", "regex_match", "regex_replace", "sregex_iterator",
                        "regex_constants", "regex_error", "wregex", "ssub_match"});
        add({"atomic"}, {"atomic", "atomic_flag", "memory_order", "atomic_thread_fence"});
        add({"mutex"}, {"mutex", "lock_guard", "unique_lock", "scoped_lock", "recursive_mutex", "once_flag", "call_once",
                        "try_to_lock", "defer_lock", "adopt_lock"});
        add({"shared_mutex"}, {"shared_mutex", "shared_lock"});
        add({"condition_variable"}, {"condition_variable", "condition_variable_any", "cv_status"});
        add({"thread"}, {"thread", "this_thread", "jthread"});
        add({"future"}, {"future", "promise", "async", "launch", "packaged_task", "shared_future", "future_status"});
        add({"utility"}, {"pair", "make_pair", "forward", "exchange", "declval", "index_sequence", "integer_sequence",
                          "make_index_sequence", "as_const", "in_place", "in_place_t", "piecewise_construct",
                          "to_underlying", "cmp_less", "cmp_equal", "unreachable"});
        add({"utility", "algorithm"}, {"move"});
        add({"utility", "algorithm", "string", "string_view", "vector", "array", "map", "set", "unordered_map",
             "unordered_set", "deque", "list", "memory", "optional", "tuple", "functional", "variant"},
            {"swap"});
        add({"string"}, {"string", "to_string", "stoi", "stol", "stoll", "stoul", "stoull", "stod", "stof", "getline",
                         "basic_string", "u8string", "wstring", "char_traits", "to_wstring"});
        add({"type_traits"}, {"is_same_v", "is_same", "is_integral_v", "enable_if_t", "enable_if", "decay_t",
                              "remove_cv_t", "remove_cvref_t", "remove_reference_t", "is_floating_point_v",
                              "conditional_t", "underlying_type_t", "is_enum_v", "is_arithmetic_v", "is_signed_v",
                              "is_unsigned_v", "make_unsigned_t", "make_signed_t", "is_convertible_v",
                              "is_constructible_v", "is_trivially_copyable_v", "is_base_of_v", "is_pointer_v",
                              "true_type", "false_type", "integral_constant", "invoke_result_t", "is_invocable_v",
                              "is_constant_evaluated", "void_t", "common_type_t", "add_const_t", "is_empty_v",
                              "is_nothrow_move_constructible_v", "is_default_constructible_v", "is_class_v",
                              "is_function_v", "is_reference_v", "is_const_v", "is_void_v", "is_lvalue_reference_v",
                              "type_identity_t", "is_scoped_enum_v", "bool_constant", "is_aggregate_v"});
        add({"iterator"}, {"distance", "next", "prev", "advance", "back_inserter", "front_inserter", "inserter",
                           "istreambuf_iterator", "ostreambuf_iterator", "ostream_iterator", "istream_iterator",
                           "make_move_iterator", "reverse_iterator", "iterator_traits", "back_insert_iterator",
                           "forward_iterator_tag", "random_access_iterator_tag", "input_iterator_tag",
                           "bidirectional_iterator_tag", "output_iterator_tag", "move_iterator", "make_reverse_iterator",
                           "ssize"});
        add({"random"}, {"mt19937", "mt19937_64", "uniform_int_distribution", "uniform_real_distribution",
                         "random_device", "normal_distribution", "bernoulli_distribution", "discrete_distribution",
                         "minstd_rand", "default_random_engine", "seed_seq", "exponential_distribution",
                         "poisson_distribution", "geometric_distribution", "binomial_distribution",
                         "lognormal_distribution", "gamma_distribution"});
        add({"compare"}, {"strong_ordering", "weak_ordering", "partial_ordering", "compare_three_way"});
        add({"concepts"}, {"integral", "floating_point", "same_as", "convertible_to", "derived_from",
                           "signed_integral", "unsigned_integral", "invocable", "predicate", "regular"});
        add({"bit"}, {"bit_cast", "popcount", "countl_zero", "countr_zero", "countl_one", "countr_one", "rotl", "rotr",
                      "has_single_bit", "bit_width", "bit_ceil", "bit_floor", "endian", "byteswap"});
        add({"ostream", "iostream", "sstream", "fstream"}, {"ostream", "endl", "flush", "basic_ostream", "ends"});
        add({"istream", "iostream", "sstream", "fstream"}, {"istream", "basic_istream", "ws", "iostream"});
        add({"ctime", "time.h"}, {"time_t", "tm", "time", "gmtime", "localtime", "mktime", "strftime", "clock",
                                  "clock_t", "difftime", "timespec", "CLOCKS_PER_SEC"});
        add({"exception", "stdexcept"}, {"exception", "exception_ptr", "current_exception", "rethrow_exception",
                                         "terminate", "make_exception_ptr", "uncaught_exceptions", "nested_exception",
                                         "throw_with_nested", "rethrow_if_nested"});
        add({"system_error"}, {"system_error", "error_category", "generic_category", "system_category",
                               "make_error_code", "error_condition"});
        // <filesystem> and <charconv> take or return these, so they declare them as well.
        add({"system_error", "filesystem", "ios", "iostream", "fstream", "sstream"}, {"error_code"});
        add({"system_error", "charconv"}, {"errc"});
        add({"cstdarg", "stdarg.h"}, {"va_list"});
        add({"csignal", "signal.h"}, {"signal", "raise", "sig_atomic_t"});
        add({"locale"}, {"locale", "use_facet", "codecvt"});
        add({"any"}, {"any", "any_cast", "make_any", "bad_any_cast"});
        add({"typeinfo"}, {"type_info", "bad_cast", "bad_typeid"});
        add({"typeindex"}, {"type_index"});
        add({"new"}, {"nothrow", "bad_alloc", "launder", "align_val_t", "nothrow_t", "hardware_destructive_interference_size"});
        add({"ranges", "algorithm"}, {"ranges", "views"});
        add({"numbers"}, {"numbers"});
        add({"source_location"}, {"source_location"});
        add({"format"}, {"format", "vformat", "format_to", "formatter"});
        add({"valarray"}, {"valarray", "slice"});
        add({"complex"}, {"complex", "polar"});
        add({"ratio", "chrono"}, {"ratio", "milli", "micro", "nano"});
        add({"cfenv", "fenv.h"}, {"fesetround", "fegetround", "feclearexcept", "fetestexcept", "fenv_t"});
        add({"cuchar", "uchar.h"}, {"mbrtoc8", "c8rtomb", "mbrtoc16", "c16rtomb", "mbrtoc32", "c32rtomb"});
        add({"cwchar", "wchar.h"}, {"wcslen", "wcscmp", "mbstate_t", "wcstombs", "mbstowcs"});
        add({"clocale", "locale.h"}, {"setlocale", "localeconv", "lconv"});
        return r;
    }();
    return m;
}

// Free identifiers (not std::-qualified) that are macros or C names from a fixed header.
inline const std::map<std::string, std::vector<std::string>>& macroHeaders() {
    static const std::map<std::string, std::vector<std::string>> m = {
        {"INT_MAX", {"climits", "limits.h"}},     {"INT_MIN", {"climits", "limits.h"}},
        {"UINT_MAX", {"climits", "limits.h"}},    {"CHAR_BIT", {"climits", "limits.h"}},
        {"LLONG_MAX", {"climits", "limits.h"}},   {"LLONG_MIN", {"climits", "limits.h"}},
        {"LONG_MAX", {"climits", "limits.h"}},    {"LONG_MIN", {"climits", "limits.h"}},
        {"SHRT_MAX", {"climits", "limits.h"}},    {"UCHAR_MAX", {"climits", "limits.h"}},
        {"ULLONG_MAX", {"climits", "limits.h"}},  {"DBL_MAX", {"cfloat", "float.h"}},
        {"DBL_MIN", {"cfloat", "float.h"}},       {"DBL_EPSILON", {"cfloat", "float.h"}},
        {"FLT_MAX", {"cfloat", "float.h"}},       {"FLT_EPSILON", {"cfloat", "float.h"}},
        {"DBL_DIG", {"cfloat", "float.h"}},       {"DBL_MANT_DIG", {"cfloat", "float.h"}},
        {"FLT_EVAL_METHOD", {"cfloat", "float.h"}}, {"assert", {"cassert", "assert.h"}},
        {"errno", {"cerrno", "errno.h"}},         {"ERANGE", {"cerrno", "errno.h"}},
        {"EINVAL", {"cerrno", "errno.h"}},        {"SIZE_MAX", {"cstdint", "stdint.h"}},
        {"INT64_MAX", {"cstdint", "stdint.h"}},   {"INT64_MIN", {"cstdint", "stdint.h"}},
        {"UINT64_MAX", {"cstdint", "stdint.h"}},  {"INT32_MAX", {"cstdint", "stdint.h"}},
        {"INT32_MIN", {"cstdint", "stdint.h"}},   {"UINT32_MAX", {"cstdint", "stdint.h"}},
        {"UINT8_MAX", {"cstdint", "stdint.h"}},   {"UINT16_MAX", {"cstdint", "stdint.h"}},
        {"INT16_MAX", {"cstdint", "stdint.h"}},   {"INT8_MAX", {"cstdint", "stdint.h"}},
        {"HUGE_VAL", {"cmath", "math.h"}},        {"NAN", {"cmath", "math.h"}},
        {"INFINITY", {"cmath", "math.h"}},        {"M_PI", {"cmath", "math.h"}},
        {"PRIu64", {"cinttypes", "inttypes.h"}},  {"PRId64", {"cinttypes", "inttypes.h"}},
        {"offsetof", {"cstddef", "stddef.h"}},
    };
    return m;
}

// ---------------------------------------------------------------------------------------------------------------
// scanning

struct Source {
    std::string rel;       // repository-relative, '/'
    std::string original;
    std::string stripped;
    std::vector<Include> includes;
};

inline Source makeSource(std::string rel, std::string text) {
    Source s;
    s.rel = std::move(rel);
    s.original = std::move(text);
    s.stripped = stripCode(s.original);
    s.includes = includesOf(s.original, s.stripped);
    return s;
}

inline bool readFile(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

inline std::string relOf(const fs::path& root, const fs::path& p) {
    std::string r = fs::path(p).lexically_relative(root).generic_string();
    return r;
}

// Standard headers reachable from a file through its repository includes. Quoted includes resolve against the
// including file's folder, then <root>/include and <root>/src; angle includes are standard and not expanded (a quoted
// include that resolves to no file is ignored).
class Closure {
public:
    explicit Closure(fs::path root) : root_(std::move(root)) {}

    std::set<std::string> stdHeaders(const Source& src) {
        std::set<std::string> res;
        std::set<std::string> seen;
        collect(src.rel, src.includes, res, seen);
        return res;
    }

private:
    void collect(const std::string& rel, const std::vector<Include>& incs, std::set<std::string>& res,
                 std::set<std::string>& seen) {
        if (!seen.insert(rel).second) return;
        const fs::path dir = (root_ / fs::path(rel)).parent_path();
        for (const auto& inc : incs) {
            if (inc.angle) {
                // <midigenesis/...> is a repository header included with angle brackets.
                const fs::path cand = root_ / "include" / inc.target;
                if (inc.target.rfind("midigenesis/", 0) == 0 && fs::is_regular_file(cand)) {
                    followFile(cand, res, seen);
                } else {
                    res.insert(inc.target);
                }
                continue;
            }
            for (const fs::path& base : {dir, root_ / "include", root_ / "src"}) {
                const fs::path cand = (base / inc.target).lexically_normal();
                if (fs::is_regular_file(cand)) {
                    followFile(cand, res, seen);
                    break;
                }
            }
        }
    }
    void followFile(const fs::path& file, std::set<std::string>& res, std::set<std::string>& seen) {
        const std::string rel = relOf(root_, file);
        if (seen.count(rel)) return;
        auto it = cache_.find(rel);
        if (it == cache_.end()) {
            std::string text;
            readFile(file, text);
            it = cache_.emplace(rel, makeSource(rel, text).includes).first;
        }
        collect(rel, it->second, res, seen);
    }

    fs::path root_;
    std::map<std::string, std::vector<Include>> cache_;
};

// Scans one source against every rule. `stdHeaders` is the standard-header closure of the file; `platformAllowed`
// says whether the file is on the part's platform-macro allowlist; `usesPlatformMacro` reports whether it used one.
inline std::vector<Finding> scanSource(const Source& src, const std::set<std::string>& stdHeaders, bool platformAllowed,
                                       bool* usesPlatformMacro = nullptr) {
    std::vector<Finding> f;
    for (const auto& inc : src.includes) {
        std::string low = inc.target;
        std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return char(std::tolower(c)); });
        if (windowsHeaders().count(low)) f.push_back({src.rel, inc.line, "win-header", "#include <" + inc.target + ">"});
    }
    const auto lines = splitLines(src.stripped);
    for (std::size_t k = 0; k < lines.size(); ++k) {
        const std::string& s = lines[k];
        std::size_t p = s.find_first_not_of(" \t");
        if (p == std::string::npos || s[p] != '#') continue;
        p = s.find_first_not_of(" \t", p + 1);
        if (p == std::string::npos || s.compare(p, 6, "pragma") != 0) continue;
        p = s.find_first_not_of(" \t", p + 6);
        if (p == std::string::npos) continue;
        if (s.compare(p, 7, "warning") == 0 || s.compare(p, 7, "comment") == 0)
            f.push_back({src.rel, int(k + 1), "msvc-construct", "#pragma " + s.substr(p, 7)});
    }
    std::set<std::pair<std::string, int>> reportedHeaders;  // one finding per missing header per file (first use)
    std::set<std::string> missingHeaders;
    for (const auto& t : tokensOf(src.stripped)) {
        const std::vector<std::string>* need = nullptr;
        if (t.stdName) {
            auto it = stdNameHeaders().find(t.name);
            if (it != stdNameHeaders().end()) need = &it->second;
        } else {
            if (msvcConstructs().count(t.name)) f.push_back({src.rel, t.line, "msvc-construct", t.name});
            else if (isMsCrt(t.name)) f.push_back({src.rel, t.line, "ms-crt", t.name});
            else if (isPlatformMacro(t.name)) {
                if (usesPlatformMacro) *usesPlatformMacro = true;
                if (!platformAllowed) f.push_back({src.rel, t.line, "platform-macro", t.name});
            } else {
                auto it = macroHeaders().find(t.name);
                if (it != macroHeaders().end()) need = &it->second;
                // Unqualified fixed-width integer names (uint8_t without std::) come from <cstdint> as well.
                auto it2 = stdNameHeaders().find(t.name);
                if (!need && it2 != stdNameHeaders().end() && it2->second.front() == "cstdint") need = &it2->second;
            }
        }
        if (!need) continue;
        bool ok = false;
        for (const auto& h : *need)
            if (stdHeaders.count(h)) { ok = true; break; }
        if (!ok && missingHeaders.insert(need->front()).second)
            f.push_back({src.rel, t.line, "std-header",
                         (t.stdName ? "std::" : "") + t.name + " needs <" + need->front() + ">"});
    }
    return f;
}

struct Part {
    std::string name;
    std::vector<std::string> dirs;                   // repository-relative
    std::map<std::string, std::string> allowlist;    // file -> reason (platform-macro rule only)
    std::set<std::string> excluded;                  // files never scanned
};

struct ScanResult {
    std::vector<Finding> findings;
    int files = 0;
    std::string error;  // a missing directory or an unreadable file
};

// C++ sources and headers below a folder, sorted.
inline std::vector<fs::path> sourceFiles(const fs::path& dir) {
    std::vector<fs::path> files;
    for (const auto& e : fs::recursive_directory_iterator(dir)) {
        if (!e.is_regular_file()) continue;
        const auto ext = e.path().extension().string();
        if (ext == ".h" || ext == ".cpp" || ext == ".hpp" || ext == ".inl") files.push_back(e.path());
    }
    std::sort(files.begin(), files.end());
    return files;
}

inline ScanResult scanPart(const fs::path& root, const Part& part) {
    ScanResult r;
    Closure closure(root);
    std::set<std::string> allowUsed;
    for (const auto& d : part.dirs) {
        const fs::path dir = root / d;
        if (!fs::is_directory(dir)) {
            r.error = "missing directory " + d;
            return r;
        }
        for (const auto& p : sourceFiles(dir)) {
            const std::string rel = relOf(root, p);
            if (part.excluded.count(rel)) continue;
            std::string text;
            if (!readFile(p, text)) {
                r.error = "cannot read " + rel;
                return r;
            }
            const Source src = makeSource(rel, text);
            bool used = false;
            const bool allowed = part.allowlist.count(rel) > 0;
            auto f = scanSource(src, closure.stdHeaders(src), allowed, &used);
            if (allowed && used) allowUsed.insert(rel);
            r.findings.insert(r.findings.end(), f.begin(), f.end());
            ++r.files;
        }
    }
    for (const auto& [file, reason] : part.allowlist)
        if (!allowUsed.count(file))
            r.findings.push_back({file, 0, "platform-macro", "stale allowlist entry (" + reason + ")"});
    std::sort(r.findings.begin(), r.findings.end());
    return r;
}

// ---------------------------------------------------------------------------------------------------------------
// unspecified-order rule (MG-2769). std::sort and its relatives leave the order of elements that compare equal open, and
// an unordered container leaves its walking order open, so two standard libraries may give two results. Every use in the
// core folders is listed with a reviewed reason. The list is a review record, not a proof.

struct OrderUse {
    int line = 0;
    std::string name;  // the function or container name
};

inline std::vector<OrderUse> orderUses(const Source& src) {
    static const std::set<std::string> names = {"sort", "partial_sort", "partial_sort_copy", "nth_element", "priority_queue",
                                                "make_heap", "push_heap", "pop_heap", "sort_heap"};
    std::vector<OrderUse> uses;
    const std::string& s = src.stripped;
    const auto isId = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
    std::string before;        // the text between the previous identifier and this one, without white space
    std::string previous;      // the previous identifier
    std::string beforePrevious;  // the one before it, when joined to it by "::"
    int line = 1;
    for (std::size_t i = 0; i < s.size();) {
        if (s[i] == '\n') ++line;
        if (!isId(s[i])) {
            if (!std::isspace(static_cast<unsigned char>(s[i]))) before += s[i];
            ++i;
            continue;
        }
        std::size_t end = i;
        while (end < s.size() && isId(s[end])) ++end;
        const std::string id = s.substr(i, end - i);
        const bool joined = before == "::";
        const bool ofStd = joined && (previous == "std" || (previous == "ranges" && beforePrevious == "std"));
        // An unqualified call reaches the same functions through its std iterator arguments.
        const bool member = before.ends_with(".") || before.ends_with("->") || before.ends_with("::");
        std::size_t next = end;
        while (next < s.size() && std::isspace(static_cast<unsigned char>(s[next]))) ++next;
        const bool freeCall = !member && next < s.size() && s[next] == '(';
        if ((ofStd && (names.count(id) || id.starts_with("unordered_"))) || (freeCall && names.count(id)))
            uses.push_back({line, id});
        beforePrevious = joined ? previous : std::string();
        previous = id;
        before.clear();
        i = end;
    }
    return uses;
}

struct OrderSite {
    std::string file;
    int count = 0;       // number of identical trimmed source lines in the file
    std::string reason;  // values | total | not-output | open-tie
    std::string note;    // why; for open-tie it starts with the follow-up's MG id
    std::string line;    // the trimmed source line
};

struct OrderResult {
    std::vector<std::string> problems;  // the lines to print: BAD ROW, FINDING and STALE
    int sites = 0;                      // source lines with a use
    int openTies = 0;
};

inline std::string trimmed(const std::string& s) {
    const std::size_t b = s.find_first_not_of(" \t");
    return b == std::string::npos ? std::string() : s.substr(b, s.find_last_not_of(" \t") - b + 1);
}

// Reads order_sites.tsv: file, count, reason, note, line, separated by tabs; # starts a comment row.
inline std::vector<OrderSite> readOrderSites(const std::string& text, std::vector<std::string>& problems) {
    static const std::set<std::string> reasons = {"values", "total", "not-output", "open-tie"};
    std::vector<OrderSite> rows;
    const auto lines = splitLines(text);
    for (std::size_t k = 0; k < lines.size(); ++k) {
        if (lines[k].empty() || lines[k][0] == '#') continue;
        std::vector<std::string> cells(1);
        for (const char c : lines[k]) {
            if (c == '\t') cells.emplace_back();
            else cells.back() += c;
        }
        const auto bad = [&](const std::string& why) { problems.push_back("BAD ROW " + std::to_string(k + 1) + " " + why); };
        if (cells.size() != 5 || cells[0].empty() || cells[4].empty()) {
            bad("needs five columns: file, count, reason, note, line");
            continue;
        }
        const std::string& count = cells[1];
        if (count.empty() || count.size() > 4 || count.find_first_not_of("0123456789") != std::string::npos || count[0] == '0') {
            bad("count '" + count + "' is not a number from 1");
            continue;
        }
        if (!reasons.count(cells[2])) {
            bad("unknown reason '" + cells[2] + "'");
            continue;
        }
        if (cells[3].empty()) {
            bad("empty note");
            continue;
        }
        if (cells[2] == "open-tie" &&
            (!cells[3].starts_with("MG-") || cells[3].size() < 4 || !std::isdigit(static_cast<unsigned char>(cells[3][3])))) {
            bad("an open-tie note starts with the MG id of its follow-up");
            continue;
        }
        if (!rows.empty() && std::tie(cells[0], cells[4]) <= std::tie(rows.back().file, rows.back().line)) {
            bad("rows are sorted by file and line text, each once");
            continue;
        }
        rows.push_back({cells[0], std::stoi(count), cells[2], cells[3], cells[4]});
    }
    return rows;
}

inline OrderResult checkOrder(const std::vector<Source>& sources, const std::string& listText) {
    OrderResult r;
    const std::vector<OrderSite> rows = readOrderSites(listText, r.problems);
    std::map<std::pair<std::string, std::string>, std::vector<OrderUse>> found;  // (file, trimmed line) -> its uses
    for (const auto& src : sources) {
        const auto lines = splitLines(src.original);
        int lastLine = 0;
        for (const auto& use : orderUses(src)) {
            if (use.line == lastLine) continue;  // several uses on one source line are one site
            lastLine = use.line;
            found[{src.rel, trimmed(lines[static_cast<std::size_t>(use.line - 1)])}].push_back(use);
            ++r.sites;
        }
    }
    std::map<std::pair<std::string, std::string>, int> listed;
    for (const auto& row : rows) {
        listed[{row.file, row.line}] = row.count;
        if (row.reason == "open-tie") ++r.openTies;
    }
    // Findings are printed by file and line number (the contract's one line per site), not by the line text the map is keyed by.
    std::vector<std::tuple<std::string, int, std::string>> findings;
    for (const auto& [key, uses] : found) {
        const auto it = listed.find(key);
        const std::size_t allowed = it == listed.end() ? 0 : static_cast<std::size_t>(it->second);
        for (std::size_t k = allowed; k < uses.size(); ++k) findings.emplace_back(key.first, uses[k].line, uses[k].name);
    }
    std::sort(findings.begin(), findings.end());
    for (const auto& [file, line, name] : findings)
        r.problems.push_back("FINDING " + file + ":" + std::to_string(line) + " unspecified-order " + name);
    for (const auto& [key, count] : listed) {
        const auto it = found.find(key);
        if (it == found.end() || it->second.size() < static_cast<std::size_t>(count))
            r.problems.push_back("STALE " + key.first + " " + key.second);
    }
    return r;
}

}  // namespace mg::r7portable
