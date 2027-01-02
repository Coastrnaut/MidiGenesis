// MG-4903: see cli_kept_replies.h.
#include "midigenesis/ai/cli_kept_replies.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <fstream>
#include <map>
#include <string_view>
#include <system_error>
#include <tuple>
#include <utility>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/record_append.h"

namespace mg::ai {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kText = ".txt", kOutput = ".stream.jsonl";

// The digits at the start of `s`, taken off it; -1 when there are none.
std::int64_t takeNumber(std::string_view& s) {
    std::int64_t n = 0;
    const auto [end, err] = std::from_chars(s.data(), s.data() + s.size(), n);
    if (err != std::errc() || s.empty() || s.front() == '-') return -1;
    s.remove_prefix(static_cast<std::size_t>(end - s.data()));
    return n;
}

struct Name {
    std::int64_t call = 0;
    bool output = false;
};

// call-N or call-N-M, with one of the two endings; false for any other name.
bool readName(const std::string& name, Name& out) {
    std::string_view s = name;
    out.output = s.ends_with(kOutput);
    if (!out.output && !s.ends_with(kText)) return false;
    s.remove_suffix(out.output ? kOutput.size() : kText.size());
    if (!s.starts_with("call-")) return false;
    s.remove_prefix(5);
    out.call = takeNumber(s);
    if (out.call < 0) return false;
    if (s.empty()) return true;
    if (s.front() != '-') return false;
    s.remove_prefix(1);
    return takeNumber(s) >= 0 && s.empty();
}

// The name in "replies/<name>"; "" for every other value, so a record can't point anywhere else.
std::string namedFile(const Json& path) {
    const std::string p = path.asString();
    Name n;
    if (!p.starts_with("replies/")) return {};
    const std::string name = p.substr(8);
    return readName(name, n) ? name : std::string();
}

// "2026-12-24T18:02:11Z" as seconds since 1970; 0 when it doesn't read.
std::int64_t secondsOf(const std::string& iso) {
    if (iso.size() != 20 || iso[4] != '-' || iso[7] != '-' || iso[10] != 'T' || iso[13] != ':' || iso[16] != ':' || iso[19] != 'Z') return 0;
    const auto number = [&](std::size_t from, std::size_t size) {
        int n = -1;
        const auto r = std::from_chars(iso.data() + from, iso.data() + from + size, n);
        return r.ec == std::errc() && r.ptr == iso.data() + from + size ? n : -1;
    };
    const int y = number(0, 4), mo = number(5, 2), d = number(8, 2), h = number(11, 2), mi = number(14, 2), s = number(17, 2);
    if (y < 1970 || mo < 1 || d < 1 || h < 0 || mi < 0 || s < 0) return 0;
    const std::chrono::year_month_day day{std::chrono::year{y}, std::chrono::month{static_cast<unsigned>(mo)}, std::chrono::day{static_cast<unsigned>(d)}};
    if (!day.ok()) return 0;
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::sys_days{day}.time_since_epoch()).count() + h * 3600 + mi * 60 + s;
}

std::int64_t timeOf(const fs::path& file) {
    std::error_code ec;
    const auto written = fs::last_write_time(file, ec);
    if (ec) return 0;
    const auto age = fs::file_time_type::clock::now() - written;
    const auto then = std::chrono::system_clock::now() - std::chrono::duration_cast<std::chrono::system_clock::duration>(age);
    return std::chrono::duration_cast<std::chrono::seconds>(then.time_since_epoch()).count();
}

// Small enough and open to this program.
bool readable(const fs::path& file) {
    std::error_code ec;
    const auto size = fs::file_size(file, ec);
    return !ec && size <= kCliMaxStreamBytes && std::ifstream(file, std::ios::binary).is_open();
}

struct File {
    fs::path path;
    Name name;
};

void readProject(const fs::path& project, CliKeptReplies& out) {
    const fs::path provider = project / "provider" / "claude-cli";
    std::error_code ec;
    if (!fs::exists(provider / "replies", ec)) {
        if (ec) ++out.unreadableFolders;
        return;
    }
    std::map<std::string, File> files;
    fs::directory_iterator it(provider / "replies", ec);
    for (; !ec && it != fs::directory_iterator(); it.increment(ec)) {
        File f{it->path(), {}};
        std::error_code type;
        const auto name = it->path().filename().u8string();
        const std::string plain(name.begin(), name.end());
        if (readName(plain, f.name) && fs::is_regular_file(it->symlink_status(type))) files.emplace(plain, std::move(f));
    }
    if (ec) ++out.unreadableFolders;
    if (files.empty()) return;

    std::map<std::string, Json> recordOf;  // by the name of the file
    if (const auto lines = readRecordLines(provider / "calls.jsonl"); lines.ok()) {
        for (const auto& line : lines.value()) {
            const auto j = Json::parse(line.text);
            if (!j.ok() || !j.value().isObject()) {
                ++out.unreadableRecords;
                continue;
            }
            for (const char* key : {"reply_path", "stream_path"})
                if (const std::string name = namedFile(j.value()[key]); !name.empty()) recordOf[name] = j.value();
        }
    } else {
        ++out.unreadableRecords;
    }

    // MG-5354: the window New song with AI sends under an id of its own; its start file names each song that was stored from it.
    std::vector<std::string> storedAs;
    if (const auto lines = readRecordLines(provider / "started.jsonl"); lines.ok()) {
        for (const auto& line : lines.value())
            if (const auto j = Json::parse(line.text); j.ok() && j.value().isObject() && j.value()["event"].asString() == "song_stored" && !j.value()["song"].asString().empty())
                storedAs.push_back(j.value()["song"].asString());
    } else {
        ++out.unreadableRecords;
    }

    for (const auto& [name, f] : files) {
        const auto rec = recordOf.find(name);
        const bool known = rec != recordOf.end();
        if (f.name.output && known) {  // left out only when its own record names an answer that can be read; equal numbers prove nothing
            const auto answer = files.find(namedFile(rec->second["reply_path"]));
            if (answer != files.end() && readable(answer->second.path)) continue;
        }
        CliKeptReply r;
        r.file = f.path;
        const auto song = project.filename().u8string();
        r.song.assign(song.begin(), song.end());
        r.storedAs = storedAs;
        r.call = f.name.call;
        if (known) {
            const Json& j = rec->second;
            r.call = j["call_number"].asInt(r.call);
            r.verb = j["verb"].asString();
            r.model = j["model"].asString();
            if (j["model_served"].isString() && j["model_served"].asString() != r.model) {
                r.asked = r.model;
                r.model = j["model_served"].asString();
            }
            r.at = secondsOf(j["started_at"].asString());
        }
        if (r.at == 0) r.at = timeOf(f.path);
        r.kind = f.name.output                                                               ? CliKeptKind::Output
                 : !known                                                                    ? CliKeptKind::NoRecord
                 : rec->second["failure_code"].asString() == "route.cli.reply_cut_off"       ? CliKeptKind::CutOff
                 : rec->second["reply_kept"].asString() == "unused_after_cancel"             ? CliKeptKind::NotUsed
                 : !rec->second["failure_code"].asString().empty()                           ? CliKeptKind::Failed
                                                                                             : CliKeptKind::Whole;
        out.replies.push_back(std::move(r));
    }
}

// Every text part of the model's messages. Claude Code's own messages (about an error) aren't part of the answer.
std::string answerIn(const std::string& output) {
    std::string text;
    for (std::size_t from = 0; from < output.size();) {
        const std::size_t end = std::min(output.find('\n', from), output.size());
        const auto line = Json::parse(std::string_view(output).substr(from, end - from));
        from = end + 1;
        if (!line.ok() || line.value()["type"].asString() != "assistant") continue;
        const Json& message = line.value()["message"];
        if (message["model"].asString() == kCliSyntheticModel || !message["content"].isArray()) continue;
        for (const auto& part : message["content"].asArray()) {
            if (!part.isObject() || part["type"].asString() != "text" || part["text"].asString().empty()) continue;
            if (!text.empty()) text += '\n';
            text += part["text"].asString();
        }
    }
    return text;
}

}  // namespace

CliKeptReplies readCliKeptReplies(const fs::path& projects) {
    CliKeptReplies out;
    std::error_code ec;
    if (!fs::exists(projects, ec)) {
        if (ec) ++out.unreadableFolders;
        return out;
    }
    fs::directory_iterator it(projects, ec);
    for (; !ec && it != fs::directory_iterator(); it.increment(ec)) {
        std::error_code type;
        if (it->is_directory(type)) readProject(it->path(), out);
    }
    if (ec) ++out.unreadableFolders;
    std::sort(out.replies.begin(), out.replies.end(),
              [](const CliKeptReply& a, const CliKeptReply& b) { return std::tie(b.at, a.file) < std::tie(a.at, b.file); });
    return out;
}

Result<std::string> readCliKeptText(const CliKeptReply& reply) {
    std::error_code ec;
    const auto size = fs::file_size(reply.file, ec);
    std::ifstream in(reply.file, std::ios::binary);
    if (ec || size > kCliMaxStreamBytes || !in) return Error{"cli.reply_unreadable", "the file of the answer can't be read"};
    std::string bytes(static_cast<std::size_t>(size), '\0');
    in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (in.gcount() != static_cast<std::streamsize>(bytes.size())) return Error{"cli.reply_unreadable", "the file of the answer can't be read"};
    return reply.kind == CliKeptKind::Output ? answerIn(bytes) : bytes;
}

}  // namespace mg::ai
