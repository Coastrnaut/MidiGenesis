// daw-live-inventory (programme item F28 "Ableton compatibility", MG-1088 follow-up under owner decision 115).
//
//   mg_repo_check daw-live-inventory FOLDER [--template FILE.als] [--report FILE] [--expect-sets N]
//
// A read-only metadata inventory of the Ableton Live sets (.als, gzip-compressed XML) below FOLDER: the Live version
// that saved each set, its tracks, devices (built-in device tags and plug-in names), referenced library files (each
// reported verified when present on this machine, missing otherwise), MIDI mappings and tempo, and the device drift of
// every set against an optional template. Live is never started. Nothing below FOLDER is written: every file's sha256 is
// taken before and after the inventory and any change is a finding (originals unchanged), as is any new file. The report
// (--report) must lie outside FOLDER. Plug-in sound is never verified here: each plug-in is listed as "unverified".
// Exit 0 no finding; 1 findings (unreadable set, an original changed, a new file, --expect-sets differs, a template
// device missing from a set); 2 usage; 77 NOT RUN when FOLDER does not exist (private, not in git; a CTest skip).
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr int kNotRun = 77;

// ---------------------------------------------------------------- inflate (RFC 1951) and gzip (RFC 1952)

struct BitIn {
    const std::string& s;
    std::size_t pos = 0;
    std::uint32_t buf = 0;
    int cnt = 0;
    bool bad = false;
    int bits(int need) {
        std::uint32_t v = buf;
        while (cnt < need) {
            if (pos >= s.size()) { bad = true; return 0; }
            v |= static_cast<std::uint32_t>(static_cast<unsigned char>(s[pos++])) << cnt;
            cnt += 8;
        }
        buf = v >> need;
        cnt -= need;
        return static_cast<int>(v & ((1u << need) - 1));
    }
};

struct Huff {
    std::array<short, 16> count{};
    std::vector<short> symbol;
};

bool build(Huff& h, const short* lengths, int n) {
    h.count.fill(0);
    h.symbol.assign(n, 0);
    for (int i = 0; i < n; ++i) ++h.count[lengths[i]];
    if (h.count[0] == n) return true;
    int left = 1;
    for (int len = 1; len < 16; ++len) {
        left <<= 1;
        left -= h.count[len];
        if (left < 0) return false;
    }
    std::array<short, 16> offs{};
    for (int len = 1; len < 15; ++len) offs[len + 1] = static_cast<short>(offs[len] + h.count[len]);
    for (int i = 0; i < n; ++i)
        if (lengths[i]) h.symbol[offs[lengths[i]]++] = static_cast<short>(i);
    return true;
}

int decode(BitIn& in, const Huff& h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len < 16; ++len) {
        code |= in.bits(1);
        if (in.bad) return -1;
        const int count = h.count[len];
        if (code - count < first) return h.symbol[index + (code - first)];
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return -1;
}

bool inflateRaw(const std::string& src, std::size_t start, std::string& out) {
    static const short lbase[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const short lext[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static const short dbase[] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const short dext[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
    BitIn in{src};
    in.pos = start;
    auto codes = [&](const Huff& lc, const Huff& dc) {
        for (;;) {
            int sym = decode(in, lc);
            if (sym < 0) return false;
            if (sym < 256) { out.push_back(static_cast<char>(sym)); continue; }
            if (sym == 256) return true;
            sym -= 257;
            if (sym >= 29) return false;
            const int len = lbase[sym] + in.bits(lext[sym]);
            const int ds = decode(in, dc);
            if (ds < 0 || ds >= 30) return false;
            const std::size_t dist = static_cast<std::size_t>(dbase[ds] + in.bits(dext[ds]));
            if (in.bad || dist > out.size()) return false;
            for (int i = 0; i < len; ++i) out.push_back(out[out.size() - dist]);
        }
    };
    int last = 0;
    do {
        last = in.bits(1);
        const int type = in.bits(2);
        if (in.bad) return false;
        if (type == 0) {
            in.buf = 0;
            in.cnt = 0;
            if (in.pos + 4 > src.size()) return false;
            const unsigned len = static_cast<unsigned char>(src[in.pos]) | (static_cast<unsigned char>(src[in.pos + 1]) << 8);
            in.pos += 4;
            if (in.pos + len > src.size()) return false;
            out.append(src, in.pos, len);
            in.pos += len;
        } else if (type == 1) {
            static Huff lc, dc;
            static bool made = false;
            if (!made) {
                short l[288];
                for (int i = 0; i < 288; ++i) l[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
                build(lc, l, 288);
                short d[30];
                std::fill(d, d + 30, short(5));
                build(dc, d, 30);
                made = true;
            }
            if (!codes(lc, dc)) return false;
        } else if (type == 2) {
            static const short order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
            const int nlen = in.bits(5) + 257, ndist = in.bits(5) + 1, ncode = in.bits(4) + 4;
            if (in.bad || nlen > 286 || ndist > 30) return false;
            short lengths[320] = {};
            for (int i = 0; i < ncode; ++i) lengths[order[i]] = static_cast<short>(in.bits(3));
            Huff lencode, lc, dc;
            if (!build(lencode, lengths, 19)) return false;
            std::fill(lengths, lengths + 320, short(0));
            for (int i = 0; i < nlen + ndist;) {
                int sym = decode(in, lencode);
                if (sym < 0) return false;
                if (sym < 16) { lengths[i++] = static_cast<short>(sym); continue; }
                short len = 0;
                int rep = 0;
                if (sym == 16) {
                    if (i == 0) return false;
                    len = lengths[i - 1];
                    rep = 3 + in.bits(2);
                } else if (sym == 17) {
                    rep = 3 + in.bits(3);
                } else {
                    rep = 11 + in.bits(7);
                }
                if (in.bad || i + rep > nlen + ndist) return false;
                while (rep--) lengths[i++] = len;
            }
            if (!build(lc, lengths, nlen) || !build(dc, lengths + nlen, ndist)) return false;
            if (!codes(lc, dc)) return false;
        } else {
            return false;
        }
    } while (!last);
    return true;
}

// A gzip member (Live sets are one member). Returns nullopt for anything else.
std::optional<std::string> gunzip(const std::string& gz) {
    if (gz.size() < 18 || static_cast<unsigned char>(gz[0]) != 0x1f || static_cast<unsigned char>(gz[1]) != 0x8b || gz[2] != 8)
        return std::nullopt;
    const int flags = static_cast<unsigned char>(gz[3]);
    std::size_t p = 10;
    if (flags & 4) {
        if (p + 2 > gz.size()) return std::nullopt;
        p += 2 + (static_cast<unsigned char>(gz[p]) | (static_cast<unsigned char>(gz[p + 1]) << 8));
    }
    for (int f : {8, 16})
        if (flags & f) {
            while (p < gz.size() && gz[p] != 0) ++p;
            ++p;
        }
    if (flags & 2) p += 2;
    if (p >= gz.size()) return std::nullopt;
    std::string out;
    if (!inflateRaw(gz, p, out)) return std::nullopt;
    return out;
}

// ---------------------------------------------------------------- XML scanning (attribute values of named elements)

std::string attr(const std::string& tag, const std::string& name) {
    const std::string key = " " + name + "=\"";
    const auto at = tag.find(key);
    if (at == std::string::npos) return {};
    const auto start = at + key.size();
    const auto end = tag.find('"', start);
    return end == std::string::npos ? std::string() : tag.substr(start, end - start);
}

// Values of <Elem Value="..."/> inside the segment.
std::vector<std::string> values(const std::string& xml, const std::string& elem, std::size_t from = 0, std::size_t to = std::string::npos) {
    std::vector<std::string> out;
    const std::string open = "<" + elem + " ";
    for (std::size_t p = xml.find(open, from); p != std::string::npos && p < to; p = xml.find(open, p + 1)) {
        const auto end = xml.find('>', p);
        if (end == std::string::npos) break;
        out.push_back(attr(xml.substr(p, end - p), "Value"));
    }
    return out;
}

std::size_t countOf(const std::string& xml, const std::string& needle) {
    std::size_t n = 0;
    for (auto p = xml.find(needle); p != std::string::npos; p = xml.find(needle, p + 1)) ++n;
    return n;
}

struct SetInfo {
    std::string file, sha, creator;
    std::size_t midiTracks = 0, audioTracks = 0, returnTracks = 0, mappings = 0;
    std::set<std::string> devices;  // "device:<Tag>" and "plugin:<name>"
    std::vector<std::string> library;  // referenced file paths
    bool readable = false;
};

// Built-in devices: the element tags directly inside every <Devices> block.
void scanDevices(const std::string& xml, SetInfo& s) {
    for (std::size_t p = xml.find("<Devices>"); p != std::string::npos; p = xml.find("<Devices>", p + 1)) {
        int depth = 0;
        std::size_t q = p + 9;
        while (q < xml.size()) {
            const auto lt = xml.find('<', q);
            if (lt == std::string::npos) break;
            const auto gt = xml.find('>', lt);
            if (gt == std::string::npos) break;
            const bool closing = xml[lt + 1] == '/';
            const bool selfClosing = xml[gt - 1] == '/';
            if (closing) {
                if (depth == 0) break;  // </Devices>
                --depth;
            } else {
                if (depth == 0) {
                    const auto nameEnd = xml.find_first_of(" />", lt + 1);
                    s.devices.insert("device:" + xml.substr(lt + 1, nameEnd - lt - 1));
                }
                if (!selfClosing) ++depth;
            }
            q = gt + 1;
        }
    }
    for (std::size_t p = xml.find("<PluginDesc>"); p != std::string::npos; p = xml.find("<PluginDesc>", p + 1)) {
        const auto end = xml.find("</PluginDesc>", p);
        for (const char* e : {"PlugName", "Name"}) {
            const auto v = values(xml, e, p, end);
            if (!v.empty() && !v.front().empty()) {
                s.devices.insert("plugin:" + v.front());
                break;
            }
        }
    }
}

SetInfo inspectSet(const fs::path& file, const std::string& bytes) {
    SetInfo s;
    s.file = utf8(file.filename());
    s.sha = sha256Hex(bytes);
    const auto xml = gunzip(bytes);
    if (!xml) return s;
    const auto root = xml->find("<Ableton ");
    if (root == std::string::npos) return s;
    s.readable = true;
    s.creator = attr(xml->substr(root, xml->find('>', root) - root), "Creator");
    s.midiTracks = countOf(*xml, "<MidiTrack ");
    s.audioTracks = countOf(*xml, "<AudioTrack ");
    s.returnTracks = countOf(*xml, "<ReturnTrack ");
    for (std::size_t p = xml->find("<KeyMidi>"); p != std::string::npos; p = xml->find("<KeyMidi>", p + 1)) {
        const auto end = xml->find("</KeyMidi>", p);
        const auto ch = values(*xml, "Channel", p, end);
        if (!ch.empty() && ch.front() != "-1" && ch.front() != "16") ++s.mappings;
    }
    scanDevices(*xml, s);
    for (std::size_t p = xml->find("<FileRef>"); p != std::string::npos; p = xml->find("<FileRef>", p + 1)) {
        const auto end = xml->find("</FileRef>", p);
        const auto path = values(*xml, "Path", p, end);
        if (!path.empty() && !path.front().empty()) s.library.push_back(path.front());
    }
    std::sort(s.library.begin(), s.library.end());
    s.library.erase(std::unique(s.library.begin(), s.library.end()), s.library.end());
    return s;
}

std::map<std::string, std::string> hashTree(const fs::path& dir) {
    std::map<std::string, std::string> out;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (!it->is_regular_file()) continue;
        const auto text = readText(it->path());
        out[relPosix(dir, it->path())] = text ? sha256Hex(*text) : std::string("unreadable");
    }
    return out;
}

int usage() {
    std::cout << "usage: mg_repo_check daw-live-inventory FOLDER [--template FILE.als] [--report FILE] [--expect-sets N]\n";
    return kExitError;
}

int inventoryMain(const Context& ctx) {
    if (ctx.args.empty()) return usage();
    const fs::path dir = pathFromUtf8(ctx.args[0]);
    std::optional<fs::path> templ, report;
    std::int64_t expectSets = -1;
    for (std::size_t i = 1; i < ctx.args.size(); ++i) {
        if (i + 1 >= ctx.args.size()) return usage();
        const std::string& a = ctx.args[i];
        const std::string& v = ctx.args[++i];
        if (a == "--template") templ = pathFromUtf8(v);
        else if (a == "--report") report = pathFromUtf8(v);
        else if (a == "--expect-sets") {
            try { expectSets = std::stoll(v); } catch (...) { return usage(); }
        } else {
            return usage();
        }
    }
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) {
        std::cout << "daw_live_inventory: NOT RUN (Live sets not available: " << utf8(dir.filename()) << "; private, not in git)\n";
        return kNotRun;
    }
    const fs::path absDir = fs::absolute(dir);
    if (report) {
        const auto rel = fs::absolute(*report).lexically_relative(absDir);
        if (!rel.empty() && rel.native()[0] != '.') {
            std::cout << "daw_live_inventory: the report must lie outside the inventoried folder\n";
            return kExitError;
        }
    }
    const auto before = hashTree(dir);
    std::vector<std::string> findings;
    std::vector<SetInfo> sets;
    for (const auto& [rel, sha] : before) {
        if (fs::path(rel).extension() != ".als") continue;
        const auto bytes = readText(dir / pathFromUtf8(rel));
        SetInfo s = inspectSet(pathFromUtf8(rel), bytes ? *bytes : std::string());
        s.file = rel;
        if (!s.readable) findings.push_back("unreadable " + rel);
        sets.push_back(std::move(s));
    }
    std::optional<SetInfo> tpl;
    if (templ) {
        const auto bytes = readText(*templ);
        if (!bytes) return usage();
        tpl = inspectSet(*templ, *bytes);
        if (!tpl->readable) {
            std::cout << "daw_live_inventory: template unreadable\n";
            return kExitError;
        }
    }
    JsonArray rows;
    std::map<std::string, std::int64_t> versions;
    std::int64_t libVerified = 0, libMissing = 0, plugins = 0;
    for (const auto& s : sets) {
        JsonObject r;
        r["file"] = s.file;
        r["sha256"] = s.sha;
        r["readable"] = s.readable;
        if (s.readable) {
            ++versions[s.creator];
            r["creator"] = s.creator;
            r["midi_tracks"] = static_cast<std::int64_t>(s.midiTracks);
            r["audio_tracks"] = static_cast<std::int64_t>(s.audioTracks);
            r["return_tracks"] = static_cast<std::int64_t>(s.returnTracks);
            r["midi_mappings"] = static_cast<std::int64_t>(s.mappings);
            JsonArray dev, lib;
            for (const auto& d : s.devices) {
                JsonObject o;
                o["name"] = d;
                o["sound"] = d.rfind("plugin:", 0) == 0 ? "unverified" : "built-in";
                if (d.rfind("plugin:", 0) == 0) ++plugins;
                dev.push_back(Json(o));
            }
            for (const auto& l : s.library) {
                const bool present = fs::exists(pathFromUtf8(l), ec);
                present ? ++libVerified : ++libMissing;
                JsonObject o;
                o["path_sha256"] = sha256Hex(l);  // the path itself stays private
                o["status"] = present ? "verified" : "missing";
                lib.push_back(Json(o));
            }
            r["devices"] = Json(dev);
            r["library"] = Json(lib);
            if (tpl) {
                JsonArray missing, extra;
                for (const auto& d : tpl->devices)
                    if (!s.devices.count(d)) missing.push_back(d);
                for (const auto& d : s.devices)
                    if (!tpl->devices.count(d)) extra.push_back(d);
                if (!missing.empty()) findings.push_back("drift " + s.file + " lacks " + std::to_string(missing.size()) + " template device(s)");
                r["drift_missing"] = Json(missing);
                r["drift_extra"] = Json(extra);
            }
        }
        rows.push_back(Json(r));
    }
    if (expectSets >= 0 && static_cast<std::int64_t>(sets.size()) != expectSets)
        findings.push_back("expect-sets " + std::to_string(sets.size()) + " != " + std::to_string(expectSets));
    const auto after = hashTree(dir);
    for (const auto& [rel, sha] : before) {
        auto it = after.find(rel);
        if (it == after.end() || it->second != sha) findings.push_back("original-changed " + rel);
    }
    for (const auto& [rel, sha] : after)
        if (!before.count(rel)) findings.push_back("new-file " + rel);
    std::cout << "daw_live_inventory: sets " << sets.size() << ", plug-ins (sound unverified) " << plugins << ", library files verified "
              << libVerified << ", missing " << libMissing << "\n";
    for (const auto& [v, n] : versions) std::cout << "daw_live_inventory: saved by " << (v.empty() ? "(unknown)" : v) << ": " << n << "\n";
    std::cout << "daw_live_inventory: originals unchanged " << (std::none_of(findings.begin(), findings.end(), [](const std::string& f) {
                     return f.rfind("original-changed", 0) == 0 || f.rfind("new-file", 0) == 0;
                 }) ? "yes" : "no")
              << "; Live not started; no set written\n";
    if (report) {
        JsonObject rep;
        rep["schema"] = "mg.daw.live-inventory/1";
        rep["sets"] = Json(rows);
        JsonArray f;
        for (const auto& x : findings) f.push_back(x);
        rep["findings"] = Json(f);
        rep["scope"] = "metadata only; plug-in sound and host behaviour unverified; no host equivalence with REAPER assumed";
        std::ofstream(*report, std::ios::binary) << Json(rep).dump(1) << "\n";
    }
    for (const auto& f : findings) std::cout << "FINDING " << f << "\n";
    if (!findings.empty()) return kExitDefects;
    std::cout << "daw_live_inventory: OK\n";
    return kExitOk;
}

// ---------------------------------------------------------------- planted cases

// A gzip member with stored (uncompressed) deflate blocks.
std::string gzipStored(const std::string& data) {
    std::string g("\x1f\x8b\x08\x00\x00\x00\x00\x00\x00\xff", 10);
    std::size_t p = 0;
    do {
        const std::size_t n = std::min<std::size_t>(65535, data.size() - p);
        const bool last = p + n == data.size();
        g.push_back(static_cast<char>(last ? 1 : 0));
        g.push_back(static_cast<char>(n & 0xff));
        g.push_back(static_cast<char>(n >> 8));
        g.push_back(static_cast<char>(~n & 0xff));
        g.push_back(static_cast<char>((~n >> 8) & 0xff));
        g.append(data, p, n);
        p += n;
    } while (p < data.size());
    g.append(8, '\0');  // CRC and size are not checked by this reader
    return g;
}

std::string setXml(const std::string& creator, const std::string& plugin, bool withEq) {
    return R"(<?xml version="1.0" encoding="UTF-8"?><Ableton MajorVersion="5" Creator=")" + creator +
           R"("><LiveSet><Tracks><MidiTrack Id="1"><DeviceChain><Devices>)" + (withEq ? std::string("<Eq8 Id=\"2\"><On/></Eq8>") : std::string()) +
           R"(<PluginDevice Id="3"><PluginDesc><VstPluginInfo><PlugName Value=")" + plugin +
           R"("/></VstPluginInfo></PluginDesc></PluginDevice></Devices></DeviceChain><KeyMidi><Channel Value="0"/></KeyMidi></MidiTrack><AudioTrack Id="4"/></Tracks>)"
           R"(<FileRef><Path Value="C:/no/such/sample.wav"/></FileRef></LiveSet></Ableton>)";
}

void inventorySelfTest(Cases& c, const Context& base) {
    // The fixed-Huffman block of "hello hello hello" (zlib level 9, raw deflate: cb48cdc9c957c8409000) inflates exactly.
    {
        const unsigned char raw[] = {0xcb, 0x48, 0xcd, 0xc9, 0xc9, 0x57, 0xc8, 0x40, 0x90, 0x00};
        std::string out;
        c.expect("inflate-fixed", inflateRaw(std::string(reinterpret_cast<const char*>(raw), sizeof raw), 0, out) && out == "hello hello hello",
                 "fixed Huffman block");
        out.clear();
        c.expect("inflate-bad", !inflateRaw(std::string("\x07", 1), 0, out), "reserved block type refused");
    }
    auto run = [&](const fs::path& dir, std::vector<std::string> extra = {}) {
        Context ctx = base;
        ctx.args = {utf8(dir)};
        ctx.args.insert(ctx.args.end(), extra.begin(), extra.end());
        return runCaptured(inventoryMain, ctx);
    };
    TempTree t("daw_live_inv");
    t.write("sets/01 Song.als", gzipStored(setXml("Ableton Live 12.4.16", "Kontakt 8", true)));
    t.write("sets/02 Song.als", gzipStored(setXml("Ableton Live 12.4.16", "Kontakt 8", false)));
    t.write("tpl/Album template.als", gzipStored(setXml("Ableton Live 12.4.16", "Kontakt 8", true)));
    {
        const auto o = run(t.root() / "sets", {"--expect-sets", "2", "--report", utf8(t.root() / "report.json")});
        c.expect("ok", o.exit == 0 && o.contains("daw_live_inventory: OK") && o.contains("saved by Ableton Live 12.4.16: 2") &&
                           o.contains("sets 2, plug-ins (sound unverified) 2, library files verified 0, missing 2") &&
                           o.contains("originals unchanged yes"),
                 "two readable sets");
        const auto rep = readText(t.root() / "report.json");
        c.expect("report", rep && rep->find("\"unverified\"") != std::string::npos && rep->find("C:/no/such") == std::string::npos &&
                               rep->find("\"midi_mappings\": 1") != std::string::npos,
                 "report lists unverified plug-ins and hashes library paths");
    }
    c.expect("expect-sets", run(t.root() / "sets", {"--expect-sets", "15"}).contains("FINDING expect-sets 2 != 15"), "set count pinned");
    c.expect("drift", run(t.root() / "sets", {"--template", utf8(t.root() / "tpl" / "Album template.als")})
                          .contains("FINDING drift 02 Song.als lacks 1 template device(s)"),
             "a set without a template device drifts");
    c.expect("report-inside", run(t.root() / "sets", {"--report", utf8(t.root() / "sets" / "r.json")}).exit == kExitError,
             "a report inside the folder is refused");
    t.write("sets/03 Bad.als", "not gzip");
    c.expect("unreadable", run(t.root() / "sets").contains("FINDING unreadable 03 Bad.als"), "unreadable set");
    c.expect("not-run", run(t.root() / "missing").exit == kNotRun, "missing folder is NOT RUN");
}

}  // namespace

MG_REPO_CHECK(daw_live_inventory, "daw-live-inventory",
              "read-only metadata inventory of Ableton Live sets; originals unchanged (F28)", inventoryMain, inventorySelfTest);

}  // namespace mg::repo_check
