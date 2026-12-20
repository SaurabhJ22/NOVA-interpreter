#pragma once

#include "ast.hpp"
#include "builtins.hpp"
#include <unordered_map>

namespace nova {

using Bindings = std::unordered_map<std::string, std::shared_ptr<Value>>;

struct Function {
    std::shared_ptr<const FunctionStmt> declaration;
    Bindings captures;
    std::optional<Builtin> builtin;
};

} // namespace nova
