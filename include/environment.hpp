#pragma once

#include "token.hpp"
#include "value.hpp"
#include <unordered_map>

namespace nova {

class Environment {
public:
    Environment() = default;
    explicit Environment(Environment* parent) : parent(parent) {}
    Environment(const Environment&) = delete;
    Environment& operator=(const Environment&) = delete;

    bool containsLocal(const Token& name) const;
    void define(const Token& name, Value value);
    Value& lookup(const Token& name);

private:
    // A block's caller owns its enclosing scope for the entire block execution.
    Environment* parent = nullptr;
    std::unordered_map<std::string, Value> bindings;
};

} // namespace nova
