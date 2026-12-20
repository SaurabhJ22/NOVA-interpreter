#pragma once

#include "ast.hpp"
#include "environment.hpp"
#include <iosfwd>
#include <stdexcept>

namespace nova {

class RuntimeError : public std::runtime_error {
public:
    RuntimeError(Position position, const std::string& message);
    Position position;
    std::shared_ptr<const std::string> source;
};

Value evaluate(const Expr& expression);
Value evaluate(const Expr& expression, Environment& scope);
void execute(const Program& program, Environment& scope, std::ostream& output);

} // namespace nova
