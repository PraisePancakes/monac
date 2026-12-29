#pragma once
#include "../../utils/overload.hpp"
#include "../parse/node.hpp"
#include "env.hpp"
namespace monac::semantic {
class symbol_resolver {
    std::vector<stmt_t> _m_statements;
    environment<std::string, stmt_t> _m_symbol_table;
    std::vector<std::string> _m_errors;
    void process_expression(const expr_t& e) {
        std::visit(utils::overload{
                       [](const literal_e* lit) {},
                       [](const identifier_e* ident) {},
                       [](const binary_e* bin) {},
                       [](const prefix_unary_e* prefix) {},
                       [](const postfix_unary_e* pofix) {},
                       [](const assignment_e* ass) {},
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
                           auto* identifier = std::get<identifier_e*>(declarator_statement->ident);
                           if (!identifier) {
                               this->_m_errors.push_back("Unidentifiable symbol");
                               return;
                           }
                           if (_m_symbol_table.is_visible_symbol(identifier->ident)) {
                               this->_m_errors.push_back("Redefinition of identifier");
                               return;
                           }
                           _m_symbol_table.insert(identifier->ident, s);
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
        for (const auto& stmt : _m_statements) process_statement(stmt);
        if (!_m_errors.empty()) return std::unexpected(_m_errors);
        return std::move(_m_symbol_table);
    };
};
}  // namespace monac::semantic