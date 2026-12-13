#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

// Positions are zero-based. Convert them to one-based positions when displaying errors.
struct SourceLocation {
    std::size_t line;
    std::size_t column;
};

class CompileError : public std::runtime_error {
public:
    CompileError(const std::string& message, SourceLocation location)
        : std::runtime_error(message), location_(location) {}

    SourceLocation location() const noexcept { return location_; }

private:
    SourceLocation location_;
};
