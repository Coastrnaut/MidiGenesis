#pragma once
// Typed error/result (C++20 replacement for std::expected). Part of mg_core: no Qt.
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace mg {

struct Error {
    std::string code;     // stable machine-readable code, e.g. "midi.truncated"
    std::string message;  // human-readable diagnostic
};

template <class T>
class Result {
public:
    Result(T value) : v_(std::move(value)) {}            // NOLINT(implicit)
    Result(Error error) : v_(std::move(error)) {}        // NOLINT(implicit)
    static Result fail(std::string code, std::string message) { return Result(Error{std::move(code), std::move(message)}); }

    bool ok() const { return std::holds_alternative<T>(v_); }
    explicit operator bool() const { return ok(); }
    const T& value() const& {
        if (!ok()) throw std::logic_error("Result::value on error: " + error().code + ": " + error().message);
        return std::get<T>(v_);
    }
    T& value() & {
        if (!ok()) throw std::logic_error("Result::value on error: " + error().code + ": " + error().message);
        return std::get<T>(v_);
    }
    // On a temporary Result the value is returned BY VALUE (moved out), so `for (auto& x : f().value())` and
    // `for (auto& x : f().take())` are safe: a reference into the temporary would dangle after the full-expression.
    T value() && {
        if (!ok()) throw std::logic_error("Result::value on error: " + error().code + ": " + error().message);
        return std::move(std::get<T>(v_));
    }
    T take() && {
        if (!ok()) throw std::logic_error("Result::take on error: " + error().code + ": " + error().message);
        return std::move(std::get<T>(v_));
    }
    const Error& error() const { return std::get<Error>(v_); }
    const T* operator->() const { return &value(); }
    T* operator->() { return &value(); }

private:
    std::variant<T, Error> v_;
};

struct Unit {};
using Status = Result<Unit>;
inline Status okStatus() { return Status(Unit{}); }

}  // namespace mg
