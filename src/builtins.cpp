#include "builtins.hpp"
#include "interpreter.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <istream>
#include <ostream>

namespace nova {

void registerBuiltins(Environment& globals) {
    static const Builtin library[] = {
        {"type", 1}, {"str", 1}, {"num", 1}, {"bool", 1},
        {"len", 1}, {"push", 2}, {"pop", 1}, {"input", 1},
        {"abs", 1}, {"min", 2}, {"max", 2}, {"sqrt", 1}, {"pow", 2},
        {"floor", 1}, {"ceil", 1}, {"round", 1}
    };
    for (const auto& entry : library) {
        auto function = std::make_shared<Function>();
        function->builtin = entry;
        globals.define(Token{TokenType::Identifier, entry.name, {}, {}}, function);
    }
}

namespace {
std::string typeName(const Value& value) {
    if (std::holds_alternative<std::monostate>(value)) return "null";
    if (std::holds_alternative<double>(value)) return "number";
    if (std::holds_alternative<bool>(value)) return "boolean";
    if (std::holds_alternative<std::string>(value)) return "string";
    if (std::holds_alternative<ArrayPtr>(value)) return "array";
    return "function";
}

double convertNumber(const Value& value, Position position) {
    if (auto n = std::get_if<double>(&value)) return *n;
    if (auto flag = std::get_if<bool>(&value)) return *flag ? 1.0 : 0.0;
    if (auto text = std::get_if<std::string>(&value)) {
        double n = 0;
        const auto end = text->data() + text->size();
        const auto result = std::from_chars(text->data(), end, n);
        if (result.ec == std::errc{} && result.ptr == end && std::isfinite(n)) return n;
    }
    throw RuntimeError(position, "Cannot convert value to number.");
}

bool convertBoolean(const Value& value, Position position) {
    if (auto flag = std::get_if<bool>(&value)) return *flag;
    if (auto n = std::get_if<double>(&value)) return *n != 0;
    if (auto text = std::get_if<std::string>(&value)) {
        if (*text == "true") return true;
        if (*text == "false") return false;
    }
    throw RuntimeError(position, "Cannot convert value to boolean.");
}

double math(const std::string& name, const std::vector<Value>& args, Position position) {
    for (const auto& arg : args) {
        if (!std::holds_alternative<double>(arg)) {
            throw RuntimeError(position, name + " expects numeric arguments.");
        }
    }
    const double x = std::get<double>(args[0]);
    if (name == "abs") return std::abs(x);
    if (name == "floor") return std::floor(x);
    if (name == "ceil") return std::ceil(x);
    if (name == "round") return std::round(x);
    if (name == "sqrt") {
        if (x < 0) throw RuntimeError(position, "sqrt requires a non-negative number.");
        return std::sqrt(x);
    }
    const double y = std::get<double>(args.at(1));
    if (name == "min") return std::min(x, y);
    if (name == "max") return std::max(x, y);
    if (name != "pow") throw RuntimeError(position, "Unknown math function.");
    const double result = std::pow(x, y);
    if (!std::isfinite(result)) throw RuntimeError(position, "Invalid or overflowing power.");
    return result;
}
} // namespace

Value callBuiltin(const Builtin& builtin, const std::vector<Value>& arguments,
                  Position position, std::istream& input, std::ostream& output) {
    const auto& name = builtin.name;
    if (arguments.size() != builtin.arity) throw RuntimeError(position, "Invalid argument count.");
    const auto& first = arguments.at(0);
    if (name == "type") return typeName(first);
    if (name == "str") return formatValue(first);
    if (name == "num") return convertNumber(first, position);
    if (name == "bool") return convertBoolean(first, position);
    if (name == "input") {
        auto prompt = std::get_if<std::string>(&first);
        if (!prompt) throw RuntimeError(position, "input expects a string prompt.");
        output << *prompt << std::flush;
        std::string line;
        if (!std::getline(input, line)) {
            if (input.eof()) return std::string{};
            throw RuntimeError(position, "Failed to read input.");
        }
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return line;
    }
    if (name == "len") {
        if (auto text = std::get_if<std::string>(&first)) return double(text->size());
        if (auto array = std::get_if<ArrayPtr>(&first)) return double((*array)->elements.size());
        throw RuntimeError(position, "len expects a string or array.");
    }
    if (name == "push" || name == "pop") {
        auto array = std::get_if<ArrayPtr>(&first);
        if (!array) throw RuntimeError(position, name + " expects an array.");
        auto& elements = (*array)->elements;
        if (name == "push") {
            if (createsCycle(*array, arguments[1])) {
                throw RuntimeError(position, "Cyclic array reference.");
            }
            elements.push_back(arguments[1]);
            return double(elements.size());
        }
        if (elements.empty()) throw RuntimeError(position, "Cannot pop an empty array.");
        Value result = std::move(elements.back());
        elements.pop_back();
        return result;
    }
    return math(name, arguments, position);
}

} // namespace nova
