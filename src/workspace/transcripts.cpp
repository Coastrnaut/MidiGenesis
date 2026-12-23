// Optional encrypted transcripts (MG-491). See include/midigenesis/workspace/transcripts.h and
// specs/491-mg-491-optional-encrypted-transcripts/contracts/transcripts.md.
#include "midigenesis/workspace/transcripts.h"

#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/writer_queue.h"

namespace mg::ws {

namespace {
constexpr std::int64_t kDayMs = 86'400'000;

template <class T>
Result<T> fail(const char* code, std::string message) {
    return Result<T>::fail(code, std::move(message));
}

// Redacting again must change nothing: the text reaching the vault is already redacted (MG-179).
bool alreadyRedacted(const std::string& s) { return mg::ai::redactText(s, mg::ai::PrivacyPolicy{}) == s; }

std::string encodePlain(const TranscriptText& t) {
    return std::string(kTranscriptMagic) + Json(JsonObject{{"request", Json(t.request)}, {"response", Json(t.response)}}).dump();
}
}  // namespace

UtcTime addDays(UtcTime t, int days) {
    const std::int64_t ms = t.ms + static_cast<std::int64_t>(days) * kDayMs;
    return UtcTime{ms > kMaxUtcMs ? kMaxUtcMs : ms};
}

TranscriptVault::TranscriptVault(WorkspaceStore& store, Clock clock) : store_(&store), clock_(std::move(clock)) {}

UtcTime TranscriptVault::now() const { return clock_ ? clock_() : utcNow(); }

Result<TranscriptSettings> TranscriptVault::settings() {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto s = rd.value()->transcriptSettings();
    if (!s.ok()) return s.error();
    if (!s.value()) return TranscriptSettings{};
    return TranscriptSettings{s.value()->enabled, s.value()->retentionDays};
}

Status TranscriptVault::configure(bool enabled, int retentionDays) {
    if (retentionDays < 1 || retentionDays > 365) return Status::fail("ws.transcript.retention", "retention must be 1..365 days");
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    if (auto s = tx.value()->putTranscriptSettings(TranscriptSettingsRecord{enabled, retentionDays, now()}); !s.ok()) return s;
    return tx.value()->commit();
}

Result<std::int64_t> TranscriptVault::save(std::int64_t auditSeq, const TranscriptText& text, TranscriptCipher& cipher) {
    using R = std::int64_t;
    // Preconditions on a read snapshot first, so nothing is protected (and no time spent) for a save that cannot happen.
    TranscriptSettingsRecord settingsRec;
    {
        auto rd = store_->read();
        if (!rd.ok()) return rd.error();
        auto s = rd.value()->transcriptSettings();
        if (!s.ok()) return s.error();
        if (!s.value() || !s.value()->enabled)
            return fail<R>("ws.transcript.disabled", "transcripts are off for this workspace; nothing was saved");
        settingsRec = *s.value();
    }
    const std::string plain = encodePlain(text);
    if (plain.size() > kMaxTranscriptPlaintext) return fail<R>("ws.transcript.too_large", "a transcript is limited to 1 MiB; nothing was saved");
    if (!alreadyRedacted(text.request) || !alreadyRedacted(text.response))
        return fail<R>("ws.transcript.unredacted", "the text still contains something redaction would remove; nothing was saved");
    {
        auto rd = store_->read();
        if (!rd.ok()) return rd.error();
        auto a = rd.value()->providerAudit(auditSeq);
        if (!a.ok()) return a.error();
        if (!a.value()) return fail<R>("ws.transcript.audit", "no audit entry " + std::to_string(auditSeq));
        auto existing = rd.value()->transcriptForAudit(auditSeq);
        if (!existing.ok()) return existing.error();
        if (existing.value()) return fail<R>("ws.transcript.exists", "this exchange already has a transcript");
    }
    // Protect before anything is written. A failure stores nothing: there is no plaintext path.
    auto protectedBytes = cipher.protect(plain);
    if (!protectedBytes.ok())
        return fail<R>("ws.transcript.encrypt", "the transcript could not be encrypted (" + protectedBytes.error().code + "); nothing was saved");
    if (protectedBytes.value().empty() || protectedBytes.value().size() > kMaxTranscriptCiphertext)
        return fail<R>("ws.transcript.too_large", "the encrypted transcript is out of bounds; nothing was saved");
    const UtcTime created = now();
    ProviderTranscriptRecord rec;
    rec.info.auditSeq = auditSeq;
    rec.info.scheme = cipher.scheme();
    rec.info.plaintextBytes = static_cast<std::int64_t>(plain.size());
    rec.info.cipherBytes = static_cast<std::int64_t>(protectedBytes.value().size());
    rec.info.cipherSha256 = sha256Hex(protectedBytes.value());
    rec.info.createdAt = created;
    rec.info.expiresAt = addDays(created, settingsRec.retentionDays);
    rec.ciphertext = std::move(protectedBytes.value());
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto s = tx.value()->transcriptSettings();  // re-check inside the write transaction
    if (!s.ok()) return s.error();
    if (!s.value() || !s.value()->enabled) return fail<R>("ws.transcript.disabled", "transcripts were switched off; nothing was saved");
    auto existing = tx.value()->transcriptForAudit(auditSeq);
    if (!existing.ok()) return existing.error();
    if (existing.value()) return fail<R>("ws.transcript.exists", "this exchange already has a transcript");
    auto seq = tx.value()->insertTranscript(rec);
    if (!seq.ok()) return seq.error();
    if (auto c = tx.value()->commit(); !c.ok()) return c.error();
    return seq;
}

Result<TranscriptText> TranscriptVault::open(std::int64_t seq, TranscriptCipher& cipher) {
    using T = TranscriptText;
    ProviderTranscriptRecord rec;
    {
        auto rd = store_->read();
        if (!rd.ok()) return rd.error();
        auto r = rd.value()->transcript(seq);
        if (!r.ok()) return r.error();
        if (!r.value()) return fail<T>("ws.transcript.missing", "no transcript " + std::to_string(seq));
        rec = std::move(*r.value());
    }
    if (rec.info.scheme != cipher.scheme())
        return fail<T>("ws.transcript.scheme", "the transcript was protected with " + rec.info.scheme + ", not " + cipher.scheme());
    if (sha256Hex(rec.ciphertext) != rec.info.cipherSha256)
        return fail<T>("ws.transcript.integrity", "the stored transcript was altered or damaged");
    auto plain = cipher.unprotect(rec.ciphertext);
    if (!plain.ok())
        return fail<T>("ws.transcript.decrypt", "the transcript cannot be decrypted here (" + plain.error().code +
                                                    "); it is bound to the Windows user and computer that saved it");
    const std::string& p = plain.value();
    if (p.compare(0, kTranscriptMagic.size(), kTranscriptMagic) != 0) return fail<T>("ws.transcript.format", "not a transcript");
    auto j = Json::parse(std::string_view(p).substr(kTranscriptMagic.size()));
    if (!j.ok() || !j.value().isObject()) return fail<T>("ws.transcript.format", "transcript content is malformed");
    const auto& o = j.value().asObject();
    auto rq = o.find("request");
    auto rs = o.find("response");
    if (rq == o.end() || rs == o.end() || !rq->second.isString() || !rs->second.isString())
        return fail<T>("ws.transcript.format", "transcript content is malformed");
    return TranscriptText{rq->second.asString(), rs->second.asString()};
}

Result<std::vector<TranscriptInfo>> TranscriptVault::list() {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->transcriptList();
}

Status TranscriptVault::remove(std::int64_t seq) {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto r = tx.value()->transcriptList();
    if (!r.ok()) return r.error();
    bool found = false;
    for (const auto& i : r.value()) found = found || i.seq == seq;
    if (!found) return Status::fail("ws.transcript.missing", "no transcript " + std::to_string(seq));
    if (auto s = tx.value()->eraseTranscript(seq); !s.ok()) return s;
    return tx.value()->commit();
}

Result<int> TranscriptVault::removeAll() {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto r = tx.value()->transcriptList();
    if (!r.ok()) return r.error();
    for (const auto& i : r.value())
        if (auto s = tx.value()->eraseTranscript(i.seq); !s.ok()) return s.error();
    if (auto c = tx.value()->commit(); !c.ok()) return c.error();
    return static_cast<int>(r.value().size());
}

Result<int> TranscriptVault::purgeExpired(UtcTime at) {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto expired = tx.value()->expiredTranscripts(at);
    if (!expired.ok()) return expired.error();
    for (auto seq : expired.value())
        if (auto s = tx.value()->eraseTranscript(seq); !s.ok()) return s.error();
    if (auto c = tx.value()->commit(); !c.ok()) return c.error();
    return static_cast<int>(expired.value().size());
}

Result<std::size_t> TranscriptVault::exchangeRecords() {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto rows = rd.value()->providerAuditEntries(static_cast<std::size_t>(-1));
    if (!rows.ok()) return rows.error();
    return rows.value().size();
}

Result<int> TranscriptVault::removeRecords() {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto rows = tx.value()->providerAuditEntries(static_cast<std::size_t>(-1));
    if (!rows.ok()) return rows.error();
    auto kept = tx.value()->transcriptList();
    if (!kept.ok()) return kept.error();
    for (const auto& i : kept.value())
        if (auto s = tx.value()->eraseTranscript(i.seq); !s.ok()) return s.error();
    if (auto s = tx.value()->eraseProviderAudit(now()); !s.ok()) return s.error();
    if (auto c = tx.value()->commit(); !c.ok()) return c.error();
    return static_cast<int>(rows.value().size());
}

// ---------------- MG-492 ports and export exclusion ----------------

Result<TranscriptSettings> QueuedTranscriptPort::settings() {
    return queue_.submit<TranscriptSettings>([](WorkspaceService& svc) { return TranscriptVault(svc.store()).settings(); }).get();
}
Status QueuedTranscriptPort::configure(bool enabled, int days) {
    return queue_.submit<Unit>([enabled, days](WorkspaceService& svc) { return TranscriptVault(svc.store()).configure(enabled, days); }).get();
}
Result<std::vector<TranscriptInfo>> QueuedTranscriptPort::list() {
    return queue_.submit<std::vector<TranscriptInfo>>([](WorkspaceService& svc) { return TranscriptVault(svc.store()).list(); }).get();
}
Status QueuedTranscriptPort::remove(std::int64_t seq) {
    return queue_.submit<Unit>([seq](WorkspaceService& svc) { return TranscriptVault(svc.store()).remove(seq); }).get();
}
Result<int> QueuedTranscriptPort::removeAll() {
    return queue_.submit<int>([](WorkspaceService& svc) { return TranscriptVault(svc.store()).removeAll(); }).get();
}
Result<int> QueuedTranscriptPort::purgeExpired(UtcTime at) {
    return queue_.submit<int>([at](WorkspaceService& svc) { return TranscriptVault(svc.store()).purgeExpired(at); }).get();
}

Result<std::size_t> QueuedTranscriptPort::exchangeRecords() {
    return queue_.submit<std::size_t>([](WorkspaceService& svc) { return TranscriptVault(svc.store()).exchangeRecords(); }).get();
}
Result<int> QueuedTranscriptPort::removeRecords() {
    return queue_.submit<int>([](WorkspaceService& svc) { return TranscriptVault(svc.store()).removeRecords(); }).get();
}

Result<bool> keepExchangeTranscript(WorkspaceStore& store, std::int64_t auditSeq, const TranscriptText& text, TranscriptCipher& cipher) {
    TranscriptVault vault(store);
    auto set = vault.settings();
    if (!set.ok()) return set.error();
    if (!set.value().enabled) return false;  // off: nothing is written (MG-4207 FR-003)
    auto saved = vault.save(auditSeq, text, cipher);
    if (!saved.ok()) return saved.error();
    return true;
}

template <class T, class F>
Result<T> OpenOnUseTranscriptPort::withVault(bool change, F&& f) {
    if (change && readOnly_)
        return Result<T>::fail("ws.transcript.read_only", "this song is open read-only here; transcripts can only be listed");
    std::lock_guard lock(m_);
    if (!open_) return Result<T>::fail("ws.store.closed", "no song workspace store is available for transcripts");
    auto store = open_();
    if (!store.ok()) return store.error();
    if (!store.value()) return Result<T>::fail("ws.store.closed", "the song workspace store could not be opened");
    TranscriptVault vault(*store.value());
    return f(vault);
}

Result<TranscriptSettings> OpenOnUseTranscriptPort::settings() {
    return withVault<TranscriptSettings>(false, [](TranscriptVault& v) { return v.settings(); });
}
Status OpenOnUseTranscriptPort::configure(bool enabled, int days) {
    return withVault<Unit>(true, [&](TranscriptVault& v) { return v.configure(enabled, days); });
}
Result<std::vector<TranscriptInfo>> OpenOnUseTranscriptPort::list() {
    return withVault<std::vector<TranscriptInfo>>(false, [](TranscriptVault& v) { return v.list(); });
}
Status OpenOnUseTranscriptPort::remove(std::int64_t seq) {
    return withVault<Unit>(true, [&](TranscriptVault& v) { return v.remove(seq); });
}
Result<int> OpenOnUseTranscriptPort::removeAll() {
    return withVault<int>(true, [](TranscriptVault& v) { return v.removeAll(); });
}
Result<int> OpenOnUseTranscriptPort::purgeExpired(UtcTime at) {
    return withVault<int>(true, [&](TranscriptVault& v) { return v.purgeExpired(at); });
}
Result<std::size_t> OpenOnUseTranscriptPort::exchangeRecords() {
    return withVault<std::size_t>(false, [](TranscriptVault& v) { return v.exchangeRecords(); });
}
Result<int> OpenOnUseTranscriptPort::removeRecords() {
    return withVault<int>(true, [](TranscriptVault& v) { return v.removeRecords(); });
}

const std::vector<std::string_view>& workspaceExportExclusions() {
    static const std::vector<std::string_view> tables = {"provider_transcripts", "transcript_settings"};
    return tables;
}

std::string_view exportExclusionReason() {
    return "Transcripts are optional, encrypted for one Windows account and not portable; project exports never include them "
           "or their settings (autocreator.md section 5: archives exclude keys and raw transcripts by default).";
}

}  // namespace mg::ws
