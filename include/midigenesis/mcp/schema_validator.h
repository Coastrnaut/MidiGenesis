#pragma once
// Bounded JSON Schema subset for MCP tool contracts (MG-183). Contract: specs/183-mg-183-tool-registry/contracts/
// tool_registry.md. Supported keywords: type (one of object, array, string, integer, number, boolean, null), properties,
// required, additionalProperties (boolean), items, enum (scalars), minimum, maximum, minLength, maxLength, minItems, maxItems,
// pattern (ECMAScript), description, title, default and a root $schema naming draft 2020-12. Anything else is refused, so
// validation is never silently permissive. Toolservice layer: no Qt, no I/O.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::mcp {

struct ValidationIssue {
    std::string path;  // JSON pointer into the validated document ("" = root)
    std::string message;
};

inline constexpr std::size_t kMaxIssues = 20;
inline constexpr int kMaxSchemaDepth = 16;
inline constexpr std::size_t kMaxSchemaProperties = 64;
inline constexpr std::size_t kMaxBoundedStringLength = 1024u * 1024u;
inline constexpr std::size_t kMaxBoundedArrayItems = 10000;
inline constexpr std::size_t kMaxPatternBytes = 256;
inline constexpr const char* kSchemaDialect = "https://json-schema.org/draft/2020-12/schema";

struct SchemaRules {
    bool requireBounds = true;      // input schemas: closed objects, maxLength on strings, maxItems on arrays
    bool requireObjectRoot = true;  // tool schemas describe an object
};

// Checks that `schema` uses only the supported subset (and the bounds when required). Empty = acceptable.
std::vector<ValidationIssue> checkSchema(const Json& schema, const SchemaRules& rules = {});
// Validates `value` against a schema accepted by checkSchema. At most kMaxIssues issues, in document order.
std::vector<ValidationIssue> validate(const Json& schema, const Json& value);
// "/a/b~1c" style pointer segment escaping.
std::string pointerAppend(const std::string& base, const std::string& token);
std::size_t utf8Length(const std::string& s);

}  // namespace mg::mcp
