#pragma once
#include "../../utils/overload.hpp"
#include "../parse/node.hpp"
#include "env.hpp"
namespace monac::semantic {

class resolution_error final : public std::exception {
    std::string _m_what;

   public:
    resolution_error() : _m_what{""} {};
    resolution_error(const resolution_error&) = default;
    resolution_error(resolution_error&&) = default;
    resolution_error& operator=(const resolution_error&) = default;
    resolution_error& operator=(resolution_error&&) = default;
    ~resolution_error() = default;
    resolution_error(const std::string& what, unsigned int x, unsigned int y) : _m_what{std::format("[MONAC-RESOLUTION-ERROR]: {} at line {}:{}", what, y, x)} {};
    [[nodiscard]] const char* what() const noexcept override {
        return _m_what.c_str();
    };
};
class symbol_resolver {
    std::vector<stmt_t> _m_statements;
    environment<std::string, stmt_t> _m_symbol_table;
    std::vector<std::string> _m_errors;

    void report(const std::string& str, const token tok) {
        throw resolution_error(str, tok.location.x, tok.location.y);
    }
    void process_expression(const expr_t& e) {
        std::visit(utils::overload{
                       [](const literal_e* lit) {},
                       [](const identifier_e* ident) {},
                       [](const binary_e* bin) {},
                       [](const prefix_unary_e* prefix) {},
                       [](const postfix_unary_e* pofix) {},
                       [this](const assignment_e* ass) {
                       },
                       [](const group_e* group) {},
                       [](const call_e* call) {},
                       [](const subscript_e* subs) {},
                       [](const std::monostate) {}},
                   e);
    }
    void process_statement(const stmt_t& s) {
        std::visit(utils::overload{
                       [this](const expr_s* expr_statement) {
                           process_expression(expr_statement->expression);
                       },
                       [](const if_s* if_statement) {},
                       [](const block_s* block_statement) {},
                       [this](const decl_s* declaration_statement) {
                           for (const auto& decl : declaration_statement->decl_list)
                               process_statement(decl);
                       },
                       [](const func_s* function_statement) {},
                       [this, &s](const declarator_s* declarator_statement) {
                           auto* identifier = declarator_statement->ident;
                           if (!identifier) {
                               report(std::format("Unidentifiable symbol {}", identifier->ident.value), identifier->ident);
                               return;
                           }
                           if (_m_symbol_table.is_visible_symbol(identifier->ident.value)) {
                               report(std::format("Redefinition of identifier {}", identifier->ident.value), identifier->ident);
                               return;
                           }
                           _m_symbol_table.insert(identifier->ident.value, s);
                       },
                       [](const std::monostate) {}},
                   s);
    };

   public:
    symbol_resolver(const std::vector<stmt_t>& stmts) : _m_statements{stmts} {};
    symbol_resolver() = default;
    symbol_resolver(const symbol_resolver&) = delete;
    symbol_resolver& operator=(const symbol_resolver&) = delete;
    symbol_resolver(symbol_resolver&&) = default;
    symbol_resolver& operator=(symbol_resolver&&) = default;
    ~symbol_resolver() = default;

    std::expected<environment<std::string, stmt_t>, std::vector<std::string>> process() {
        for (const auto& stmt : _m_statements) {
            try {
                process_statement(stmt);
            } catch (const resolution_error& err) {
                _m_errors.push_back(err.what());
            }
        }
        if (!_m_errors.empty()) return std::unexpected(_m_errors);
        return std::move(_m_symbol_table);
    };
};
}  // namespace monac::semantic