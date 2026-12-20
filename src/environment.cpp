#include "environment.hpp"
#include "interpreter.hpp"
#include <utility>

namespace nova {

Environment::Environment() {
    registerBuiltins(*this);
}

Environment::~Environment() {
    // A local function can capture its own binding. Break remaining cycles at session end.
    for (const auto& entry : closures) {
        if (auto function = entry.lock()) function->captures.clear();
    }
}

Environment& Environment::globals() {
    auto* scope = this;
    while (scope->parent) scope = scope->parent;
    return *scope;
}

bool Environment::containsLocal(const Token& name) const {
    return bindings.count(name.lexeme) != 0;
}

void Environment::define(const Token& name, Value value) {
    if (!bindings.emplace(name.lexeme, std::make_shared<Value>(std::move(value))).second) {
        throw RuntimeError(name.start, "Duplicate declaration of '" + name.lexeme + "'.");
    }
}

void Environment::defineFunction(std::shared_ptr<const FunctionStmt> declaration) {
    auto function = std::make_shared<Function>();
    function->declaration = std::move(declaration);
    define(function->declaration->name, function);
    if (!parent) return;

    // Snapshot visible names from nearest to farthest, sharing their mutable cells.
    for (auto* scope = this; scope->parent; scope = scope->parent) {
        function->captures.insert(scope->bindings.begin(), scope->bindings.end());
        if (scope->captures) {
            function->captures.insert(scope->captures->begin(), scope->captures->end());
        }
    }
    globals().closures.push_back(function);
}

Value& Environment::lookup(const Token& name) {
    for (auto* scope = this; scope; scope = scope->parent) {
        auto found = scope->bindings.find(name.lexeme);
        if (found != scope->bindings.end()) return *found->second;
        if (scope->captures) {
            auto captured = scope->captures->find(name.lexeme);
            if (captured != scope->captures->end()) return *captured->second;
        }
    }
    throw RuntimeError(name.start, "Undefined variable '" + name.lexeme + "'.");
}

} // namespace nova
