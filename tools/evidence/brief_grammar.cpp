// MG-1874: `brief generate` and `brief check` for the F16 brief grammar version 3 (research's H1 staging file
// grammar-v3.md, sha256 6ae567c4...feafb, readable at revision 7986c1190 on research/paper). The generator draws the five
// dev-stream choices from the 32-byte dev seed by the grammar's section 3 rule (sha256 of the seed bytes and the ASCII
// label "F16-grammar|dev|<k>|<c>", the first 8 digest bytes as one big-endian number, modulo the list length) and
// writes fields F1-F9 with LF line ends; the writer adds the description. The checker applies V1-V8 of section 5; V9
// (the description against D1-D7) and the copying and artist-imitation checks stay reading checks and are never run.
// The grammar's fixed content is a constant table: only grammar v3's hash is accepted. Offline; reads one file.
#include "cli.h"
#include "files.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace mgevidence {
namespace {

constexpr const char* kGrammarSha256 = "6ae567c4efb322a88501e477e8ad2abf241af090e38b4fba807fdd59ad0feafb";
constexpr const char* kRoles = "drums, bass, piano, lead";
const std::array<const char*, 4> kF3 = {
    "role drums: track drums, channel 10, pitch range 27-87",
    "role bass: track bass, channel 1, pitch range 28-55",
    "role piano: track piano, channel 2, pitch range 48-84",
    "role lead: track lead, channel 3, pitch range 67-91",
};
struct Section { char letter; int first; int last; };
const std::vector<std::vector<Section>> kPlans = {
    {{'A', 1, 16}, {'B', 17, 32}},
    {{'A', 1, 8}, {'B', 9, 16}, {'C', 17, 32}},
    {{'A', 1, 8}, {'B', 9, 24}, {'C', 25, 32}},
    {{'A', 1, 16}, {'B', 17, 24}, {'C', 25, 32}},
};
const std::vector<std::string> kTempo = {"72", "80", "88", "96", "104", "112", "120", "128", "136"};
const std::vector<std::string> kTonic = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const std::vector<std::string> kMode = {"major", "minor"};
const std::vector<std::string> kCharacter = {"calm", "bright", "driving", "gentle", "steady", "playful",
                                             "dark", "warm", "airy", "tense", "hopeful", "restless"};
const std::array<const char*, 5> kChoiceNames = {"plan", "tempo", "tonic", "mode", "character"};

[[noreturn]] void refuse(const std::string& detail, const std::string& msg) {
    throw EvidenceError(kExitRefused, "evidence.brief." + detail, msg);
}

std::size_t listLength(const std::string& c) {
    if (c == "plan") return kPlans.size();
    if (c == "tempo") return kTempo.size();
    if (c == "tonic") return kTonic.size();
    if (c == "mode") return kMode.size();
    return kCharacter.size();
}

std::string seedBytes(const std::string& hex) {
    if (hex.size() != 64) refuse("seed", "--seed must be 64 hex digits (32 bytes)");
    std::string out;
    for (std::size_t i = 0; i < 64; i += 2) {
        const std::string pair = hex.substr(i, 2);
        if (pair.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
            refuse("seed", "--seed must be 64 hex digits (32 bytes)");
        out.push_back(static_cast<char>(std::stoi(pair, nullptr, 16)));
    }
    return out;
}

int parseK(const std::string& s) {
    if (s.size() != 1 || s[0] < '1' || s[0] > '8') refuse("k", "--k must be a dev-brief number from 1 to 8");
    return s[0] - '0';
}

struct Choice { std::string name, digest, value; std::size_t index = 0; };

// Grammar section 3, steps 1-4.
Choice draw(const std::string& seed, int k, const std::string& c) {
    Choice ch;
    ch.name = c;
    ch.digest = sha256(seed + "F16-grammar|dev|" + std::to_string(k) + "|" + c);
    const std::uint64_t first8 = std::stoull(ch.digest.substr(0, 16), nullptr, 16);
    ch.index = static_cast<std::size_t>(first8 % listLength(c));
    if (c == "plan") ch.value = "P" + std::to_string(ch.index + 1);
    else if (c == "tempo") ch.value = kTempo[ch.index];
    else if (c == "tonic") ch.value = kTonic[ch.index];
    else if (c == "mode") ch.value = kMode[ch.index];
    else ch.value = kCharacter[ch.index];
    return ch;
}

std::vector<Choice> drawAll(const std::string& seed, int k) {
    std::vector<Choice> all;
    for (const char* c : kChoiceNames) all.push_back(draw(seed, k, c));
    return all;
}

std::string sectionHead(const Section& s) {
    return std::string("section ") + s.letter + ": bars " + std::to_string(s.first) + "-" + std::to_string(s.last);
}

std::string fieldText(const std::vector<Choice>& ch) {
    std::string t = "meter: 4/4\nlength: 32 bars\n";
    for (const char* r : kF3) t += std::string(r) + "\n";
    t += "plan: " + ch[0].value + "\n";
    for (const Section& s : kPlans[ch[0].index]) t += sectionHead(s) + "; required roles: " + kRoles + "\n";
    t += "tempo: " + ch[1].value + " BPM\n";
    t += "key: " + ch[2].value + " " + ch[3].value + "\n";
    t += "character: " + ch[4].value + "\n";
    t += "initial notes: none\n";
    return t;
}

Outcome runGenerate(const Args& a) {
    const auto seedHex = a.value("seed");
    const auto kText = a.value("k");
    const auto grammar = a.value("grammar-sha256");
    if (!seedHex || !kText || !grammar)
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "brief generate needs --seed, --k and --grammar-sha256");
    if (*grammar != kGrammarSha256)
        refuse("grammar_unknown", "grammar " + *grammar + " is not grammar v3 (" + kGrammarSha256 + "); nothing written");
    const std::string seed = seedBytes(*seedHex);
    const int k = parseK(*kText);
    const auto choices = drawAll(seed, k);
    const std::string text = fieldText(choices);
    if (const auto out = a.value("out")) {
        const fs::path p = pathFromUtf8(*out);
        std::error_code ec;
        if (fs::exists(p, ec)) refuse("out_exists", "--out " + *out + " exists; nothing written");
        if (!atomicWrite(p, text)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + *out);
    }
    mg::Json r = mg::Json::object();
    r["schema"] = "mg.brief.generate/1";
    r["grammar_sha256"] = kGrammarSha256;
    r["k"] = k;
    mg::Json list = mg::Json::array();
    for (const auto& c : choices) {
        mg::Json j = mg::Json::object();
        j["name"] = c.name;
        j["digest"] = c.digest;
        j["index"] = static_cast<std::int64_t>(c.index);
        j["value"] = c.value;
        list.push(j);
    }
    r["choices"] = list;
    r["fields"] = text;
    Outcome o = Outcome::ok(r);
    o.text = text;
    return o;
}

// ---- check ----

bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }

std::string kindOf(const std::string& line) {
    for (const char* p : {"meter: ", "length: ", "plan: ", "tempo: ", "key: ", "character: ", "initial notes: ",
                          "description: "})
        if (startsWith(line, p)) return p;
    if (startsWith(line, "role ")) return "role";
    if (startsWith(line, "section ")) return "section";
    return "";
}

std::string valueAfter(const std::vector<std::string>& lines, const std::string& label, bool& found) {
    for (const auto& l : lines)
        if (startsWith(l, label)) { found = true; return l.substr(label.size()); }
    found = false;
    return {};
}

bool inList(const std::vector<std::string>& list, const std::string& v) {
    for (const auto& x : list) if (x == v) return true;
    return false;
}

// V1: the labels in order, one per line, each once (F3 four times, F5 one or more times); LF only.
bool v1(const std::string& bytes, const std::vector<std::string>& lines) {
    if (bytes.find('\r') != std::string::npos) return false;
    std::vector<std::string> kinds;
    for (const auto& l : lines) kinds.push_back(kindOf(l));
    std::vector<std::string> head = {"meter: ", "length: ", "role", "role", "role", "role", "plan: "};
    std::vector<std::string> tail = {"tempo: ", "key: ", "character: ", "initial notes: ", "description: "};
    if (kinds.size() < head.size() + 1 + tail.size()) return false;
    for (std::size_t i = 0; i < head.size(); ++i) if (kinds[i] != head[i]) return false;
    const std::size_t sections = kinds.size() - head.size() - tail.size();
    for (std::size_t i = 0; i < sections; ++i) if (kinds[head.size() + i] != "section") return false;
    for (std::size_t i = 0; i < tail.size(); ++i) if (kinds[head.size() + sections + i] != tail[i]) return false;
    return true;
}

std::vector<std::string> linesOf(const std::vector<std::string>& lines, const std::string& kind) {
    std::vector<std::string> out;
    for (const auto& l : lines) if (kindOf(l) == kind) out.push_back(l);
    return out;
}

// V8: 1 to 3 sentences (an end mark . ! ? followed by a space or the end; trailing text counts as one more) and at
// most 60 words (runs of characters between spaces).
bool v8(const std::string& d) {
    std::size_t words = 0, sentences = 0;
    bool inWord = false, pending = false;
    for (std::size_t i = 0; i < d.size(); ++i) {
        const char c = d[i];
        if (c == ' ') inWord = false;
        else if (!inWord) { inWord = true; ++words; }
        if (c == '.' || c == '!' || c == '?') {
            if (i + 1 == d.size() || d[i + 1] == ' ') { ++sentences; pending = false; continue; }
        }
        if (c != ' ') pending = true;
    }
    if (pending) ++sentences;
    return sentences >= 1 && sentences <= 3 && words <= 60;
}

Outcome runCheck(const Args& a) {
    const auto file = a.value("brief");
    if (!file) throw EvidenceError(kExitUsage, "evidence.usage.argument", "brief check needs --brief FILE");
    const auto seedHex = a.value("seed");
    const auto kText = a.value("k");
    if (seedHex.has_value() != kText.has_value())
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "brief check takes --seed and --k together");
    const auto bytes = readBytes(pathFromUtf8(*file));
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + *file);
    std::vector<std::string> lines;
    {
        std::string cur;
        for (char c : *bytes) {
            if (c == '\n') { lines.push_back(cur); cur.clear(); } else cur.push_back(c);
        }
        if (!cur.empty()) lines.push_back(cur);
    }
    std::vector<std::string> failed;
    auto rule = [&](const char* id, bool ok) { if (!ok) failed.push_back(id); };

    rule("V1", v1(*bytes, lines));
    bool f1 = false, f2 = false, f9 = false;
    const std::string meter = valueAfter(lines, "meter: ", f1);
    const std::string length = valueAfter(lines, "length: ", f2);
    const std::string notes = valueAfter(lines, "initial notes: ", f9);
    rule("V2", f1 && f2 && f9 && meter == "4/4" && length == "32 bars" && notes == "none");
    const auto roles = linesOf(lines, "role");
    bool v3ok = roles.size() == kF3.size();
    for (std::size_t i = 0; v3ok && i < roles.size(); ++i) v3ok = roles[i] == kF3[i];
    rule("V3", v3ok);
    bool fp = false;
    const std::string plan = valueAfter(lines, "plan: ", fp);
    const auto sections = linesOf(lines, "section");
    int planIndex = -1;
    for (int i = 0; i < 4; ++i) if (plan == "P" + std::to_string(i + 1)) planIndex = i;
    const std::string sep = "; required roles: ";
    bool v4ok = fp && planIndex >= 0 && sections.size() == kPlans[planIndex].size();
    for (std::size_t i = 0; v4ok && i < sections.size(); ++i)
        v4ok = sections[i].substr(0, sections[i].find(sep)) == sectionHead(kPlans[planIndex][i]);
    rule("V4", v4ok);
    bool v5ok = !sections.empty();
    for (const auto& s : sections) {
        const auto at = s.find(sep);
        if (at == std::string::npos || s.substr(at + sep.size()) != kRoles) v5ok = false;
    }
    rule("V5", v5ok);
    bool ft = false, fk = false, fc = false;
    const std::string tempo = valueAfter(lines, "tempo: ", ft);
    const std::string key = valueAfter(lines, "key: ", fk);
    const std::string character = valueAfter(lines, "character: ", fc);
    const std::string bpm = " BPM";
    const bool tempoOk = ft && tempo.size() > bpm.size() && tempo.compare(tempo.size() - bpm.size(), bpm.size(), bpm) == 0 &&
                         inList(kTempo, tempo.substr(0, tempo.size() - bpm.size()));
    const auto space = key.find(' ');
    const bool keyOk = fk && space != std::string::npos && inList(kTonic, key.substr(0, space)) &&
                       inList(kMode, key.substr(space + 1));
    rule("V6", tempoOk && keyOk && fc && inList(kCharacter, character));
    mg::Json notApplicable = mg::Json::array();
    if (seedHex) {
        const auto ch = drawAll(seedBytes(*seedHex), parseK(*kText));
        rule("V7", plan == ch[0].value && tempo == ch[1].value + " BPM" && key == ch[2].value + " " + ch[3].value &&
                       character == ch[4].value);
    } else {
        notApplicable.push("V7");
    }
    bool fd = false;
    const std::string description = valueAfter(lines, "description: ", fd);
    rule("V8", fd && v8(description));

    mg::Json r = mg::Json::object();
    r["schema"] = "mg.brief.check/1";
    r["grammar_sha256"] = kGrammarSha256;
    r["pass"] = failed.empty();
    mg::Json fl = mg::Json::array();
    for (const auto& f : failed) fl.push(f);
    r["failed"] = fl;
    mg::Json applied = mg::Json::array();
    for (const char* id : {"V1", "V2", "V3", "V4", "V5", "V6", "V7", "V8"})
        if (seedHex || std::string(id) != "V7") applied.push(id);
    r["applied"] = applied;
    r["not_applicable"] = notApplicable;
    mg::Json reading = mg::Json::array();
    for (const char* id : {"V9", "copying", "artist_imitation"}) reading.push(id);
    r["reading_checks_not_run"] = reading;
    std::string text = failed.empty() ? "brief check: PASS" : "brief check: FAIL";
    for (const auto& f : failed) text += " " + f;
    Outcome o = Outcome::ok(r);
    o.text = text + "\n";
    return o;
}

}  // namespace

std::vector<Command> briefCommands() {
    Command g;
    g.name = "brief generate";
    g.summary = "draw a dev brief's F16 fields from the dev seed by the grammar v3 sha256 rule (MG-1874)";
    g.schema = "mg.brief.generate/1";
    g.usage = "--seed HEX64 --k N --grammar-sha256 HEX [--out FILE] [--json]";
    g.valueOptions = {"seed", "k", "grammar-sha256", "out"};
    g.run = runGenerate;
    Command c;
    c.name = "brief check";
    c.summary = "apply grammar v3 rules V1-V8 to a brief; V9, copying and artist imitation stay reading checks (MG-1874)";
    c.schema = "mg.brief.check/1";
    c.usage = "--brief FILE [--seed HEX64 --k N] [--json]";
    c.valueOptions = {"brief", "seed", "k"};
    c.run = runCheck;
    return {g, c};
}

}  // namespace mgevidence
