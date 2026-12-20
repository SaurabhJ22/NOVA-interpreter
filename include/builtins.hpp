#pragma once

#include "token.hpp"
#include "value.hpp"
#include <iosfwd>

namespace nova {

class Environment;

struct Builtin {
    std::string name;
    std::size_t arity;
};

void registerBuiltins(Environment& globals);
Value callBuiltin(const Builtin& builtin, const std::vector<Value>& arguments,
                  Position position, std::istream& input, std::ostream& output);

} // namespace nova
