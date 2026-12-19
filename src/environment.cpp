#include "environment.hpp"
#include "interpreter.hpp"
#include <utility>

namespace nova {

bool Environment::containsLocal(const Token& name) const {
    return bindings.count(name.lexeme) != 0;
}

void Environment::define(const Token& name, Value value) {
    if (!bindings.emplace(name.lexeme, std::move(value)).second) {
        throw RuntimeError(name.start, "Duplicate declaration of '" + name.lexeme + "'.");
    }
}

Value& Environment::lookup(const Token& name) {
    for (auto* scope = this; scope; scope = scope->parent) {
        auto found = scope->bindings.find(name.lexeme);
        if (found != scope->bindings.end()) return found->second;
    }
    throw RuntimeError(name.start, "Undefined variable '" + name.lexeme + "'.");
}

} // namespace nova
