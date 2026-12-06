// MG-182 MCP protocol pin: the supported revision list (2026-07-28 modern, 2025-11-25 legacy) is defined once and equals the
// research record in docs/lab/reference/mcp/protocol.md (RP-186); version selection and JSON-RPC envelope rules follow the official examples in
// tests/fixtures/mcp/version_cases.json (compatibility-matrix oracle); only the six permitted error codes are ever produced.
#include "mg_test_main.h"
#include <QtTest>

#include <string>

#include "../support/mcp_test_support.h"
#include "midigenesis/mcp/protocol.h"

using namespace mg;
namespace mcp = mg::mcp;

class TestMcpProtocol : public QObject {
    Q_OBJECT
private slots:
    void revisionListIsPinned();
    void revisionListMatchesResearchRecord();
    void compatibilityFixtureCases();
    void allowedErrorCodesOnly();
    void unsupportedErrorShape();
    void oversizedAndDeepLinesRefused();
    void responseBuilders();
};

void TestMcpProtocol::revisionListIsPinned() {
    const auto& v = mcp::supportedRevisions();
    QCOMPARE(v.size(), std::size_t{2});
    QCOMPARE(QString::fromStdString(v[0]), QString("2026-07-28"));
    QCOMPARE(QString::fromStdString(v[1]), QString("2025-11-25"));
    QVERIFY(mcp::isModernRevision("2026-07-28"));
    QVERIFY(!mcp::isModernRevision("2025-11-25"));
    QVERIFY(!mcp::isModernRevision(""));
}

void TestMcpProtocol::revisionListMatchesResearchRecord() {
    const std::string doc = mgtest::readText(std::string(MG_DOCS_DIR) + "/lab/reference/mcp/protocol.md");
    QVERIFY2(!doc.empty(), "docs/lab/reference/mcp/protocol.md missing");
    QVERIFY(mgtest::documentedRevisions(doc) == mcp::supportedRevisions());
    QVERIFY(doc.find("https://modelcontextprotocol.io/specification/2026-07-28") != std::string::npos);
    QVERIFY(doc.find("https://modelcontextprotocol.io/specification/2025-11-25") != std::string::npos);
    QVERIFY(doc.find("2026-11-30") != std::string::npos);  // access date
}

void TestMcpProtocol::compatibilityFixtureCases() {
    auto fx = Json::parse(mgtest::readText(std::string(MG_FIXTURE_DIR) + "/mcp/version_cases.json"));
    QVERIFY(fx.ok());
    const auto fails = mgtest::runVersionCases(fx.value());
    std::string all;
    for (const auto& f : fails) all += f + "\n";
    QVERIFY2(fails.empty(), all.c_str());
}

void TestMcpProtocol::allowedErrorCodesOnly() {
    for (int c : {-32700, -32600, -32601, -32602, -32603, -32022}) QVERIFY(mcp::isAllowedErrorCode(c));
    for (int c : {-32000, -32001, -32002, -32019, -32020, -32021, -32042, -32099, 0, 1, -1}) QVERIFY(!mcp::isAllowedErrorCode(c));
}

void TestMcpProtocol::unsupportedErrorShape() {
    auto e = mcp::unsupportedRevisionError(Json("1900-01-01"));
    QCOMPARE(e.code, -32022);
    QCOMPARE(QString::fromStdString(e.message), QString("Unsupported protocol version"));
    QCOMPARE(e.data["supported"].size(), std::size_t{2});
    QCOMPARE(QString::fromStdString(e.data["requested"].asString()), QString("1900-01-01"));
    auto m = mcp::missingMetadataError("x");
    QCOMPARE(m.code, -32602);
    QCOMPARE(m.data["supported"].size(), std::size_t{2});
}

void TestMcpProtocol::oversizedAndDeepLinesRefused() {
    std::string big = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ping\",\"params\":{\"pad\":\"" + std::string(mcp::kMaxMessageBytes, 'a') + "\"}}";
    auto e = mcp::parseMessageLine(big);
    QVERIFY(e.error && e.error->code == mcp::code::ParseError);
    std::string deep = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ping\",\"params\":{\"a\":" + std::string(200, '[') + std::string(200, ']') + "}}";
    auto d = mcp::parseMessageLine(deep);
    QVERIFY(d.error && d.error->code == mcp::code::ParseError);
    auto empty = mcp::parseMessageLine("");
    QVERIFY(empty.error && empty.error->code == mcp::code::ParseError);
}

void TestMcpProtocol::responseBuilders() {
    auto r = mcp::resultResponse(Json(3), Json::object());
    QCOMPARE(QString::fromStdString(r.dump()), QString("{\"id\":3,\"jsonrpc\":\"2.0\",\"result\":{}}"));
    auto e = mcp::errorResponse(Json(), mcp::ProtocolError{mcp::code::ParseError, "Parse error", Json()});
    QCOMPARE(QString::fromStdString(e.dump()), QString("{\"error\":{\"code\":-32700,\"message\":\"Parse error\"},\"id\":null,\"jsonrpc\":\"2.0\"}"));
    QVERIFY(e.dump().find('\n') == std::string::npos);
}

MG_QTEST_APPLESS_MAIN(test_mcp_protocol, TestMcpProtocol)
#include "test_mcp_protocol.moc"
