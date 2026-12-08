// MG-250 metre checks (cli.generate_profile_metre_<preset>_check), converted to C++ by MG-969 (Round 7 HA; was
// midi_info.py). Prints the time signature, tempo, tracks, markers and length of SMF files with a test-only SMF reader
// (research R4); the product's SMF code is never used (T1). For each file, after every track was read:
//   timesig=<first time signature or none>
//   <file name> | tempo [..] | time sig [..] | tracks: <name (n notes)>, .. | markers: .. | length <n> beats
// The reader follows the old helper byte for byte: no chunk magic check, running status kept across meta and SysEx
// events, slices of meta data clipped at the end of the file, any other read past the end is an error. A file that
// cannot be read prints `error: <reason>` and exits 1 (nothing of that file is printed before).
// Usage: mg_core_tests midi_info FILE...
// Assertion map: specs/969-mg-969-convert-cli-checks/evidence/midi_info.assertion-map.md
#include "mg_test_main.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace {

fs::path u8file(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

struct Bytes {
    std::string b;
    unsigned at(std::size_t i) const {
        if (i >= b.size()) {
            throw std::runtime_error("read past the end of the file at offset " + std::to_string(i));
        }
        return static_cast<unsigned char>(b[i]);
    }
    // Python slice b[from:to]: clipped at the end of the file, never an error.
    std::string slice(std::size_t from, std::size_t to) const {
        if (from >= b.size() || to <= from) {
            return std::string();
        }
        return b.substr(from, std::min(to, b.size()) - from);
    }
};

std::uint64_t bigEndian(const std::string& s) {
    std::uint64_t v = 0;
    for (const char c : s) {
        v = (v << 8) | static_cast<unsigned char>(c);
    }
    return v;
}

// struct.unpack of an exact-size big-endian field; a short slice is an error as in the old helper.
std::uint64_t unpack(const Bytes& b, std::size_t from, std::size_t size) {
    const std::string s = b.slice(from, from + size);
    if (s.size() != size) {
        throw std::runtime_error("unpack requires a buffer of " + std::to_string(size) + " bytes at offset " +
                                 std::to_string(from));
    }
    return bigEndian(s);
}

std::uint64_t vlq(const Bytes& b, std::size_t& i) {
    std::uint64_t v = 0;
    while (true) {
        const unsigned c = b.at(i++);
        v = (v << 7) | (c & 0x7f);
        if (c < 0x80) {
            return v;
        }
    }
}

// latin-1 bytes as UTF-8 text.
std::string latin1(const std::string& s) {
    std::string out;
    for (const char ch : s) {
        const unsigned c = static_cast<unsigned char>(ch);
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back(static_cast<char>(0xC0 | (c >> 6)));
            out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
    }
    return out;
}

// Python repr of a float: shortest round-trip digits, ".0" kept for integral values.
std::string pyFloat(double v) {
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, v);
    std::string s(buf, r.ptr);
    if (s.find_first_of(".eEn") == std::string::npos) {
        s += ".0";
    }
    return s;
}

// Python round(v, 2): correctly rounded to two decimals, as a double.
double round2(double v) {
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::fixed, 2);
    double out = 0;
    std::from_chars(buf, r.ptr, out);
    return out;
}

struct Info {
    std::vector<std::string> names, timeSigs, markers;
    std::vector<double> tempos;
    std::uint64_t end = 0;
    std::uint64_t division = 0;
};

Info readSmf(const Bytes& b) {
    Info info;
    unpack(b, 8, 6);  // format, tracks, division: all six bytes required as in the old helper
    const std::uint64_t ntr = unpack(b, 10, 2);
    info.division = unpack(b, 12, 2);
    std::size_t i = 14;
    for (std::uint64_t t = 0; t < ntr; ++t) {
        const std::uint64_t len = unpack(b, i + 4, 4);
        std::size_t j = i + 8;
        const std::size_t e = j + static_cast<std::size_t>(len);
        std::uint64_t tick = 0;
        int rs = -1;
        std::string name = "None";
        int notes = 0;
        while (j < e) {
            tick += vlq(b, j);
            const unsigned s = b.at(j);
            if (s == 0xFF) {
                const unsigned ty = b.at(j + 1);
                std::size_t k = j + 2;
                const std::uint64_t ln = vlq(b, k);
                const std::string data = b.slice(k, k + static_cast<std::size_t>(ln));
                j = k + static_cast<std::size_t>(ln);
                if (ty == 3) {
                    name = latin1(data);
                } else if (ty == 0x51) {
                    const std::uint64_t us = bigEndian(data);
                    if (us == 0) {
                        throw std::runtime_error("float division by zero (tempo 0)");
                    }
                    info.tempos.push_back(round2(60e6 / static_cast<double>(us)));
                } else if (ty == 0x58) {
                    if (data.size() < 2) {
                        throw std::runtime_error("time signature event shorter than 2 bytes");
                    }
                    const unsigned den = static_cast<unsigned char>(data[1]);
                    std::string pow = "1";
                    {
                        // 2**den as a decimal string (den up to 255).
                        std::vector<int> digits{1};
                        for (unsigned d = 0; d < den; ++d) {
                            int carry = 0;
                            for (auto& x : digits) {
                                const int y = x * 2 + carry;
                                x = y % 10;
                                carry = y / 10;
                            }
                            if (carry) {
                                digits.push_back(carry);
                            }
                        }
                        pow.clear();
                        for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
                            pow.push_back(static_cast<char>('0' + *it));
                        }
                    }
                    info.timeSigs.push_back(std::to_string(static_cast<unsigned char>(data[0])) + "/" + pow);
                } else if (ty == 6) {
                    info.markers.push_back(latin1(data));
                }
            } else if (s == 0xF0 || s == 0xF7) {
                std::size_t k = j + 1;
                const std::uint64_t ln = vlq(b, k);
                j = k + static_cast<std::size_t>(ln);
            } else {
                if (s & 0x80) {
                    rs = static_cast<int>(s);
                    ++j;
                }
                if (rs < 0) {
                    throw std::runtime_error("data byte without a running status at offset " + std::to_string(j));
                }
                const unsigned hi = static_cast<unsigned>(rs) & 0xF0;
                const std::size_t n = (hi == 0xC0 || hi == 0xD0) ? 1 : 2;
                if (hi == 0x90 && b.at(j + 1) > 0) {
                    ++notes;
                }
                j += n;
            }
        }
        if (tick > info.end) {
            info.end = tick;
        }
        info.names.push_back(name + " (" + std::to_string(notes) + " notes)");
        i = e;
    }
    if (info.division == 0) {
        throw std::runtime_error("division by zero (SMF division 0)");
    }
    return info;
}

std::string pyStrList(const std::vector<std::string>& v, std::size_t n) {
    std::string s = "[";
    for (std::size_t k = 0; k < v.size() && k < n; ++k) {
        s += (k ? ", '" : "'") + v[k] + "'";
    }
    return s + "]";
}

std::string join(const std::vector<std::string>& v, std::size_t from) {
    std::string s;
    for (std::size_t k = from; k < v.size(); ++k) {
        s += (k > from ? ", " : "") + v[k];
    }
    return s;
}

}  // namespace

MG_TEST_MAIN_ARGS(midi_info, int argc, char** argv) {
    for (int a = 1; a < argc; ++a) {
        const std::string file = argv[a];
        Info info;
        try {
            std::ifstream f(u8file(file), std::ios::binary);
            if (!f) {
                throw std::runtime_error("cannot open " + file);
            }
            Bytes b{std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>())};
            info = readSmf(b);
        } catch (const std::exception& e) {
            std::printf("error: %s: %s [%s]\n", file.c_str(), e.what(), "MI-001");
            std::fflush(stdout);
            return 1;
        }
        std::printf("timesig=%s\n", info.timeSigs.empty() ? "none" : info.timeSigs[0].c_str());
        std::string tempos = "[";
        for (std::size_t k = 0; k < info.tempos.size() && k < 2; ++k) {
            tempos += (k ? ", " : "") + pyFloat(info.tempos[k]);
        }
        tempos += "]";
        const double beats = std::nearbyint(static_cast<double>(info.end) / static_cast<double>(info.division));
        const std::u8string base = u8file(file).filename().u8string();
        std::printf("%s | tempo %s | time sig %s | tracks: %s | markers: %s | length %.0f beats\n",
                    std::string(base.begin(), base.end()).c_str(), tempos.c_str(),
                    pyStrList(info.timeSigs, 2).c_str(), join(info.names, 1).c_str(), join(info.markers, 0).c_str(),
                    beats);
        std::fflush(stdout);
    }
    return 0;
}
