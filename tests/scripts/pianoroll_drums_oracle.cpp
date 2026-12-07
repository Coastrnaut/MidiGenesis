// MG-426 core.pianoroll_drums_oracle, converted to C++ by MG-968 (Round 7 HA; was pianoroll_drums_oracle.py).
// Oracle: recomputes the drum-lane labels independently of the product code. Runs '<runner> [NAME] --dump' (lines
// 'note<TAB>gmName<TAB>laneLabel<TAB>percussionChannel(0|1 for channel = note % 20 - 2)') and compares every value with
// a reference built here from the General MIDI Level 1 percussion key map (S660, S661): 47 sounds on notes 35..81,
// every other note has no name and the lane label "Note N"; channel 10 (zero-based 9) is percussion.
// Prints 'drums oracle: N values compared, M mismatches' (N = 128 notes x 3 values = 384); exit 0 only when M is 0 and
// N is 384. The reference shares nothing with the scene code: no product header, no product library (T1).
// Usage: mg_core_tests pianoroll_drums_oracle <pianoroll_drums_check runner> [--program NAME]
//        mg_core_tests pianoroll_drums_oracle --dump-file <dump.txt>   (test-only: a planted dump, mutation cases)
// Assertion map: specs/968-mg-968-convert-pianoroll-journey-mcp/evidence/pianoroll_drums_oracle.assertion-map.md
#include "files.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <cstdio>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// General MIDI Level 1 percussion key map, notes 35..81 (hand-written reference data).
const char* const kGm1[] = {
    "Acoustic Bass Drum", "Bass Drum 1", "Side Stick", "Acoustic Snare", "Hand Clap", "Electric Snare",
    "Low Floor Tom", "Closed Hi Hat", "High Floor Tom", "Pedal Hi-Hat", "Low Tom", "Open Hi-Hat", "Low-Mid Tom",
    "Hi-Mid Tom", "Crash Cymbal 1", "High Tom", "Ride Cymbal 1", "Chinese Cymbal", "Ride Bell", "Tambourine",
    "Splash Cymbal", "Cowbell", "Crash Cymbal 2", "Vibraslap", "Ride Cymbal 2", "Hi Bongo", "Low Bongo",
    "Mute Hi Conga", "Open Hi Conga", "Low Conga", "High Timbale", "Low Timbale", "High Agogo", "Low Agogo",
    "Cabasa", "Maracas", "Short Whistle", "Long Whistle", "Short Guiro", "Long Guiro", "Claves", "Hi Wood Block",
    "Low Wood Block", "Mute Cuica", "Open Cuica", "Mute Triangle", "Open Triangle",
};

int pyMod(int a, int b) {
    const int r = a % b;
    return r < 0 ? r + b : r;
}

std::vector<std::string> reference(int note) {
    const std::string name = (note >= 35 && note <= 81) ? kGm1[note - 35] : "";
    const std::string label = name.empty() ? "Note " + std::to_string(note) : name;
    const int channel = pyMod(note, 20) - 2;
    return {name, label, channel == 9 ? "1" : "0"};
}

// Python repr of a str (quotes and escapes) for messages.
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

// str.splitlines() for \n, \r\n and \r.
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

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    for (;;) {
        const std::size_t tab = line.find('\t', start);
        if (tab == std::string::npos) {
            parts.push_back(line.substr(start));
            return parts;
        }
        parts.push_back(line.substr(start, tab - start));
        start = tab + 1;
    }
}

// int() of a decimal text (surrounding whitespace and one sign allowed); false when it is not an integer.
bool pyInt(const std::string& text, int& value) {
    std::size_t b = text.find_first_not_of(" \t\r\n\f\v");
    std::size_t e = text.find_last_not_of(" \t\r\n\f\v");
    if (b == std::string::npos) {
        return false;
    }
    std::string t = text.substr(b, e - b + 1);
    bool neg = false;
    if (t[0] == '+' || t[0] == '-') {
        neg = t[0] == '-';
        t.erase(0, 1);
    }
    if (t.empty() || t.size() > 9 || !std::all_of(t.begin(), t.end(), [](char c) { return c >= '0' && c <= '9'; })) {
        return false;
    }
    value = std::stoi(t) * (neg ? -1 : 1);
    return true;
}

// An assertion that ends the run: prints the old message with the map id and returns the exit code.
int stop(const char* id, const std::string& message, int code = 1) {
    std::printf("%s [%s]\n", message.c_str(), id);
    std::fflush(stdout);
    return code;
}

}  // namespace

MG_TEST_MAIN_ARGS(pianoroll_drums_oracle, int argc, char** argv) {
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
        return stop("PRD-001", "usage: pianoroll_drums_oracle <pianoroll_drums_check> [--program NAME] | --dump-file PATH",
                    2);
    }
    std::size_t named = 0;
    for (const char* n : kGm1) {
        named += (n != nullptr && n[0] != '\0') ? 1 : 0;
    }
    if (named != 47) {
        return stop("PRD-002", "ERROR reference table size");
    }

    std::string out;
    if (fromFile) {
        try {
            out = mgh::readBytes(dumpFile);
        } catch (const std::exception& e) {
            return stop("PRD-003", std::string("ERROR dump not readable: ") + e.what());
        }
    } else {
        mgh::RunSpec spec;
        spec.program = args[1];
        spec.args = program;
        spec.args.push_back("--dump");
        spec.timeoutSeconds = 300;
        const auto r = mgh::run(spec);
        if (r.startFailed || r.timedOut || r.exitCode != 0) {
            return stop("PRD-004", "ERROR " + args[1] + " --dump exited with " + std::to_string(r.exitCode) +
                                       (r.timedOut ? " (timeout)" : "") + "\n" + r.err);
        }
        out = r.out;
    }

    std::set<int> seen;
    int compared = 0;
    int mismatches = 0;
    const char* const what[] = {"name", "label", "percussion"};
    for (const auto& line : splitLines(out)) {
        const auto parts = splitTabs(line);
        if (parts.size() != 4) {
            return stop("PRD-005", "ERROR malformed line: " + pyRepr(line));
        }
        int note = 0;
        if (!pyInt(parts[0], note)) {
            return stop("PRD-006", "ERROR note number: " + pyRepr(parts[0]));
        }
        seen.insert(note);
        const auto want = reference(note);
        for (int k = 0; k < 3; ++k) {
            ++compared;
            if (parts[static_cast<std::size_t>(k) + 1] != want[static_cast<std::size_t>(k)]) {
                ++mismatches;
                std::printf("MISMATCH note %d %s: got %s, want %s [%s]\n", note, what[k],
                            pyRepr(parts[static_cast<std::size_t>(k) + 1]).c_str(),
                            pyRepr(want[static_cast<std::size_t>(k)]).c_str(), "PRD-007");
            }
        }
    }
    bool full = seen.size() == 128 && *seen.begin() == 0 && *seen.rbegin() == 127;
    if (!full) {
        return stop("PRD-008", "ERROR coverage: " + std::to_string(seen.size()) + " of 128 notes dumped");
    }
    std::printf("drums oracle: %d values compared, %d mismatches\n", compared, mismatches);
    std::fflush(stdout);
    if (mismatches != 0 || compared != 384) {
        return stop("PRD-009", "FAIL drums oracle verdict");
    }
    return 0;
}
