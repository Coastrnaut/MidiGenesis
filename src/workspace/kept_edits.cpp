#include "midigenesis/workspace/kept_edits.h"

#include <algorithm>
#include <filesystem>
#include <system_error>
#include <utility>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/disk_fault.h"
#include "midigenesis/workspace/ids.h"

// MG-4370: see kept_edits.h.
namespace mg::ws {
namespace {

constexpr std::size_t kIdLength = 16;
constexpr std::size_t kMaxNamesBytes = 160;

// At most `max` bytes, never ending inside a character.
std::string cut(const std::string& text, std::size_t max) {
    if (text.size() <= max) return text;
    std::size_t end = max;
    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) --end;
    return text.substr(0, end);
}

bool validId(std::string_view id) {
    return id.size() == kIdLength &&
           std::all_of(id.begin(), id.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

std::filesystem::path keptFolder(const std::string& folder) { return pathFromUtf8(folder) / kKeptEditsFolder; }

std::filesystem::path keptFile(const std::string& folder, std::string_view id) {
    return keptFolder(folder) / (std::string(id) + ".json");
}

Json toFile(const KeptEdit& e) {
    Json reason = Json::object();
    reason["code"] = e.reasonCode;
    reason["words"] = e.reasonWords;
    Json steps = Json::array();
    for (const auto& s : e.steps) steps.push(Json(s));
    Json j = Json::object();
    j["schema"] = kKeptEditSchema;
    j["id"] = e.id;
    j["state"] = e.refused ? "refused" : "not_stored_yet";
    j["created"] = formatUtc(e.created);
    j["workspace"] = e.workspace;
    j["branch"] = e.branch;
    j["base_revision"] = e.baseRevision;
    j["reason"] = std::move(reason);
    j["steps"] = std::move(steps);
    j["steps_left_out"] = static_cast<std::int64_t>(e.stepsLeftOut);
    j["song"] = toJson(e.song);
    return j;
}

Result<KeptEdit> damaged(const char* why) { return Result<KeptEdit>::fail("ws.kept.read", why); }

Result<KeptEdit> fromFile(const std::string& text, const std::string& id) {
    auto parsed = Json::parse(text, Json::ownTextLimits(kMaxProjectFileBytes));  // MG-4922: without line breaks a value can be 2 bytes
    if (!parsed.ok()) return parsed.error();
    Json j = std::move(parsed).take();
    if (!j.isObject()) return damaged("not a kept edit");
    const std::string sum = std::as_const(j)["sha256"].asString();
    j.mutObject().erase("sha256");
    if (sum != sha256Hex(j.dump())) return damaged("the file was changed or is not complete");
    const Json& in = j;
    if (in["schema"].asString() != kKeptEditSchema || in["id"].asString() != id) return damaged("not a kept edit");
    auto created = parseUtc(in["created"].asString());
    if (!created.ok()) return created.error();
    auto song = compositionFromJson(in["song"]);
    if (!song.ok()) return song.error();
    KeptEdit e;
    e.id = id;
    e.refused = in["state"].asString() == "refused";
    e.created = created.value();
    e.workspace = in["workspace"].asString();
    e.branch = in["branch"].asString();
    e.baseRevision = in["base_revision"].asString();
    e.reasonCode = in["reason"]["code"].asString();
    e.reasonWords = in["reason"]["words"].asString();
    for (const auto& s : in["steps"].asArray()) e.steps.push_back(s.asString());
    e.stepsLeftOut = static_cast<std::size_t>(std::max<std::int64_t>(0, in["steps_left_out"].asInt()));
    e.song = std::move(song).take();
    return e;
}

}  // namespace

Status writeKeptEdit(const std::string& folder, KeptEdit& edit) {
    if (edit.id.empty()) {
        auto unique = processIdGenerator().nextUuid();
        if (!unique.ok()) return Status::fail("ws.kept.write", unique.error().message);
        edit.id = sha256Hex(unique.value().toString()).substr(0, kIdLength);
    }
    if (!validId(edit.id)) return Status::fail("ws.kept.write", "the kept edit has no valid id");
    if (edit.steps.size() > kMaxKeptEditSteps) {
        const std::size_t extra = edit.steps.size() - kMaxKeptEditSteps;
        edit.steps.erase(edit.steps.begin(), edit.steps.begin() + static_cast<std::ptrdiff_t>(extra));
        edit.stepsLeftOut += extra;
    }
    for (auto& s : edit.steps) s = cut(s, kMaxKeptEditStepBytes);
    if (containsRawPath(edit.reasonWords)) edit.reasonWords = "the save failed";
    edit.reasonWords = cut(edit.reasonWords, kMaxKeptEditReasonBytes);

    std::error_code ec;
    std::filesystem::create_directories(keptFolder(folder), ec);
    if (ec) return Status::fail("ws.kept.write", "the folder for kept edits cannot be made");
    Json j = toFile(edit);
    const std::string sum = sha256Hex(j.dump());
    j["sha256"] = sum;
    const std::string text = j.dump();
    Status st = checkProjectText(text);  // MG-4922: a file that cannot be read back is no kept edit
    // No safety copy of the earlier file: a removed kept edit must not leave its music behind.
    if (st.ok()) st = writeTextAtomic(pathToUtf8(keptFile(folder, edit.id)), text, false);
    if (!st.ok())
        return Status::fail("ws.kept.write", "the kept edit cannot be written (" + st.error().code + ")");
    return okStatus();
}

KeptEdits readKeptEdits(const std::string& folder, std::string_view workspace) {
    KeptEdits out;
    std::error_code ec;
    std::filesystem::directory_iterator it(keptFolder(folder), ec);
    if (ec) return out;
    for (const std::filesystem::directory_iterator end; it != end; it.increment(ec)) {
        if (ec) break;
        const std::filesystem::path file = it->path();
        const std::string id = pathToUtf8(file.stem());
        if (file.extension() != ".json" || !validId(id)) continue;  // not a file of ours
        auto text = readText(pathToUtf8(file), kMaxProjectFileBytes);
        auto edit = text.ok() ? fromFile(text.value(), id) : Result<KeptEdit>(text.error());
        if (!edit.ok()) {
            out.unreadable.push_back(pathToUtf8(file.filename()));
        } else if (edit->workspace == workspace) {
            out.edits.push_back(std::move(edit).take());
        }
    }
    std::sort(out.unreadable.begin(), out.unreadable.end());
    std::sort(out.edits.begin(), out.edits.end(), [](const KeptEdit& a, const KeptEdit& b) {
        return a.created != b.created ? a.created < b.created : a.id < b.id;
    });
    return out;
}

Status removeKeptEdit(const std::string& folder, std::string_view id) {
    if (!validId(id)) return Status::fail("ws.kept.remove", "the kept edit has no valid id");
    std::error_code ec;
    std::filesystem::remove(keptFile(folder, id), ec);
    if (ec) return Status::fail("ws.kept.remove", "the kept edit cannot be removed");
    std::error_code ignored;
    std::filesystem::remove(keptFolder(folder), ignored);  // only when it is empty
    return okStatus();
}

std::string keptEditNames(const KeptEdit& edit) {
    std::string out;
    std::size_t used = 0;
    for (const auto& s : edit.steps) {
        const std::string piece = out.empty() ? s : "; " + s;
        if (!out.empty() && out.size() + piece.size() > kMaxNamesBytes) break;
        out += piece;
        ++used;
    }
    const std::size_t more = edit.steps.size() - used + edit.stepsLeftOut;
    if (more > 0) out += " (+" + std::to_string(more) + " more)";
    return out.empty() ? std::string("edit") : out;
}

}  // namespace mg::ws
