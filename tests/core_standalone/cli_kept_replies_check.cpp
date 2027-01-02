// MG-4903: which kept answers of Claude Code are listed, and what each is called (specs/4903-*/contracts/kept-replies.md). Synthetic files in
// the given work folder, which is emptied first.
//   cli_kept_replies_check <work folder>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/cli_kept_replies.h"

namespace fs = std::filesystem;
using namespace mg::ai;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

fs::path providerOf(const fs::path& projects, const std::string& song) { return projects / song / "provider" / "claude-cli"; }

void put(const fs::path& file, const std::string& bytes) {
    fs::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary) << bytes;
}

std::string record(int call, const std::string& at, const std::string& more) {
    return "{\"schema\":\"mg.studio_cli_call/1\",\"call_number\":" + std::to_string(call) + ",\"verb\":\"create\",\"model\":\"claude-opus-5-5\",\"started_at\":\"" + at +
           "\"" + more + "}\n";
}

const CliKeptReply* find(const CliKeptReplies& all, const std::string& name) {
    for (const auto& r : all.replies)
        if (r.file.filename() == name) return &r;
    return nullptr;
}

// US2-1 to US2-5, FR-002, FR-007
void kindsAndPairs(const fs::path& projects) {
    const fs::path song = providerOf(projects, "song-a");
    put(song / "replies/call-1.txt", "whole");
    put(song / "replies/call-2.txt", "cut");
    put(song / "replies/call-3.txt", "not used");
    put(song / "replies/call-3.stream.jsonl", "{}\n");
    put(song / "replies/call-4.stream.jsonl", "{}\n");
    put(song / "replies/call-5.txt", "no record");
    put(song / "replies/call-5.stream.jsonl", "{}\n");  // without a record nobody knows whether it is the same call: numbers start again
    // Call 6 occurs twice: the first left an answer, the second only its output.
    put(song / "replies/call-6.txt", "first six");
    put(song / "replies/call-6.stream.jsonl", "{}\n");
    put(song / "replies/notes.txt", "a file of the person");
    put(song / "replies/call-x.txt", "another one");
    // Call 8: the record names both, but its answer is too large to be read.
    put(song / "replies/call-8.txt", "");
    fs::resize_file(song / "replies/call-8.txt", kCliMaxStreamBytes + 1);
    put(song / "replies/call-8.stream.jsonl", "{}\n");
    fs::create_directories(song / "replies/call-9.txt");
    put(song / "secret.txt", "outside");
    put(song / "replies/call-10.txt", "from another model");
    put(song / "replies/call-11.txt", "no model reported");
    put(song / "replies/call-12.txt", " \n ");
    put(song / "calls.jsonl",
        record(10, "2026-12-24T18:00:10Z", ",\"failure_code\":\"\",\"model_served\":\"other-model\",\"reply_path\":\"replies/call-10.txt\"") +
            record(11, "2026-12-24T18:00:11Z", ",\"failure_code\":\"\",\"model_served\":\"\",\"reply_path\":\"replies/call-11.txt\"") +
            record(12, "2026-12-24T18:00:12Z", ",\"failure_code\":\"cli.empty_reply\",\"reply_path\":\"replies/call-12.txt\"") +
            record(1, "2026-12-24T18:00:01Z", ",\"failure_code\":\"\",\"reply_path\":\"replies/call-1.txt\"") +
            record(2, "2026-12-24T18:00:02Z", ",\"failure_code\":\"route.cli.reply_cut_off\",\"reply_path\":\"replies/call-2.txt\"") +
            record(3, "2026-12-24T18:00:03Z",
                   ",\"failure_code\":\"cli.cancelled\",\"reply_kept\":\"unused_after_cancel\",\"reply_path\":\"replies/call-3.txt\",\"stream_path\":\"replies/call-3.stream.jsonl\"") +
            record(4, "2026-12-24T18:00:04Z", ",\"failure_code\":\"cli.network\",\"stream_path\":\"replies/call-4.stream.jsonl\"") +
            record(6, "2026-12-24T18:00:06Z", ",\"failure_code\":\"\",\"reply_path\":\"replies/call-6.txt\"") +
            record(6, "2026-12-24T18:00:07Z", ",\"failure_code\":\"cli.timeout\",\"stream_path\":\"replies/call-6.stream.jsonl\"") +
            record(8, "2026-12-24T18:00:09Z", ",\"failure_code\":\"cli.cancelled\",\"reply_path\":\"replies/call-8.txt\",\"stream_path\":\"replies/call-8.stream.jsonl\"") +
            record(7, "2026-12-24T18:00:08Z", ",\"reply_path\":\"../secret.txt\",\"stream_path\":\"replies/../secret.txt\""));
    put(providerOf(projects, "studio-song") / "replies/call-1-2.txt", "no song");
    // MG-5354: song-a was the id of the New song window, and two songs were stored from it.
    put(song / "started.jsonl", "{\"event\":\"start\",\"id\":\"a\"}\n{\"event\":\"song_stored\",\"id\":\"\",\"song\":\"song-x\"}\n{\"event\":\"song_stored\",\"id\":\"\",\"song\":\"song-y\"}\n");
    fs::create_directories(projects / "song-empty");

    const CliKeptReplies all = readCliKeptReplies(projects);
    const auto is = [&](const char* name, CliKeptKind kind) {
        const auto* r = find(all, name);
        check(r && r->kind == kind, std::string("kind of ") + name);
    };
    check(all.replies.size() == 14, "14 entries, got " + std::to_string(all.replies.size()));
    is("call-1.txt", CliKeptKind::Whole);
    is("call-2.txt", CliKeptKind::CutOff);
    is("call-3.txt", CliKeptKind::NotUsed);
    is("call-4.stream.jsonl", CliKeptKind::Output);
    is("call-5.txt", CliKeptKind::NoRecord);
    is("call-5.stream.jsonl", CliKeptKind::Output);
    is("call-6.txt", CliKeptKind::Whole);
    is("call-6.stream.jsonl", CliKeptKind::Output);
    is("call-8.stream.jsonl", CliKeptKind::Output);
    is("call-1-2.txt", CliKeptKind::NoRecord);
    is("call-10.txt", CliKeptKind::Whole);
    is("call-12.txt", CliKeptKind::Failed);
    if (const auto* r = find(all, "call-10.txt")) check(r->model == "other-model" && r->asked == "claude-opus-5-5", "the model that answered and the one asked for");
    if (const auto* r = find(all, "call-11.txt")) check(r->model.empty() && r->asked == "claude-opus-5-5", "no model was reported");
    if (const auto* r = find(all, "call-1.txt")) check(r->asked.empty(), "one model, named once");
    check(!find(all, "call-3.stream.jsonl"), "two files that one record names are one entry");
    check(find(all, "call-8.txt") != nullptr, "an answer that can't be read is listed");
    check(!find(all, "secret.txt") && !find(all, "notes.txt") && !find(all, "call-x.txt"), "no other file is listed");
    check(all.unreadableRecords == 0 && all.unreadableFolders == 0, "nothing was unreadable");
    if (const auto* one = find(all, "call-1.txt"))
        check(one->song == "song-a" && one->call == 1 && one->verb == "create" && one->model == "claude-opus-5-5" && one->at == 1798135201, "details of the record");
    if (const auto* one = find(all, "call-1.txt")) check(one->storedAs == std::vector<std::string>{"song-x", "song-y"}, "the songs stored from the New song window");
    if (const auto* none = find(all, "call-1-2.txt")) check(none->storedAs.empty() && none->song == "studio-song" && none->call == 1 && none->verb.empty() && none->at > 1700000000, "details without a record");
    for (std::size_t i = 1; i < all.replies.size(); ++i) check(all.replies[i - 1].at >= all.replies[i].at, "newest first");
}

// US2-3, FR-005, SC-004
void texts(const fs::path& folder) {
    CliKeptReply r;
    r.file = folder / "call-1.txt";
    const std::string bytes = "  first line\r\nsecond \xC3\xA9 line\n\n";
    put(r.file, bytes);
    const auto whole = readCliKeptText(r);
    check(whole.ok() && whole.value() == bytes, "the bytes of an answer file");
    r.file = folder / "call-2.stream.jsonl";
    r.kind = CliKeptKind::Output;
    put(r.file,
        "{\"type\":\"system\",\"subtype\":\"init\"}\n"
        "{\"type\":\"assistant\",\"message\":{\"model\":\"claude-opus-5-5\",\"content\":[{\"type\":\"thinking\",\"thinking\":\"hidden\"},{\"type\":\"text\",\"text\":\"part one\"}]}}\n"
        "{\"type\":\"assistant\",\"message\":{\"model\":\"claude-opus-5-5\",\"content\":[{\"type\":\"text\",\"text\":\"part two\"}]}}\n"
        "{\"type\":\"assistant\",\"message\":{\"model\":\"<synthetic>\",\"content\":[{\"type\":\"text\",\"text\":\"API Error\"}]}}\n"
        "{\"type\":\"assistant\",\"message\":{\"model\":\"claude-op");
    const auto part = readCliKeptText(r);
    check(part.ok() && part.value() == "part one\npart two", "the model's text in raw output");
    put(r.file, "{\"type\":\"system\",\"subtype\":\"init\"}\n");
    const auto nothing = readCliKeptText(r);
    check(nothing.ok() && nothing.value().empty(), "raw output without text");
    r.file = folder / "gone.txt";
    check(!readCliKeptText(r).ok(), "a missing file is an error");
}

// US3-1, US3-2, FR-008
void trouble(const fs::path& projects) {
    const fs::path song = providerOf(projects, "song-a");
    put(song / "replies/call-1.txt", "kept");
    put(song / "calls.jsonl", "{\"call_number\":1,\"reply_pa\n");
    put(providerOf(projects, "song-b") / "replies", "a file where a folder belongs");
    const CliKeptReplies all = readCliKeptReplies(projects);
    check(all.replies.size() == 1 && all.replies[0].kind == CliKeptKind::NoRecord, "a broken record hides no file");
    check(all.unreadableRecords == 1, "a broken record is counted");
    check(all.unreadableFolders == 1, "an unreadable folder is counted");
    const CliKeptReplies none = readCliKeptReplies(projects / "not-there");
    check(none.replies.empty() && none.unreadableFolders == 0, "no folder means no answers");
}

}  // namespace

MG_TEST_MAIN_ARGS(cli_kept_replies_check, int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: cli_kept_replies_check <work folder>\n");
        return 2;
    }
    const fs::path work = argv[1];
    fs::remove_all(work);
    kindsAndPairs(work / "kinds");
    texts(work / "texts");
    trouble(work / "trouble");
    if (failures) return 1;
    std::printf("cli_kept_replies_check: OK\n");
    return 0;
}
