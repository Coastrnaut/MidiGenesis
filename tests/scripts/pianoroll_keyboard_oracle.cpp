// MG-416 core.pianoroll_keyboard_oracle, converted to C++ by MG-968 (Round 7 HA; was pianoroll_keyboard_oracle.py).
// Oracle: recomputes the piano keyboard labels and key colours independently of the product code. Runs
// '<runner> [NAME] --dump' (lines 'pitch convention label black') and compares every value with a reference built from
// the MIDI note-number definition: key number 0..127, 12 pitch classes per octave starting at C, sharps spelling, black
// keys are the five pitch classes C#, D#, F#, G#, A# (on a piano keyboard: the raised keys), and the octave label of
// pitch p is p // 12 + (m - 5) where m is the octave label chosen for MIDI 60 (3, 4 or 5).
// Prints 'keyboard oracle: N values compared, M mismatches' (N = 128 x 3 x 2 = 768); exit 0 only when M is 0 and N is
// 768. No product header, no product library (T1).
// Usage: mg_core_tests pianoroll_keyboard_oracle <pianoroll_keyboard_check runner> [--program NAME]
//        mg_core_tests pianoroll_keyboard_oracle --dump-file <dump.txt>   (test-only: a planted dump, mutation cases)
// Assertion map: specs/968-mg-968-convert-pianoroll-journey-mcp/evidence/pianoroll_keyboard_oracle.assertion-map.md
#include "files.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <cstdio>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

const char* const kNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
const std::pair<const char*, int> kConventions[] = {{"C3", 3}, {"C4", 4}, {"C5", 5}};

int floorDiv(int a, int b) {
    const int q = a / b;
    return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q;
}

int pyMod(int a, int b) {
    const int r = a % b;
    return r < 0 ? r + b : r;
}

std::pair<std::string, int> reference(int pitch, int middle) {
    const std::string name = kNames[pyMod(pitch, 12)];
    const int octave = floorDiv(pitch, 12) + (middle - 5);
    return {name + std::to_string(octave), name.find('#') != std::string::npos ? 1 : 0};
}

std::string pyRepr(const std::string& s) {
    const bool dq = s.find('\'') != std::string::npos && s.find('"') == std::string::npos;
    const char q = dq ? '"' : '\'';
    std::string out(1, q);
    for (const unsigned char c : s) {
        if (c == '\\' || c == static_cast<unsigned char>(q)) {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c == '\t') {
            out += "\\t";
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c < 0x20 || c == 0x7f) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", c);
            out += buf;
        } else {
            out += static_cast<char>(c);
        }
    }
    return out + q;
}

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::string cur;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '\n' || c == '\r') {
            lines.push_back(cur);
            cur.clear();
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') {
                ++i;
            }
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) {
        lines.push_back(cur);
    }
    return lines;
}

// str.split() without arguments: runs of ASCII whitespace separate, no empty parts.
std::vector<std::string> splitWords(const std::string& line) {
    std::vector<std::string> parts;
    std::string cur;
    for (const char c : line) {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v') {
            if (!cur.empty()) {
                parts.push_back(cur);
                cur.clear();
            }
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) {
        parts.push_back(cur);
    }
    return parts;
}

bool pyInt(const std::string& text, int& value) {
    std::string t = text;
    bool neg = false;
    if (!t.empty() && (t[0] == '+' || t[0] == '-')) {
        neg = t[0] == '-';
        t.erase(0, 1);
    }
    if (t.empty() || t.size() > 9 || !std::all_of(t.begin(), t.end(), [](char c) { return c >= '0' && c <= '9'; })) {
        return false;
    }
    value = std::stoi(t) * (neg ? -1 : 1);
    return true;
}

int stop(const char* id, const std::string& message, int code = 1) {
    std::printf("%s [%s]\n", message.c_str(), id);
    std::fflush(stdout);
    return code;
}

// One parsed integer field of a dump line; reports the line when it is not an integer.
bool field(const std::string& text, const char* id, int& value) {
    if (pyInt(text, value)) {
        return true;
    }
    stop(id, "ERROR integer field: " + pyRepr(text));
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(pianoroll_keyboard_oracle, int argc, char** argv) {
    std::vector<std::string> args(argv, argv + argc);
    std::string dumpFile;
    bool fromFile = false;
    if (const auto it = std::find(args.begin(), args.end(), "--dump-file"); it != args.end() && it + 1 != args.end()) {
        dumpFile = *(it + 1);
        fromFile = true;
        args.erase(it, it + 2);
    }
    std::vector<std::string> program;
    if (const auto it = std::find(args.begin(), args.end(), "--program"); it != args.end()) {
        if (it + 1 != args.end()) {
            program.push_back(*(it + 1));
            args.erase(it, it + 2);
        } else {
            args.erase(it);
        }
    }
    if (args.size() != (fromFile ? 1u : 2u)) {
        return stop("PRK-001",
                    "usage: pianoroll_keyboard_oracle <pianoroll_keyboard_check> [--program NAME] | --dump-file PATH", 2);
    }

    std::string out;
    if (fromFile) {
        try {
            out = mgh::readBytes(dumpFile);
        } catch (const std::exception& e) {
            return stop("PRK-002", std::string("ERROR dump not readable: ") + e.what());
        }
    } else {
        mgh::RunSpec spec;
        spec.program = args[1];
        spec.args = program;
        spec.args.push_back("--dump");
        spec.timeoutSeconds = 300;
        const auto r = mgh::run(spec);
        if (r.startFailed || r.timedOut || r.exitCode != 0) {
            return stop("PRK-003", "ERROR " + args[1] + " --dump exited with " + std::to_string(r.exitCode) +
                                       (r.timedOut ? " (timeout)" : "") + "\n" + r.err);
        }
        out = r.out;
    }

    std::set<std::pair<int, std::string>> seen;
    int compared = 0;
    int mismatches = 0;
    for (const auto& line : splitLines(out)) {
        const auto parts = splitWords(line);
        if (parts.size() != 4) {
            return stop("PRK-004", "ERROR malformed line: " + pyRepr(line));
        }
        int pitch = 0;
        int black = 0;
        if (!field(parts[0], "PRK-005", pitch) || !field(parts[3], "PRK-006", black)) {
            return 1;
        }
        const std::string& conv = parts[1];
        const std::string& label = parts[2];
        int middle = 0;
        for (const auto& [cname, m] : kConventions) {
            middle = conv == cname ? m : middle;
        }
        if (middle == 0) {
            return stop("PRK-007", "ERROR unknown convention: " + pyRepr(conv));
        }
        seen.insert({pitch, conv});
        const auto [refLabel, refBlack] = reference(pitch, middle);
        ++compared;
        const bool labelOk = label == refLabel;
        ++compared;
        const bool blackOk = black == refBlack;
        for (int k = 0; k < 2; ++k) {
            const bool ok = k == 0 ? labelOk : blackOk;
            if (!ok) {
                ++mismatches;
                const std::string got = k == 0 ? pyRepr(label) : std::to_string(black);
                const std::string want = k == 0 ? pyRepr(refLabel) : std::to_string(refBlack);
                std::printf("MISMATCH pitch %d %s %s: got %s, want %s [%s]\n", pitch, conv.c_str(),
                            k == 0 ? "label" : "black", got.c_str(), want.c_str(), "PRK-008");
            }
        }
    }
    std::set<std::pair<int, std::string>> expected;
    for (int p = 0; p < 128; ++p) {
        for (const auto& c : kConventions) {
            expected.insert({p, c.first});
        }
    }
    if (seen != expected) {
        return stop("PRK-009", "ERROR coverage: " + std::to_string(seen.size()) + " of " +
                                   std::to_string(expected.size()) + " pitch/convention pairs dumped");
    }
    std::printf("keyboard oracle: %d values compared, %d mismatches\n", compared, mismatches);
    std::fflush(stdout);
    if (mismatches != 0 || compared != 768) {
        return stop("PRK-010", "FAIL keyboard oracle verdict");
    }
    return 0;
}
