#ifndef AST_HPP
#define AST_HPP
#include <iostream>

#include "../../utils/overload.hpp"
#include "../parse/node.hpp"

namespace printer {
using namespace monac::semantic;
class ast_printer {
    std::string _m_contents{""};
    std::size_t _m_depth{0};
    void visit_literal(const value_t& val) {
        std::visit(utils::overload{
                       [this](const std::nullopt_t v) {
                           _m_contents.append("NULL\n");
                       },
                       [this](const auto& v) {
                           _m_contents.append(std::format("{}\n", v));
                       }},
                   val);
    };
    void visit_expr(const expr_t& node) {
        _m_depth++;
        std::visit(utils::overload{
                       [this](const literal* lit) {
                           if (!lit) return;
                           _m_contents.append("\n<LITERAL_NODE>\n");
                           visit_literal(lit->value);
                           _m_contents.append("</LITERAL_NODE>");
                       },
                       [this](const binary* bin) {
                           _m_contents.append("\n<BINARY_NODE>\n");
                           visit_expr(bin->lhs);
                           _m_contents.append("\n<OPERATOR>\n");
                           _m_contents.append(bin->op.value);
                           _m_contents.append("\n</OPERATOR>\n");
                           visit_expr(bin->rhs);
                           _m_contents.append("\n</BINARY_NODE>\n");
                       },
                       [this](const variable* var) {
                           _m_contents.append("\n<VARIABLE_NODE>\n");
                           _m_contents.append(var->ident);
                           _m_contents.append("\n</VARIABLE_NODE>\n");
                       },
                       [this](const postfix_unary* pfx) {
                           _m_contents.append("\n<POSTFIX_UNARY_NODE>\n");
                           visit_expr(pfx->lhs);
                           _m_contents.append("\n<OPERATOR>\n");
                           _m_contents.append(pfx->op.value);
                           _m_contents.append("\n</OPERATOR>\n");
                           _m_contents.append("\n</POSTFIX_UNARY_NODE>\n");
                       },
                       [this](const prefix_unary* pfx) {
                           _m_contents.append("\n<PREFIX_UNARY_NODE>\n");
                           _m_contents.append("\n<OPERATOR>\n");
                           _m_contents.append(pfx->op.value);
                           _m_contents.append("\n</OPERATOR>\n");
                           visit_expr(pfx->rhs);
                           _m_contents.append("\n</PREFIX_UNARY_NODE>\n");
                       },
                       [this](const expr* expr) {
                           visit_expr(expr->expression);
                       },
                       [this](const call* call) {

                       },
                       [this](const group* group) {

                       },
                       [](const std::monostate) {}},
                   node);
        _m_depth--;
    };

   public:
    ast_printer() {};

    std::string as_string(expr_t node) {
        visit_expr(node);
        return _m_contents;
    };
};
};  // namespace printer

#endif