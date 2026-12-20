#pragma once

#include "function.hpp"
#include <iosfwd>

namespace nova {

class Environment {
public:
    Environment() = default;
    explicit Environment(Environment* enclosing) : parent(enclosing) {}
    ~Environment();
    Environment(const Environment&) = delete;
    Environment& operator=(const Environment&) = delete;

    bool containsLocal(const Token& name) const;
    void define(const Token& name, Value value);
    void defineFunction(std::shared_ptr<const FunctionStmt> declaration);
    Value& lookup(const Token& name);
    Environment& globals();

    // A call sees its captured bindings and globals, never the caller's locals.
    explicit Environment(Environment& global, const Bindings& captured)
        : parent(&global), captures(&captured) {}

    std::ostream* output = nullptr;
    unsigned callDepth = 0;

private:
    Environment* parent = nullptr;
    const Bindings* captures = nullptr;
    Bindings bindings;
    std::vector<std::weak_ptr<Function>> closures;
};

} // namespace nova
