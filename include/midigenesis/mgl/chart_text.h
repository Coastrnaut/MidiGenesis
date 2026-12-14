#pragma once
// MG-3570: Python-equal text and number helpers for the MG Chart reader (specs/3570-*/research.md R2, R3). The
// pipeline builders are Python; one different split, strip or float division changes a song, so these follow CPython
// 3.12: UTF-8 decoding with U+FFFD replacement, universal newlines, str.splitlines, Unicode whitespace for split and
// strip, int() literals, correctly rounded float parsing, float floor division and modulo, and %g formatting.
// Qt-free, no I/O.
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mg::chart::py {

// A CPython exception carried as a C++ exception: kind is "Bad" (the builders' own exception), "ValueError",
// "IndexError", "KeyError", "TypeError", "ZeroDivisionError", or "Fatal" (one the builder does not catch).
struct PyError {
    std::string kind;
    std::string message;
};
[[noreturn]] void raise(const char* kind, std::string message);
[[noreturn]] inline void bad(std::string message) { raise("Bad", std::move(message)); }

// Bytes as Python's open(..., encoding="utf-8", errors="replace").read() gives them: invalid sequences become U+FFFD,
// "\r\n" and lone "\r" become "\n".
std::string decodeText(std::string_view bytes);
std::vector<std::string> splitlines(std::string_view text);  // str.splitlines()

bool isSpace(char32_t cp);                                  // str.isspace() for one code point
// Byte length of the whitespace code point starting at byte i of valid UTF-8, or 0 when it is no whitespace.
std::size_t spaceAt(std::string_view s, std::size_t i);
std::vector<std::string> split(std::string_view s);         // str.split()
std::vector<std::string> splitOn(std::string_view s, std::string_view sep);  // str.split(sep)
std::string strip(std::string_view s);                      // str.strip()
std::string stripChars(std::string_view s, std::string_view chars);  // str.strip(chars), ASCII chars
std::string replaceAll(std::string_view s, std::string_view from, std::string_view to);
std::string firstChars(std::string_view s, std::size_t n);  // s[:n] in code points
struct Partition {
    std::string head, sep, tail;
};
Partition partition(std::string_view s, std::string_view sep);  // str.partition(sep)

std::int64_t toInt(std::string_view s);  // int(str); ValueError with CPython's wording
std::string repr(std::string_view s);    // repr(str)
double toFloat(std::string_view s);      // float(str) for the forms number() lets through
std::string formatG(double v);           // "%g" % v
std::string formatInt(std::int64_t v);

double floorDiv(double a, double b);  // a // b for floats (CPython float_floor_div); ZeroDivisionError
double mod(double a, double b);       // a % b for floats (CPython float_rem); ZeroDivisionError
std::int64_t floorDivInt(std::int64_t a, std::int64_t b);  // a // b for ints; ZeroDivisionError

// The builders' expand(): "(A B)x3" -> "A B A B A B", inside out; brackets without a count count once; at most 64.
std::string expandRepeats(std::string_view text);
// One pass of the grid form: "(X..x)x4" -> "X..xX..xX..xX..x" (characters joined without spaces).
std::string expandGridOnce(std::string_view text);
// re.findall(r"\[[^\]]*\]\S*|\S+", text)
std::vector<std::string> tokens(std::string_view text);
// The comment cut of the reading loop: re.sub(r"(^|\s)(//|;|#\s).*$", "", raw).
std::string cutComment(std::string_view raw);

}  // namespace mg::chart::py
