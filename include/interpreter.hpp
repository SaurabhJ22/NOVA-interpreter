#pragma once

#include "ast.hpp"
#include <stdexcept>

namespace nova {

class RuntimeError : public std::runtime_error {
public:
    RuntimeError(Position position, const std::string& message);
    Position position;
};

Value evaluate(const Expr& expression);

} // namespace nova
