// midigenesis factory (MG-3653, owner decision 195): brief | pool | check-pool. Builds factory briefs from a typed
// request and a seed, writes seeded brief pools and checks them. Offline: no model call, no network.
// Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation. Contract: specs/3653-mg-3653-factory-brief/contracts/cli.md.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_from_cell.h"
#include "midigenesis/orchestration/factory_notes.h"
#include "midigenesis/orchestration/factory_picks.h"
#include "midigenesis/orchestration/factory_prompt.h"
#include "midigenesis/orchestration/factory_record.h"
#include "command_usage.h"
#include "option_table.h"

using namespace mg;

namespace {

constexpr std::size_t kMaxFactoryFileBytes = 16u * 1024u * 1024u;

void writeUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis factory brief --profile ID --seed S [--title T] [--tempo N] [--metre A/B] [--swing N]\n"
                 "        [--scale \"TONIC MODE\"] [--family F] [--front L,L[,L,L]] [--grid \"...\"]\n"
                 "        [--hook \"LANE:NOTE/STEPS,...^TOP\"] [--form \"DENSITY:NAME=BARS,...\"] [--surprise T] [--ending T]\n"
                 "        [--out FILE.json]\n"
                 "  midigenesis factory pool --profile ID --count N --seed S --out POOL.json\n"
                 "  midigenesis factory check-pool POOL.json\n"
                 "  midigenesis factory import POOL.tsv --profile ID --out POOL.json\n"
                 "  midigenesis factory sheets [--set fresh|legacy|harness|all | --show NAME]\n"
                 "  midigenesis factory prompt --sheet ID@VER|FILE.json --brief BRIEF.json|POOL.json [--number N] [--out-dir DIR]\n"
                 "        [--x1-brief-sha256 HEX [--sent-brief FILE] [--x1-twist 0-3]]\n"
                 "  midigenesis factory record init DIR --header FILE.json\n"
                 "  midigenesis factory record event DIR --kind K --author-kind person|tool|agent --author NAME\n"
                 "        [--author-version V] [--session ID] [--reason TEXT] [--file REL]... [--data FILE.json | --attempt ATTEMPT.json]\n"
                 "  midigenesis factory record from-cell --run RUN --cell N --song DIR [--pool POOL.json] [--sent-briefs FILE] [--gate-ref TEXT]\n"
                 "  midigenesis factory record check DIR [--study]\n"
                 "  midigenesis factory record show DIR\n"
                 "  midigenesis factory rebuild DIR --chart REL --midi REL --dialect funk|industrial --builder ID\n"
                 "        --author-kind K --author NAME [--author-version V] [--session S] --reason TEXT [--credit TEXT]\n"
                 "  midigenesis factory decision add RUN --rule R --value V --author-kind K --author NAME\n"
                 "        [--author-version V] [--session S] --reason TEXT [--ref TEXT]\n"
                 "  midigenesis factory decision check|show RUN\n"
                 "  midigenesis factory notes write|check|show DIR\n"
                 "  midigenesis factory pick RUN [--count N]\n";
}
// A usage error: the usage on stderr, exit 2.
int factoryUsage() {
    writeUsage(std::cerr);
    return 2;
}
// Asked for with --help or -h: no error, so the usage goes to stdout with exit 0.
int factoryHelp() {
    writeUsage(std::cout);
    return 0;
}

int factoryFail(int code, const std::string& id, const std::string& msg) {
    std::cerr << "error: [" << id << "] " << msg << "\n";
    return code;
}

bool wholeNumber(const std::string& s, std::uint64_t& out) {
    if (s.empty() || s.size() > 20 || s.find_first_not_of("0123456789") != std::string::npos) return false;
    try {
        out = std::stoull(s);
    } catch (...) {
        return false;
    }
    return true;
}

bool smallInt(const std::string& s, int& out) {
    std::uint64_t v = 0;
    if (!wholeNumber(s, v) || v > 100000) return false;
    out = static_cast<int>(v);
    return true;
}

int writeNew(const std::string& path, const std::string& text) {
    std::error_code ec;
    if (std::filesystem::exists(path, ec)) return factoryFail(5, "factory.exists", path + " exists; it is never overwritten");
    auto st = midi::writeFileAtomic(path, std::vector<std::uint8_t>(text.begin(), text.end()));
    if (!st) return factoryFail(3, "cli.io", st.error().message);
    return 0;
}

int cmdBrief(const cli::ParsedOptions& o) {
    if (!o.values.count("profile") || !o.values.count("seed")) return factoryUsage();
    factory::BriefRequest q;
    q.profile = o.values.at("profile");
    if (!wholeNumber(o.values.at("seed"), q.seed)) return factoryFail(2, "cli.usage", "--seed must be an unsigned 64-bit number");
    auto get = [&](const char* k) -> std::optional<std::string> {
        auto it = o.values.find(k);
        return it == o.values.end() ? std::nullopt : std::optional<std::string>(it->second);
    };
    q.title = get("title");
    q.metre = get("metre");
    q.family = get("family");
    q.riffGrid = get("grid");
    q.surprise = get("surprise");
    q.ending = get("ending");
    for (const char* k : {"tempo", "swing"}) {
        if (auto v = get(k)) {
            int n = 0;
            if (!smallInt(*v, n)) return factoryFail(5, "factory.brief_range", std::string(k) + ": '" + *v + "' is not a whole number");
            (std::string(k) == "tempo" ? q.tempo : q.swing) = n;
        }
    }
    if (auto v = get("scale")) {
        const auto sp = v->find(' ');
        if (sp == std::string::npos) return factoryFail(5, "factory.brief_range", "scale: write \"TONIC MODE\"");
        q.tonic = v->substr(0, sp);
        q.mode = v->substr(sp + 1);
    }
    if (auto v = get("front")) {
        std::vector<std::string> lanes;
        std::stringstream ss(*v);
        for (std::string l; std::getline(ss, l, ',');) lanes.push_back(l);
        q.frontLanes = lanes;
    }
    if (auto v = get("hook")) {
        auto h = factory::parseHook(*v);
        if (!h) return factoryFail(5, h.error().code, h.error().message);
        q.hook = h.value();
    }
    if (auto v = get("form")) {
        auto f = factory::parseForm(*v);
        if (!f) return factoryFail(5, f.error().code, f.error().message);
        q.form = f.value();
    }
    auto b = factory::buildBrief(q);
    if (!b) return factoryFail(5, b.error().code, b.error().message);
    const std::string text = factory::briefToJson(b.value()).dump() + "\n";
    if (auto out = get("out")) {
        if (int rc = writeNew(*out, text)) return rc;
        std::cout << "brief: " << b.value().title << ", sha256 " << b.value().sha256 << ", " << *out << "\n";
        return 0;
    }
    std::cout << text;
    return 0;
}

int cmdPool(const cli::ParsedOptions& o) {
    for (const char* k : {"profile", "count", "seed", "out"})
        if (!o.values.count(k)) return factoryUsage();
    std::uint64_t seed = 0, count = 0;
    if (!wholeNumber(o.values.at("seed"), seed)) return factoryFail(2, "cli.usage", "--seed must be an unsigned 64-bit number");
    if (!wholeNumber(o.values.at("count"), count) || count < 1 || count > static_cast<std::uint64_t>(factory::kMaxPoolCount))
        return factoryFail(2, "cli.usage", "--count must be 1-1000");
    const std::string out = o.values.at("out");
    std::error_code ec;
    if (std::filesystem::exists(out, ec)) return factoryFail(5, "factory.exists", out + " exists; it is never overwritten");
    auto p = factory::makePool(o.values.at("profile"), static_cast<int>(count), seed);
    if (!p) return factoryFail(5, p.error().code, p.error().message);
    if (int rc = writeNew(out, factory::poolToJson(p.value()).dump(1) + "\n")) return rc;
    std::cout << "pool: " << p.value().briefs.size() << " briefs, sha256 " << p.value().sha256 << ", " << out << "\n";
    return 0;
}

bool readSmall(const std::string& path, std::string& text, int& rc) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        rc = factoryFail(3, "cli.io", "cannot read " + path);
        return false;
    }
    in.seekg(0, std::ios::end);
    const auto size = in.tellg();
    if (size < 0 || static_cast<std::size_t>(size) > kMaxFactoryFileBytes) {
        rc = factoryFail(3, "cli.io", path + " is over 16 MiB");
        return false;
    }
    in.seekg(0, std::ios::beg);
    std::ostringstream ss;
    ss << in.rdbuf();
    text = ss.str();
    return true;
}

int cmdImport(const cli::ParsedOptions& o) {
    if (o.positional.size() != 1 || !o.values.count("profile") || !o.values.count("out")) return factoryUsage();
    std::string text;
    int rc = 0;
    if (!readSmall(o.positional[0], text, rc)) return rc;
    const std::string out = o.values.at("out");
    std::error_code ec;
    if (std::filesystem::exists(out, ec)) return factoryFail(5, "factory.exists", out + " exists; it is never overwritten");
    auto p = factory::importPool(text, o.values.at("profile"));
    if (!p) return factoryFail(5, p.error().code, p.error().message);
    if (int w = writeNew(out, factory::poolToJson(p.value()).dump(1) + "\n")) return w;
    std::cout << "import: " << p.value().briefs.size() << " briefs, sha256 " << p.value().sha256 << ", " << out << "\n";
    return 0;
}

int cmdCheckPool(const cli::ParsedOptions& o) {
    if (o.positional.size() != 1) return factoryUsage();
    const std::string path = o.positional[0];
    std::ifstream in(path, std::ios::binary);
    if (!in) return factoryFail(3, "cli.io", "cannot read " + path);
    in.seekg(0, std::ios::end);
    const auto size = in.tellg();
    if (size < 0 || static_cast<std::size_t>(size) > kMaxFactoryFileBytes) return factoryFail(3, "cli.io", path + " is over 16 MiB");
    in.seekg(0, std::ios::beg);
    std::ostringstream ss;
    ss << in.rdbuf();
    auto j = Json::parse(ss.str());
    if (!j) return factoryFail(4, "cli.parse", path + ": " + j.error().message);
    const auto problems = factory::checkPool(j.value());
    for (const auto& p : problems) std::cout << "brief " << p.number << ": " << p.code << ": " << p.detail << "\n";
    const std::size_t n = j.value()["briefs"].isArray() ? j.value()["briefs"].size() : 0;
    std::cout << "check-pool: " << n << " briefs, " << problems.size() << " problems (" << factory::kNameGuardVersion << ")\n";
    return problems.empty() ? 0 : 5;
}

int cmdSheets(const cli::ParsedOptions& o) {
    if (o.values.count("show")) {  // MG-3654 amendment 006: one sheet as its canonical JSON (with sha256), to pin or edit
        if (o.values.count("set")) return factoryFail(2, "cli.usage", "--show names one sheet; it takes no --set");
        auto s = factory::findSheet(o.values.at("show"));
        if (!s) return factoryFail(5, s.error().code, s.error().message);
        std::cout << factory::sheetToJson(s.value()).dump() << "\n";
        return 0;
    }
    const auto set = factory::sheetSet(o.values.count("set") ? o.values.at("set") : std::string("fresh"));
    if (!set) return factoryFail(2, set.error().code, set.error().message);
    for (const auto& s : set.value())
        std::cout << s.name() << "  " << s.dialect << "  chart " << s.chartVersion << "  " << s.placement << "  "
                  << factory::sheetHash(s) << "\n";
    return 0;
}

// Reads a JSON file (at most 16 MiB): 0 and `out` set, or the exit code already reported.
int readJson(const std::string& path, Json& out) {
    std::string text;
    int rc = 0;
    if (!readSmall(path, text, rc)) return rc;
    auto j = Json::parse(text);
    if (!j) return factoryFail(4, "cli.parse", path + ": " + j.error().message);
    out = j.value();
    return 0;
}

int cmdPrompt(const cli::ParsedOptions& o) {
    if (!o.positional.empty() || !o.values.count("sheet") || !o.values.count("brief")) return factoryUsage();
    const std::string sheetArg = o.values.at("sheet");
    factory::PromptSheet sheet;
    if (sheetArg.size() > 5 && sheetArg.substr(sheetArg.size() - 5) == ".json") {
        Json j;
        if (int rc = readJson(sheetArg, j)) return rc;
        auto s = factory::sheetFromJson(j);
        if (!s) return factoryFail(5, s.error().code, s.error().message);
        sheet = s.value();
    } else {
        auto s = factory::findSheet(sheetArg);
        if (!s) return factoryFail(5, s.error().code, s.error().message);
        sheet = s.value();
    }
    Json bj;
    if (int rc = readJson(o.values.at("brief"), bj)) return rc;
    if (bj["schema"].asString() == factory::kPoolSchema) {
        if (!o.values.count("number")) return factoryFail(2, "cli.usage", "a pool needs --number N");
        int n = 0;
        if (!smallInt(o.values.at("number"), n) || n < 1 || static_cast<std::size_t>(n) > (bj["briefs"].isArray() ? bj["briefs"].size() : 0))
            return factoryFail(2, "cli.usage", "--number is not a brief of the pool");
        bj = Json::parse(bj["briefs"].asArray()[static_cast<std::size_t>(n - 1)].dump()).value();
    }
    auto b = factory::briefFromJson(bj);
    if (!b) return factoryFail(5, "factory.brief_range", b.error().message);
    auto problems = factory::rangeProblems(b.value());
    for (auto& p : factory::nameProblems(b.value())) problems.push_back(p);
    if (!problems.empty()) return factoryFail(5, "factory.brief_range", problems.front());
    if (b.value().sha256 != factory::briefHash(b.value()))
        return factoryFail(5, "factory.brief_range", "the brief's sha256 does not match its fields");
    // MG-3654 amendment 004, X1: the continuity re-assembly takes the brief as it was sent (or, without --sent-brief,
    // the regenerated brief minus its final LF), refused unless it hashes to the recorded per-song hash.
    Result<factory::AssembledPrompt> a = Result<factory::AssembledPrompt>::fail("cli.usage", "");
    if (o.values.count("x1-brief-sha256")) {
        factory::ContinuityBrief x1;
        x1.recordedSha256 = o.values.at("x1-brief-sha256");
        if (o.values.count("x1-twist")) {
            const std::string& t = o.values.at("x1-twist");
            if (t.size() != 1 || t[0] < '0' || t[0] > '3') return factoryFail(2, "cli.usage", "--x1-twist is 0, 1, 2 or 3");
            x1.twist = t[0] - '0';
        }
        if (o.values.count("sent-brief")) {
            int rc = 0;
            if (!readSmall(o.values.at("sent-brief"), x1.text, rc)) return rc;
            x1.sent = true;
        } else {
            auto old = b.value();
            old.tempoText = 1;  // MG-4204: the harness sent the felt tempo only
            x1.text = factory::briefBlock(old);
            if (!x1.text.empty() && x1.text.back() == '\n') x1.text.pop_back();
        }
        a = factory::assembleContinuity(sheet, b.value(), x1);
    } else {
        if (o.values.count("sent-brief") || o.values.count("x1-twist"))
            return factoryFail(2, "cli.usage", "--sent-brief and --x1-twist need --x1-brief-sha256");
        a = factory::assemblePrompt(sheet, b.value());
    }
    if (!a) return factoryFail(5, a.error().code, a.error().message);
    const std::string manifest = a.value().manifest.dump(1) + "\n";
    if (o.values.count("out-dir")) {
        namespace fs = std::filesystem;
        const fs::path dir = o.values.at("out-dir");
        std::error_code ec;
        if (fs::exists(dir, ec) && !fs::is_empty(dir, ec))
            return factoryFail(5, "factory.exists", dir.string() + " is not empty; nothing is overwritten");
        fs::create_directories(dir, ec);
        if (ec) return factoryFail(3, "cli.io", "cannot create " + dir.string());
        if (int rc = writeNew((dir / "system.txt").string(), a.value().system)) return rc;
        if (int rc = writeNew((dir / "user.txt").string(), a.value().user)) return rc;
        if (int rc = writeNew((dir / "prompt.json").string(), manifest)) return rc;
    }
    std::cout << manifest;
    return 0;
}

// MG-3771: a replied run cell becomes a song record (header, send and result events) without hand assembly.
int cmdFromCell(const std::vector<std::string>& args) {
    cli::OptionTable t;
    t.valued = {"run", "cell", "song", "pool", "sent-briefs", "gate-ref"};
    const auto o = cli::parseOptions(args, 4, t, "factory record from-cell");
    if (o.help) return factoryHelp();
    if (!o.error.empty()) return factoryFail(2, "cli.usage", o.error);
    if (!o.positional.empty() || !o.values.count("run") || !o.values.count("cell") || !o.values.count("song")) return factoryUsage();
    factory::FromCellInput in;
    in.runDir = o.values.at("run");
    in.songDir = o.values.at("song");
    if (!smallInt(o.values.at("cell"), in.cell) || in.cell < 1) return factoryFail(2, "cli.usage", "--cell is a whole number from 1");
    if (o.values.count("pool")) in.poolPath = o.values.at("pool");
    if (o.values.count("sent-briefs")) {
        in.sentBriefsPath = o.values.at("sent-briefs");
        if (in.sentBriefsPath.empty()) return factoryFail(2, "cli.usage", "--sent-briefs names the plan's list of stored briefs");
    }
    if (o.values.count("gate-ref")) {
        in.gateRef = o.values.at("gate-ref");
        if (in.gateRef.empty() || in.gateRef.size() > 200 || in.gateRef.find_first_of("\r\n") != std::string::npos)
            return factoryFail(2, "cli.usage", "--gate-ref is 1..200 characters on one line");
    }
    auto r = factory::recordFromCell(in);
    if (!r) {
        const std::string& c = r.error().code;
        return factoryFail(c == "cli.parse" ? 4 : (c == "cli.io" || c.rfind("io.", 0) == 0) ? 3 : 5, c, r.error().message);
    }
    std::cout << "from-cell: cell " << in.cell << " attempt " << r.value().attempt << " header " << r.value().headerSha256 << " fallbacks "
              << r.value().fallbacks.size() << "\n";
    for (const auto& [field, source] : r.value().fallbacks) std::cout << "fallback " << field << ": " << source << "\n";
    for (const auto& w : r.value().warnings) std::cerr << "warning: " << w << "\n";  // MG-3912
    return 0;
}

int cmdRecord(const std::vector<std::string>& args) {
    if (args.size() < 5) return factoryUsage();
    const std::string action = args[3];
    if (action == "from-cell") return cmdFromCell(args);
    cli::OptionTable t;
    if (action == "init") t.valued = {"header"};
    else if (action == "event") {
        t.valued = {"kind", "author-kind", "author", "author-version", "session", "reason", "file", "data", "attempt"};
        t.repeatable = {"file"};  // MG-1646: --file is documented as repeatable
    }
    else if (action == "check") t.flags = {"study"};
    else if (action == "show") t.valued = {};
    else return factoryUsage();
    // --file may repeat: collect every occurrence before the table parse keeps the last.
    std::vector<std::string> files;
    for (std::size_t i = 4; i + 1 < args.size(); ++i)
        if (args[i] == "--file") files.push_back(args[i + 1]);
    const auto o = cli::parseOptions(args, 4, t, "factory record " + action);
    if (o.help) return factoryHelp();
    if (!o.error.empty()) return factoryFail(2, "cli.usage", o.error);
    if (o.positional.size() != 1) return factoryUsage();
    const std::string dir = o.positional[0];
    if (action == "init") {
        if (!o.values.count("header")) return factoryUsage();
        Json h;
        if (int rc = readJson(o.values.at("header"), h)) return rc;
        auto r = factory::writeHeader(dir, h);
        if (!r) return factoryFail(r.error().code.rfind("io.", 0) == 0 ? 3 : 5, r.error().code, r.error().message);
        std::cout << "record: " << r.value() << "\n";
        return 0;
    }
    if (action == "event") {
        for (const char* k : {"kind", "author-kind", "author"})
            if (!o.values.count(k)) return factoryUsage();
        factory::EventInput in;
        in.kind = o.values.at("kind");
        in.authorKind = o.values.at("author-kind");
        in.author = o.values.at("author");
        if (o.values.count("author-version")) in.authorVersion = o.values.at("author-version");
        if (o.values.count("session")) in.session = o.values.at("session");
        if (o.values.count("reason")) in.reason = o.values.at("reason");
        in.files = files;
        if (o.values.count("attempt")) {  // MG-3689: a result from the runner's attempt record
            if (in.kind != "result" || o.values.count("data")) return factoryFail(2, "cli.usage", "--attempt goes with --kind result and without --data");
            Json header, attempt;
            if (int rc = readJson((std::filesystem::path(dir) / factory::kRecordFile).string(), header)) return rc;
            if (header["schema"].asString() != factory::kSongSchemaV2)
                return factoryFail(2, "cli.usage", "--attempt needs a mg.factory.song/2 record");
            std::string bytes;
            int rc = 0;
            if (!readSmall(o.values.at("attempt"), bytes, rc)) return rc;
            auto parsed = Json::parse(bytes);
            if (!parsed) return factoryFail(4, "cli.parse", o.values.at("attempt") + ": " + parsed.error().message);
            attempt = ai::factory::withAcceptedJoin(pathFromUtf8(o.values.at("attempt")).parent_path(), parsed.value());  // MG-3912
            std::vector<std::pair<std::string, std::string>> named;
            for (const auto& f : files) {
                std::ifstream fin(std::filesystem::path(dir) / std::filesystem::path(f), std::ios::binary);
                if (fin) named.emplace_back(f, sha256Hex(std::string(std::istreambuf_iterator<char>(fin), {})));
            }
            auto d = factory::resultFromAttempt(header, attempt, named, sha256Hex(bytes));
            if (!d) return factoryFail(5, d.error().code, d.error().message + ai::factory::storedAnswerHint(pathFromUtf8(o.values.at("attempt")).parent_path()));
            in.data = d.value();
            // MG-3912: a joined song is imported with a warning that names the line and who accepted the join
            if (auto text = mg::ai::factory::songText(mg::pathFromUtf8(o.values.at("attempt")).parent_path(), attempt); text.ok())
                for (const auto& w : text.value().warnings) std::cerr << "warning: " << w << "\n";
        } else if (o.values.count("data")) {
            if (int rc = readJson(o.values.at("data"), in.data)) return rc;
        }
        auto e = factory::appendEvent(dir, in);
        if (!e) return factoryFail(e.error().code.rfind("io.", 0) == 0 ? 3 : 5, e.error().code, e.error().message);
        std::cout << "event " << e.value()["seq"].asInt() << ": " << in.kind << " " << e.value()["sha256"].asString() << "\n";
        return 0;
    }
    const auto c = factory::checkRecord(dir, o.flags.count("study") > 0);
    for (const auto& f : c.flags) std::cout << "flag " << f.code << ": " << f.detail << "\n";  // MG-3689
    if (action == "check") {
        for (const auto& p : c.problems) std::cout << "record " << p.code << ": " << p.detail << "\n";
        std::cout << "check: " << c.events << " events, " << c.problems.size() << " problems, state " << c.state << "\n";
        return c.problems.empty() ? 0 : 5;
    }
    std::cout << "state " << c.state << "\n";
    std::ifstream in(std::filesystem::path(dir) / factory::kEventsFile, std::ios::binary);
    for (std::string line; std::getline(in, line);) {
        auto e = Json::parse(line);
        if (!e) continue;
        const Json& v = e.value();
        std::cout << v["seq"].asInt() << " " << v["kind"].asString() << " " << v["author"]["kind"].asString() << ":"
                  << v["author"]["name"].asString();
        for (const auto& f : v["files"].asArray()) std::cout << " " << f["path"].asString();
        std::cout << "\n";
    }
    std::cout << "head " << c.head << "\n";
    return c.problems.empty() ? 0 : 5;
}

// MG-3672: the author options shared by rebuild and decision add.
factory::EventInput authorOf(const cli::ParsedOptions& o) {
    factory::EventInput in;
    in.authorKind = o.values.at("author-kind");
    in.author = o.values.at("author");
    if (o.values.count("author-version")) in.authorVersion = o.values.at("author-version");
    if (o.values.count("session")) in.session = o.values.at("session");
    if (o.values.count("reason")) in.reason = o.values.at("reason");
    return in;
}

int refusal(const Error& e) { return factoryFail(e.code.rfind("io.", 0) == 0 ? 3 : 5, e.code, e.message); }

int cmdRebuild(const std::vector<std::string>& args) {
    cli::OptionTable t;
    t.valued = {"chart", "midi", "dialect", "builder", "author-kind", "author", "author-version", "session", "reason", "credit"};
    const auto o = cli::parseOptions(args, 3, t, "factory rebuild");
    if (o.help) return factoryHelp();
    if (!o.error.empty()) return factoryFail(2, "cli.usage", o.error);
    if (o.positional.size() != 1) return factoryUsage();
    for (const char* k : {"chart", "midi", "dialect", "builder", "author-kind", "author", "reason"})
        if (!o.values.count(k)) return factoryUsage();
    factory::RebuildInput in;
    in.chart = o.values.at("chart");
    in.midi = o.values.at("midi");
    in.dialect = o.values.at("dialect");
    in.builder = o.values.at("builder");
    if (o.values.count("credit")) in.credit = o.values.at("credit");
    in.event = authorOf(o);
    auto r = factory::rebuildMidi(o.positional[0], in);
    if (!r) return refusal(r.error());
    for (const auto& row : r.value().filledRows) std::cerr << "warning " << row << "\n";  // MG-4253
    for (const auto& u : r.value().unplayed) std::cerr << "note " << u << "\n";           // MG-4188: a note, never a warning
    std::cout << "rebuild: " << in.midi << " " << (r.value().changed ? "changed" : "unchanged") << " " << r.value().after
              << " event " << r.value().event["seq"].asInt() << "\n";
    return 0;
}

int cmdDecision(const std::vector<std::string>& args) {
    if (args.size() < 5) return factoryUsage();
    const std::string action = args[3];
    cli::OptionTable t;
    if (action == "add") t.valued = {"rule", "value", "author-kind", "author", "author-version", "session", "reason", "ref"};
    else if (action != "check" && action != "show") return factoryUsage();
    const auto o = cli::parseOptions(args, 4, t, "factory decision " + action);
    if (o.help) return factoryHelp();
    if (!o.error.empty()) return factoryFail(2, "cli.usage", o.error);
    if (o.positional.size() != 1) return factoryUsage();
    const std::string run = o.positional[0];
    if (action == "add") {
        for (const char* k : {"rule", "value", "author-kind", "author", "reason"})
            if (!o.values.count(k)) return factoryUsage();
        auto in = authorOf(o);
        in.data["rule"] = o.values.at("rule");
        in.data["value"] = o.values.at("value");
        if (o.values.count("ref")) in.data["ref"] = o.values.at("ref");
        auto e = factory::appendDecision(run, in);
        if (!e) return refusal(e.error());
        std::cout << "decision " << e.value()["seq"].asInt() << ": " << o.values.at("rule") << " " << e.value()["sha256"].asString() << "\n";
        return 0;
    }
    const auto c = factory::checkDecisions(run);
    if (action == "check") {
        for (const auto& p : c.problems) std::cout << "record " << p.code << ": " << p.detail << "\n";
        std::cout << "check: " << c.events << " decisions, " << c.problems.size() << " problems\n";
        return c.problems.empty() ? 0 : 5;
    }
    std::ifstream in(std::filesystem::path(run) / factory::kDecisionsFile, std::ios::binary);
    for (std::string line; std::getline(in, line);) {
        auto e = Json::parse(line);
        if (!e) continue;
        const Json& v = e.value();
        std::cout << v["seq"].asInt() << " " << v["data"]["rule"].asString() << " = " << v["data"]["value"].dump() << " by "
                  << v["author"]["name"].asString() << ": " << v["reason"].asString() << "\n";
    }
    std::cout << "head " << c.head << "\n";
    return c.problems.empty() ? 0 : 5;
}

// MG-3663: notes.txt from the record (write), its staleness check (check) and a preview (show).
int cmdNotes(const std::vector<std::string>& args) {
    if (args.size() != 5) return factoryUsage();
    const std::string action = args[3], dir = args[4];
    if (dir.rfind("--", 0) == 0) return factoryUsage();
    auto exitOf = [](const std::string& code) { return code.rfind("io.", 0) == 0 ? 3 : 5; };
    if (action == "write") {
        auto r = factory::writeNotes(dir);
        if (!r) return factoryFail(exitOf(r.error().code), r.error().code, r.error().message);
        std::cout << "notes: " << r.value() << "\n";
        return 0;
    }
    if (action == "check") {
        auto s = factory::checkNotes(dir);
        if (!s) return factoryFail(exitOf(s.error().code), s.error().code, s.error().message);
        std::cout << "notes: current\n";
        return 0;
    }
    if (action == "show") {
        auto r = factory::renderNotes(dir);
        if (!r) return factoryFail(exitOf(r.error().code), r.error().code, r.error().message);
        std::cout << r.value();
        return 0;
    }
    return factoryUsage();
}

// MG-3664: the listen-first picks of a run folder ("0 Play first").
int cmdPick(const std::vector<std::string>& args) {
    if (args.size() != 4 && args.size() != 6) return factoryUsage();
    const std::string run = args[3];
    if (run.rfind("--", 0) == 0) return factoryUsage();
    int count = factory::kDefaultPickCount;
    if (args.size() == 6) {
        if (args[4] != "--count") return factoryUsage();
        try {
            std::size_t used = 0;
            count = std::stoi(args[5], &used);
            if (used != args[5].size()) return factoryUsage();
        } catch (...) {
            return factoryUsage();
        }
    }
    std::string note;
    auto r = factory::pickPlayFirst(run, count, &note);
    if (!note.empty()) std::cerr << "note: " << note << "\n";
    if (!r) return factoryFail(r.error().code.rfind("io.", 0) == 0 ? 3 : 5, r.error().code, r.error().message);
    const Json& doc = r.value();
    for (const auto& p : doc["picks"].asArray()) {
        const auto n = p["order"].asInt();
        std::cout << (n < 10 ? "0" : "") << n << " cell " << p["cell"].asInt() << " dir " << p["dir"].asString() << "\n";
    }
    std::cout << "picked " << doc["picked"].asInt() << " of " << doc["candidates"].size() << " delivered\n";
    return 0;
}

}  // namespace

void writeFactoryToolUsage(std::ostream& os) { writeUsage(os); }

int runFactoryCommand(int argc, char** argv) {
    if (argc < 3) return factoryUsage();
    const std::string sub = argv[2];
    std::vector<std::string> args(argv, argv + argc);
    if (sub == "record") return cmdRecord(args);
    if (sub == "rebuild") return cmdRebuild(args);
    if (sub == "decision") return cmdDecision(args);
    if (sub == "notes") return cmdNotes(args);
    if (sub == "pick") return cmdPick(args);
    cli::OptionTable t;
    if (sub == "brief")
        t.valued = {"profile", "seed", "title", "tempo", "metre", "swing", "scale", "family", "front", "grid", "hook", "form",
                    "surprise", "ending", "out"};
    else if (sub == "pool") t.valued = {"profile", "count", "seed", "out"};
    else if (sub == "check-pool") t.valued = {};
    else if (sub == "import") t.valued = {"profile", "out"};
    else if (sub == "sheets") t.valued = {"set", "show"};
    else if (sub == "prompt") t.valued = {"sheet", "brief", "number", "out-dir", "x1-brief-sha256", "sent-brief", "x1-twist"};
    else return factoryUsage();
    const auto o = cli::parseOptions(args, 3, t, "factory " + sub);
    if (o.help) return factoryHelp();
    if (!o.error.empty()) return factoryFail(2, "cli.usage", o.error);
    if (sub == "brief") return o.positional.empty() ? cmdBrief(o) : factoryUsage();
    if (sub == "pool") return o.positional.empty() ? cmdPool(o) : factoryUsage();
    if (sub == "import") return cmdImport(o);
    if (sub == "sheets") return o.positional.empty() ? cmdSheets(o) : factoryUsage();
    if (sub == "prompt") return cmdPrompt(o);
    return cmdCheckPool(o);
}
