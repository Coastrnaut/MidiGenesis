// MG-1150: the sealed order file mg.ne6_order/1 (research D4) and the block plan per kind (research D5).
#include "ne6.h"

#include "midigenesis/core/project.h"

#include <fstream>
#include <iterator>
#include <limits>
#include <sstream>

namespace mgevidence::ne6 {

std::string fileSha256(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw Refusal("ne6.input_unreadable", "cannot read " + file.generic_string());
    const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return mg::sha256Hex(bytes);
}

namespace {

bool briefIdOk(const std::string& s) {
    if (s.empty() || s.size() > 64) return false;
    for (char c : s) {
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!ok) return false;
    }
    return true;
}

[[noreturn]] void invalid(int line, const std::string& why) {
    throw Refusal("ne6.order_invalid", "line " + std::to_string(line) + ": " + why);
}

}  // namespace

Order readOrder(const std::filesystem::path& file, const std::string& sealedSha256) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw Refusal("ne6.input_unreadable", "cannot read order " + file.generic_string());
    const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    Order order;
    order.sha256 = mg::sha256Hex(bytes);
    if (order.sha256 != sealedSha256) throw Refusal("ne6.sealed_order_changed", "sealed order changed");

    if (bytes.find('\r') != std::string::npos) invalid(1, "CR found; LF line endings only");
    std::vector<std::string> lines;
    std::string cur;
    for (char c : bytes) {
        if (c == '\n') {
            lines.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) invalid(static_cast<int>(lines.size()) + 1, "last line has no LF");
    if (lines.empty()) invalid(1, "missing header");
    const std::string prefix = "# mg.ne6_order/1 stream=";
    if (lines[0].rfind(prefix, 0) != 0) invalid(1, "header must be '# mg.ne6_order/1 stream=<kind>'");
    order.stream = lines[0].substr(prefix.size());
    if (order.stream != "pilot" && order.stream != "dev" && order.stream != "core" && order.stream != "extension" &&
        order.stream != "verification")
        invalid(1, "unknown stream '" + order.stream + "'");
    for (std::size_t i = 1; i < lines.size(); ++i) {
        const int ln = static_cast<int>(i) + 1;
        std::istringstream ls(lines[i]);
        std::string no, brief, orient, extra;
        if (!(ls >> no >> brief >> orient) || (ls >> extra)) invalid(ln, "expected '<pair_no> <brief_id> <orientation>'");
        if (lines[i] != no + " " + brief + " " + orient) invalid(ln, "fields must be separated by one space");
        const int expected = static_cast<int>(order.pairs.size()) + 1;
        if (no != std::to_string(expected)) invalid(ln, "pair_no must be " + std::to_string(expected));
        if (!briefIdOk(brief)) invalid(ln, "brief_id must be 1..64 of [A-Za-z0-9_-]");
        if (orient != "AB" && orient != "BA") invalid(ln, "orientation must be AB or BA");
        order.pairs.push_back(Pair{expected, brief, orient});
    }
    if (order.stream == "verification" && !order.pairs.empty())
        invalid(2, "a verification order holds no pairs");
    return order;
}

int pairsPerBlock(const std::string& stream, const Params& params) {
    if (stream == "core" || stream == "extension") return 10;
    if (stream == "pilot") return 8;
    if (stream == "dev") return static_cast<int>(params.s);
    return 0;
}

namespace {

std::int64_t mul(std::int64_t a, std::int64_t b, const std::string& what) {
    if (a < 0 || b < 0 || (a != 0 && b > std::numeric_limits<std::int64_t>::max() / a))
        throw Refusal("ne6.amount_overflow", what + " does not fit in int64 micro-USD");
    return a * b;
}

}  // namespace

Plan planBlocks(const Order& order, const Params& params) {
    Plan plan;
    plan.pairsPerBlock = pairsPerBlock(order.stream, params);
    std::int64_t amount = 0;
    if (order.stream == "core" || order.stream == "extension") amount = mul(20, params.uMicros, "20U");
    else if (order.stream == "pilot") amount = mul(16, params.uMicros, "16U");
    else if (order.stream == "dev") amount = mul(mul(2, params.s, "2s"), params.uDevMicros, "2sU_dev");
    else amount = params.vMicros;
    if (order.stream == "verification") {
        plan.blocks.push_back(Block{"verification-1", "verification", {}, amount});
        return plan;
    }
    const std::size_t per = static_cast<std::size_t>(plan.pairsPerBlock);
    for (std::size_t i = 0; i < order.pairs.size(); i += per) {
        Block b;
        b.id = order.stream + "-" + std::to_string(plan.blocks.size() + 1);
        b.kind = order.stream;
        for (std::size_t j = i; j < order.pairs.size() && j < i + per; ++j) b.pairs.push_back(order.pairs[j]);
        b.amountMicros = amount;
        plan.blocks.push_back(std::move(b));
    }
    const std::size_t rem = order.pairs.size() % per;
    if (order.pairs.empty()) plan.shortCount = plan.pairsPerBlock;
    else if (rem != 0) plan.shortCount = static_cast<int>(per - rem);
    return plan;
}

}  // namespace mgevidence::ne6
