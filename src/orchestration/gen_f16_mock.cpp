// MG-1147 G6 scripted GEN mock F16 and its completeness verdict (see include/midigenesis/orchestration/gen_f16_mock.h).
// Scripted mock only: never a transport, never a key. No Qt.
#include "midigenesis/orchestration/gen_f16_mock.h"

#include <algorithm>
#include <cstdlib>

#include "midigenesis/ai/gen_census.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/project.h"

namespace mg::orch {

namespace {

Json stringProp() {
    Json p = Json::object();
    p["type"] = "string";
    return p;
}
Json schemaOf(const Json& props, const std::vector<std::string>& required) {
    Json s = Json::object();
    s["type"] = "object";
    s["properties"] = props;
    Json req = Json::array();
    for (const auto& r : required) req.push(Json(r));
    s["required"] = req;
    s["additionalProperties"] = false;
    return s;
}
constexpr int kToolVersion = 1;

// The window's pitches from the snapshot; an error outcome when the snapshot or the window does not match.
std::optional<Json> snapshotPitches(const std::string& snapshot, const Json& args, ai::ToolOutcome& err) {
    auto s = Json::parse(snapshot);
    if (!s.ok() || !s.value()["pitches"].isArray()) {
        err = {false, "window tool: the snapshot is not readable"};
        return std::nullopt;
    }
    if (args["window"].asString() != s.value()["window"].asString()) {
        err = {false, "window tool: the window is not this call's window"};
        return std::nullopt;
    }
    return s.value()["pitches"];
}

// Wire-shaped request size: system, every turn, every tool definition (the worst case carries all of them).
std::size_t serializedBytes(const ai::StructuredRequest& r) {
    Json body = Json::object();
    body["model"] = r.model;
    body["max_tokens"] = r.maxTokens;
    body["system"] = r.system;
    Json msgs = Json::array();
    for (const auto& t : r.turns) {
        Json m = Json::object();
        m["role"] = t.role;
        m["text"] = t.text;
        Json calls = Json::array();
        for (const auto& c : t.toolCalls) {
            Json cj = Json::object();
            cj["id"] = c.id;
            cj["name"] = c.name;
            cj["input"] = c.input;
            calls.push(cj);
        }
        m["tool_calls"] = calls;
        Json results = Json::array();
        for (const auto& tr : t.toolResults) {
            Json rj = Json::object();
            rj["id"] = tr.toolUseId;
            rj["content"] = tr.content;
            rj["is_error"] = tr.isError;
            results.push(rj);
        }
        m["tool_results"] = results;
        msgs.push(m);
    }
    body["messages"] = msgs;
    Json tools = Json::array();
    for (const auto& d : r.tools) {
        Json tj = Json::object();
        tj["name"] = d.name;
        tj["description"] = d.description;
        tj["input_schema"] = d.inputSchema;
        tj["strict"] = d.strict;
        tools.push(tj);
    }
    body["tools"] = tools;
    return body.dump().size();
}

// The patch a window answer must carry: its window id and the sha256 of the window_pitches output it was based on.
std::string patchText(const std::string& window, const std::string& basis) {
    Json p = Json::object();
    p["window"] = window;
    p["basis"] = basis;
    Json notes = Json::array();
    notes.push(Json(60));
    p["notes"] = notes;
    return p.dump();
}

struct MockState {
    GenCallSite* site = nullptr;
    bool failing = false, finalTurnMode = false;
    int calls = 0;
    std::size_t worst = 0;
};

class ScriptedGenMock : public ai::ModelProvider {
public:
    explicit ScriptedGenMock(MockState& s) : s_(s) {}
    std::string name() const override { return "scripted-gen-f16-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.toolUse = true;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++s_.calls;
        s_.site->requestIndex = s_.calls;
        s_.worst = std::max(s_.worst, serializedBytes(r));
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = r.model;
        out.ok = true;
        out.usage.reported = true;
        const bool followUp = !r.turns.empty() && !r.turns.back().toolResults.empty();
        const bool askTool = !r.tools.empty() && (s_.finalTurnMode || !followUp);
        if (askTool) {
            const std::string id = "w-" + s_.site->window + "-a" + std::to_string(s_.site->attempt) + "-c" + std::to_string(s_.calls);
            s_.site->callId = id;
            Json in = Json::object();
            in["window"] = s_.site->window;
            out.toolCalls = {ai::ToolCall{id, "window_pitches", in}};
            out.stopReason = ai::StopReason::ToolUse;
            out.stopReasonRaw = "tool_use";
            return out;
        }
        std::string basis = "none";
        for (auto it = r.turns.rbegin(); it != r.turns.rend() && basis == "none"; ++it)
            for (const auto& tr : it->toolResults) basis = tr.isError ? "error" : sha256Hex(tr.content);
        out.text = s_.failing ? std::string("not a patch (scripted failure)") : patchText(s_.site->window, basis);
        out.stopReason = ai::StopReason::EndTurn;
        out.stopReasonRaw = "end_turn";
        return out;
    }

private:
    MockState& s_;
};

}  // namespace

std::vector<GenF16Window> genF16SyntheticWindows(const std::string& cellId) {
    static const char* tracks[] = {"lead", "bass", "pad", "drums"};
    static const char* sections[] = {"intro", "verse", "chorus", "outro"};
    std::vector<GenF16Window> out;
    for (int i = 0; i < 16; ++i) {
        const std::string id = std::string(tracks[i / 4]) + ":" + sections[i % 4] + ":" + std::to_string(i + 1);
        const std::string h = sha256Hex(cellId + "|" + id);
        Json pitches = Json::array();
        for (int k = 0; k < 8; ++k) pitches.push(Json(36 + static_cast<int>(std::strtol(h.substr(2 * k, 2).c_str(), nullptr, 16) % 48)));
        Json s = Json::object();
        s["cell_id"] = cellId;
        s["window"] = id;
        s["window_index"] = i + 1;
        s["pitches"] = pitches;
        s["shared_facts"] = "constraints:\nwindow.track_only: Add notes for this track only.\n";
        out.push_back({id, s.dump()});
    }
    return out;
}

std::vector<GenReplayTool> genF16Tools() {
    std::vector<GenReplayTool> tools;
    {
        Json props = Json::object();
        props["window"] = stringProp();
        GenReplayTool t;
        t.definition = {"window_pitches", "Pitches of this window in the validated snapshot (read only).", schemaOf(props, {"window"}), true};
        t.handlerDigest = ai::handlerDigest("core_song_tool", "window_pitches", kToolVersion);
        t.run = [](const std::string& snapshot, const Json& args, std::uint64_t seed) -> ai::ToolOutcome {
            ai::ToolOutcome err;
            auto p = snapshotPitches(snapshot, args, err);
            if (!p) return err;
            Json o = Json::object();
            o["window"] = args["window"];
            o["pitches"] = *p;
            o["salt"] = static_cast<std::int64_t>(seed % 997);  // the seed is logged and used
            return {true, o.dump()};
        };
        tools.push_back(std::move(t));
    }
    {
        Json props = Json::object();
        props["window"] = stringProp();
        Json n = Json::object();
        n["type"] = "integer";
        props["repeat"] = n;
        GenReplayTool t;
        t.definition = {"window_span", "The window's pitches repeated `repeat` times (read only).", schemaOf(props, {"window", "repeat"}), true};
        t.handlerDigest = ai::handlerDigest("core_song_tool", "window_span", kToolVersion);
        t.run = [](const std::string& snapshot, const Json& args, std::uint64_t) -> ai::ToolOutcome {
            ai::ToolOutcome err;
            auto p = snapshotPitches(snapshot, args, err);
            if (!p) return err;
            const std::string one = p->dump();
            std::string text;
            for (std::int64_t i = 0; i < std::clamp<std::int64_t>(args["repeat"].asInt(), 0, 100000); ++i) text += one;
            return {true, text};
        };
        tools.push_back(std::move(t));
    }
    return tools;
}

GenF16Run runGenF16Mock(const std::vector<GenF16Window>& windows, const std::filesystem::path& runDir, const GenF16Options& o) {
    GenF16Run run;
    std::error_code ec;
    std::filesystem::create_directories(runDir, ec);
    GenSnapshotStore store(runDir);
    GenDispatcher dispatcher(runDir / kGenToolResultLog, o.resultBoundBytes, o.hooks);
    if (!o.dropReceiptWindow.empty()) dispatcher.dropNextReceipt(o.dropReceiptWindow);
    GenCallSite site;
    site.cell = o.cellId;
    auto replayTools = genF16Tools();
    std::vector<ai::ClientTool> tools;
    for (auto& t : replayTools) {
        if (o.plantedDefinitionBytes) t.definition.description += std::string(o.plantedDefinitionBytes, 'd');
        tools.push_back(dispatcher.clientTool(t, &site));
    }
    const GenReplayTool& pitchTool = replayTools.front();

    int accepted = 0, modelWritten = 0, maxCalls = 0;
    std::size_t worst = 0;
    Json failed = Json::array();
    Json winRows = Json::array();
    std::vector<std::pair<std::string, int>> windowCalls;
    for (std::size_t i = 0; i < windows.size(); ++i) {
        const auto& w = windows[i];
        auto sha = store.put(w.snapshot);
        site.window = w.id;
        site.snapshot = w.snapshot;
        site.snapshotSha256 = sha.ok() ? sha.value() : std::string();
        site.seed = o.seed * 1000003ULL + i;
        // The basis an accepted answer must carry: the tool output computed freshly on this window's snapshot.
        Json args = Json::object();
        args["window"] = w.id;
        const auto expected = pitchTool.run(w.snapshot, args, site.seed);
        const std::string expectedBasis = sha256Hex(expected.content);
        int toolCalls = 0, attempts = 0;
        bool ok = false;
        for (int attempt = 0; attempt <= 2 && !ok; ++attempt) {
            ++attempts;
            site.attempt = attempt;
            site.callId.clear();
            MockState st;
            st.site = &site;
            st.failing = o.script == "gen_f16_fail_window" && o.failWindow == static_cast<int>(i) + 1;
            st.finalTurnMode = o.finalTurnWindow == static_cast<int>(i) + 1;
            ScriptedGenMock mock(st);
            ai::StructuredRequest req;
            req.model = "mock-gen-t";
            req.system = "GEN T arm (scripted mock) window " + w.id;
            req.turns = {{"user", "{\"window\":\"" + w.id + "\",\"attempt\":" + std::to_string(attempt) + "}", {}, {}}};
            req.maxTokens = 1024;
            ai::ToolLoopOptions lo;
            lo.maxIterations = 2;              // N = 3 provider calls per attempt with the final turn
            lo.finalTurnWithoutTools = true;   // MG-1101
            lo.correlationId = "gen-f16-" + w.id + "-a" + std::to_string(attempt);
            const auto res = ai::runToolLoop(mock, req, tools, lo);
            toolCalls += res.toolCallsExecuted;
            maxCalls = std::max(maxCalls, st.calls);
            worst = std::max(worst, st.worst);
            if (!res.ok) continue;
            auto patch = Json::parse(res.text);
            ok = patch.ok() && patch.value()["window"].asString() == w.id && patch.value()["basis"].asString() == expectedBasis &&
                 patch.value()["notes"].isArray();
        }
        if (ok) {
            ++accepted;
            ++modelWritten;  // the mock path has no native fill: an accepted window is always model-written
        } else {
            failed.push(Json(w.id));
        }
        Json row = Json::object();
        row["id"] = w.id;
        row["tool_calls"] = toolCalls;
        row["attempts"] = attempts;
        row["accepted"] = ok;
        row["model_written"] = ok;
        winRows.push(row);
        windowCalls.push_back({w.id, toolCalls});
    }
    // Receipts as written to the log (a dropped row is missing there, not in memory).
    auto logged = readReceipts(runDir / kGenToolResultLog);
    run.receipts = logged.ok() ? logged.value() : std::vector<GenReceipt>{};
    const auto countIssue = checkReceiptCounts(run.receipts, windowCalls);
    const int sends = o.sendsReal ? o.sendsReal() : 0;
    const int planned = static_cast<int>(windows.size());
    run.complete = planned == 16 && accepted == 16 && modelWritten == 16 && maxCalls <= 3 && worst <= o.inputCeilingBytes && !countIssue && sends == 0;
    if (worst > o.inputCeilingBytes)
        run.failure = "gen.input_ceiling: worst-case request " + std::to_string(worst) + " bytes > ceiling " + std::to_string(o.inputCeilingBytes);
    else if (countIssue) run.failure = *countIssue;
    else if (!run.complete) run.failure = "incomplete " + std::to_string(accepted) + "/16";

    Json v = Json::object();
    v["windows_planned"] = 16;
    v["windows_model_written"] = modelWritten;
    v["windows_accepted"] = accepted;
    v["failed_windows"] = failed;
    v["max_calls_per_attempt"] = maxCalls;
    v["worst_case_request_bytes"] = static_cast<std::int64_t>(worst);
    v["input_ceiling_bytes"] = static_cast<std::int64_t>(o.inputCeilingBytes);
    v["sends_real"] = sends;
    v["receipts"] = static_cast<std::int64_t>(run.receipts.size());
    v["verdict"] = run.complete ? "complete" : "incomplete";
    if (!run.failure.empty()) v["failure"] = run.failure;
    Json result = Json::object();
    result["gen_f16"] = v;
    result["windows"] = winRows;
    run.result = result;
    return run;
}

}  // namespace mg::orch
