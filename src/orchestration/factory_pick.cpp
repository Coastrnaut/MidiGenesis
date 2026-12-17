// MG-3664: listen-first picks: the delivered songs that differ most, copied into "0 Play first" with a READ ME, a record
// of the rule and its inputs and an optional playlist. Never a quality judgement; nothing is deleted.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <set>

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/factory_post.h"

namespace mg::orch::factory {

namespace {
namespace fs = std::filesystem;

struct Song {
    std::string number, title, folder, family, metre, tuning, midi, midiSha, notes;
    double tempo = 0;
    fs::path midiPath, wavPath;
};

double distance(const Song& a, const Song& b) {
    return std::min(std::abs(a.tempo - b.tempo) / 30.0, 2.0) + (a.family != b.family ? 1.0 : 0.0) + (a.metre != b.metre ? 1.0 : 0.0) +
           (a.tuning != b.tuning ? 0.4 : 0.0);
}

std::string metreOf(const std::vector<std::uint8_t>& bytes) {
    auto f = midi::readSmf(bytes);
    if (!f.ok()) return "4/4";
    long long best = -1;
    std::string out = "4/4";
    for (const auto& tr : f.value().tracks)
        for (const auto& e : tr.events)
            if (e.isMeta() && e.metaType == 0x58 && e.data.size() >= 2 && (best < 0 || static_cast<long long>(e.tick) < best)) {
                best = static_cast<long long>(e.tick);
                out = std::to_string(e.data[0]) + "/" + std::to_string(1 << e.data[1]);
            }
    return out;
}

Result<std::string> readAll(const fs::path& p) { return readText(pathToUtf8(p)); }

// "Listen at" times: the barest place and the highest-note place of the notes, else the first "Listen for" time.
std::string listenTimes(const std::string& notes) {
    std::vector<std::pair<std::string, std::string>> at;  // (label, time)
    const auto a = notes.find("\nListen for:\n");
    if (a == std::string::npos) return "";
    std::size_t p = a + 13;
    while (p < notes.size() && notes.compare(p, 2, "- ") == 0) {
        const auto e = notes.find('\n', p);
        const std::string line = notes.substr(p + 2, (e == std::string::npos ? notes.size() : e) - p - 2);
        const auto k = line.find(" at ");
        if (k != std::string::npos) {
            const auto sp = line.find(' ', k + 4);
            at.emplace_back(line.substr(0, k), line.substr(k + 4, sp == std::string::npos ? std::string::npos : sp - k - 4));
        }
        if (e == std::string::npos) break;
        p = e + 1;
    }
    std::vector<std::string> t;
    for (const auto& [label, time] : at)
        if (label.rfind("the barest place", 0) == 0 || label.rfind("the highest", 0) == 0) t.push_back(time);
    if (t.empty() && !at.empty()) t.push_back(at.front().second);
    std::sort(t.begin(), t.end(), [](const std::string& x, const std::string& y) { return std::make_pair(x.size(), x) < std::make_pair(y.size(), y); });
    t.erase(std::unique(t.begin(), t.end()), t.end());
    std::string out;
    for (std::size_t i = 0; i < t.size(); ++i) out += (i ? " and " : "") + t[i];
    return out;
}

void moveAside(const fs::path& from, const fs::path& earlierDir, int delivered, Json& notMoved) {
    std::error_code ec;
    fs::create_directories(earlierDir, ec);
    fs::path to = earlierDir / from.filename();
    if (fs::exists(to, ec))
        to = earlierDir / (pathToUtf8(from.stem()) + " - before " + std::to_string(delivered) + pathToUtf8(from.extension()));
    for (int n = 2; fs::exists(to, ec); ++n)
        to = earlierDir / (pathToUtf8(from.stem()) + " - before " + std::to_string(delivered) + " (" + std::to_string(n) + ")" + pathToUtf8(from.extension()));
    fs::rename(from, to, ec);
    if (ec) notMoved.push(pathToUtf8(from.filename()));  // open in a player: it stays where it is
}

}  // namespace

Result<PickResult> pickFirst(const PickOptions& o) {
    using R = Result<PickResult>;
    if (o.album.empty()) return R::fail("factory.usage", "factory pick needs the album folder");
    if (o.count < 1) return R::fail("factory.usage", "--count must be at least 1");
    if (auto g = analysis::corpus::holdoutGuard(o.album); !g.ok()) return R::fail("factory.holdout_path", g.error().message);
    const fs::path album = pathFromUtf8(o.album);
    std::error_code ec;
    if (!fs::is_directory(album, ec)) return R::fail("factory.io", o.album + " is not a folder");
    std::vector<Song> songs;
    Json skipped = Json::array();
    std::vector<fs::path> dirs;
    for (const auto& e : fs::directory_iterator(album, ec))
        if (e.is_directory() && pathToUtf8(e.path().filename()) != kPicksFolder) dirs.push_back(e.path());
    std::sort(dirs.begin(), dirs.end());
    for (const auto& d : dirs) {
        const std::string name = pathToUtf8(d.filename());
        auto first = readAll(d / "delivery.json");
        if (!first.ok()) {
            skipped.push(name);
            continue;
        }
        auto fj = Json::parse(first.value());
        if (!fj.ok() || fj.value()["schema"].asString() != kDeliverySchema) {
            skipped.push(name);
            continue;
        }
        int version = 1;
        while (fs::exists(d / ("delivery - version " + std::to_string(version + 1) + ".json"), ec)) ++version;
        const std::string suffix = version == 1 ? "" : " - version " + std::to_string(version);
        auto recText = readAll(d / ("delivery" + suffix + ".json"));
        auto postText = readAll(d / ("post" + suffix + ".json"));
        if (!recText.ok() || !postText.ok()) {
            skipped.push(name);
            continue;
        }
        auto rj = Json::parse(recText.value());
        auto pj = Json::parse(postText.value());
        if (!rj.ok() || !pj.ok()) {
            skipped.push(name);
            continue;
        }
        Song s;
        s.number = fj.value()["number"].asString();
        s.title = cleanName(pj.value()["title"].asString(), 40);
        s.folder = name;
        s.tempo = pj.value()["tempo"].asDouble(120);
        const auto comma = name.rfind(" bpm, ");
        s.family = comma == std::string::npos ? pj.value()["dialect"].asString() : name.substr(comma + 6);
        s.tuning = pj.value()["judge"]["facts"]["tuning"].asString();
        for (const auto& [file, sha] : rj.value()["files"].asObject())
            if (file.size() > 4 && file.substr(file.size() - 4) == ".mid") {
                s.midi = file;
                s.midiSha = sha.asString();
            }
        if (s.midi.empty()) {
            skipped.push(name);
            continue;
        }
        s.midiPath = d / pathFromUtf8(s.midi);
        auto bytes = readAll(s.midiPath);
        if (!bytes.ok()) {
            skipped.push(name);
            continue;
        }
        s.metre = metreOf(std::vector<std::uint8_t>(bytes.value().begin(), bytes.value().end()));
        fs::path wav = s.midiPath;
        wav.replace_extension(".wav");
        if (fs::exists(wav, ec)) s.wavPath = wav;
        auto notes = readAll(d / ("notes" + suffix + ".txt"));
        if (notes.ok()) s.notes = notes.value();
        songs.push_back(s);
    }
    std::sort(songs.begin(), songs.end(), [](const Song& a, const Song& b) { return a.number < b.number; });
    if (songs.empty()) return R::fail("factory.pick.empty", "the album holds no delivered song");
    const int delivered = static_cast<int>(songs.size());
    const fs::path home = album / kPicksFolder;
    int madeAt = delivered;
    if (o.milestones) {
        int due = 0;
        for (int m : {20, 40, 80, 120, 160, 200})
            if (m <= delivered) due = m;
        int last = 0;
        auto prev = readAll(home / "picks.json");
        if (prev.ok()) {
            auto pj = Json::parse(prev.value());
            if (pj.ok()) last = static_cast<int>(pj.value()["made_at"].asInt());
        }
        if (due <= last) {
            PickResult r;
            r.due = false;
            return r;
        }
        madeAt = due;
    }
    // Farthest first.
    std::vector<std::size_t> chosen = {0};
    const std::size_t want = std::min<std::size_t>(static_cast<std::size_t>(o.count), songs.size());
    while (chosen.size() < want) {
        std::size_t best = songs.size();
        double bestD = -1;
        for (std::size_t i = 0; i < songs.size(); ++i) {
            if (std::find(chosen.begin(), chosen.end(), i) != chosen.end()) continue;
            double d = 1e9;
            for (auto c : chosen) d = std::min(d, distance(songs[i], songs[c]));
            if (d > bestD + 1e-12) {
                bestD = d;
                best = i;
            }
        }
        chosen.push_back(best);
    }
    // Move aside what is not chosen again, and the previous READ ME, record and playlist.
    fs::create_directories(home, ec);
    if (!fs::is_directory(home, ec)) return R::fail("factory.io", "cannot create " + pathToUtf8(home));
    std::set<std::string> keep;
    for (auto i : chosen) keep.insert(songs[i].number + " " + songs[i].title);
    Json notMoved = Json::array();
    std::vector<fs::path> old;
    for (const auto& e : fs::directory_iterator(home, ec)) {
        if (!e.is_regular_file()) continue;
        const std::string fn = pathToUtf8(e.path().filename()), stem = pathToUtf8(e.path().stem());
        if (fn == "READ ME.txt" || fn == "picks.json" || fn == std::string(kPicksFolder) + ".m3u8") old.push_back(e.path());
        else if ((e.path().extension() == ".mid" || e.path().extension() == ".wav") && !keep.count(stem)) old.push_back(e.path());
    }
    std::sort(old.begin(), old.end());
    for (const auto& p : old) moveAside(p, home / "earlier picks", delivered, notMoved);

    Json list = Json::array();
    std::vector<std::string> lines = {"PLAY THESE FIRST", "",
                                      "Picked because they differ most, not because someone judged them; nobody has listened yet.",
                                      "The numbers below are the inputs of the pick, not a judgement of the songs.", ""};
    std::string m3u = "#EXTM3U\n";
    for (auto i : chosen) {
        const Song& s = songs[i];
        const std::string base = s.number + " " + s.title;
        for (const auto& [src, ext] : {std::make_pair(s.midiPath, std::string(".mid")), std::make_pair(s.wavPath, std::string(".wav"))}) {
            if (src.empty()) continue;
            const fs::path dst = home / pathFromUtf8(base + ext);
            if (fs::exists(dst, ec)) {
                auto h = fileSha256(pathToUtf8(dst));
                auto g = fileSha256(pathToUtf8(src));
                if (h.ok() && g.ok() && h.value() == g.value()) continue;
                moveAside(dst, home / "earlier picks", delivered, notMoved);
            }
            auto bytes = readAll(src);
            if (!bytes.ok()) return R::fail("factory.io", "cannot read " + pathToUtf8(src));
            if (auto st = writeNewFile(pathToUtf8(dst), bytes.value()); !st.ok()) return R::fail("factory.io", st.error().message);
        }
        m3u += base + (s.wavPath.empty() ? ".mid" : ".wav") + "\n";
        char bpm[32];
        std::snprintf(bpm, sizeof bpm, "%lld", static_cast<long long>(std::llround(s.tempo)));
        const std::string at = listenTimes(s.notes);
        lines.push_back(base + ". " + bpm + " bpm, " + s.family + (s.metre == "4/4" ? "" : ", in " + s.metre) + (s.tuning.empty() ? "" : ", " + s.tuning) +
                        "." + (at.empty() ? "" : " Listen at " + at + "."));
        lines.push_back("");
        Json x = Json::object();
        x["number"] = s.number;
        x["title"] = s.title;
        x["folder"] = s.folder;
        x["tempo"] = s.tempo;
        x["family"] = s.family;
        x["metre"] = s.metre;
        x["tuning"] = s.tuning.empty() ? Json() : Json(s.tuning);
        x["midi_sha256"] = s.midiSha;
        x["copy"] = base + ".mid";
        list.push(x);
    }
    Json rec = Json::object();
    rec["schema"] = kPicksSchema;
    rec["rule"] = "farthest first: start from the lowest number, then the song farthest from all chosen ones; ties to the lower number";
    Json w = Json::object();
    w["tempo_per"] = 30;
    w["tempo_cap"] = 2;
    w["family"] = 1;
    w["metre"] = 1;
    w["tuning"] = 0.4;
    rec["weights"] = w;
    rec["label"] = "inputs of the pick, not a judgement of the songs";
    rec["count"] = o.count;
    rec["delivered"] = delivered;
    rec["made_at"] = madeAt;
    rec["songs"] = list;
    rec["skipped"] = skipped;
    rec["not_moved"] = notMoved;
    std::string readme;
    for (const auto& l : lines) readme += l + "\n";
    for (const auto& [name, bytes] : {std::make_pair(std::string("READ ME.txt"), readme), std::make_pair(std::string("picks.json"), rec.dump(1) + "\n")})
        if (auto st = writeNewFile(pathToUtf8(home / name), bytes); !st.ok()) return R::fail("factory.io", st.error().message);
    if (o.m3u)
        if (auto st = writeNewFile(pathToUtf8(home / (std::string(kPicksFolder) + ".m3u8")), m3u); !st.ok()) return R::fail("factory.io", st.error().message);
    PickResult r;
    r.record = rec;
    return r;
}

}  // namespace mg::orch::factory
