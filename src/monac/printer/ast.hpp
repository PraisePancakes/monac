#ifndef AST_HPP
#define AST_HPP
#include <iostream>

#include "../../utils/overload.hpp"
#include "../parse/node.hpp"

namespace printer {
using namespace monac::semantic;
class ast_printer {
    std::string _m_contents{""};
    void append_line(std::string_view text, int depth) {
        _m_contents.append(depth, ' ');
        _m_contents.append(text);
        _m_contents.append("\n");
    }
    void visit_literal(const value_t& val, int depth) {
        std::visit(utils::overload{
                       [this, depth](const std::nullopt_t v) {
                           append_line("NULL", depth);
                       },
                       [this, depth](const auto& v) {
                           append_line(std::format("{}", v), depth);
                       }},
                   val);
    };
    void visit_expr(const expr_t& node, int depth = 0) {
        std::visit(utils::overload{
                       [this, depth](const literal_e* lit) {
                           append_line("<LITERAL_NODE>", depth);
                           visit_literal(lit->value, depth + 1);
                           append_line("</LITERAL_NODE>", depth);
                       },
                       [this, depth](const binary_e* bin) {
                           append_line("<BINARY_NODE>", depth);
                           visit_expr(bin->lhs, depth + 1);
                           append_line("<OPERATOR>", depth + 1);
                           append_line(bin->op.value, depth + 2);
                           append_line("</OPERATOR>", depth + 1);
                           visit_expr(bin->rhs, depth + 1);
                           append_line("</BINARY_NODE>", depth);
                       },
                       [this, depth](const identifier_e* ident) {
                           append_line("<IDENTIFIER_NODE>", depth);
                           append_line(ident->ident, depth + 1);
                           append_line("</IDENTIFIER_NODE>", depth);
                       },
                       [this, depth](const postfix_unary_e* pfx) {
                           append_line("<POSTFIX_UNARY_NODE>", depth);
                           visit_expr(pfx->lhs, depth + 1);
                           append_line("<OPERATOR>", depth);
                           append_line(pfx->op.value, depth + 1);
                           append_line("</OPERATOR>", depth);
                           append_line("</POSTFIX_UNARY_NODE>", depth);
                       },
                       [this, depth](const prefix_unary_e* pfx) {
                           append_line("<PREFIX_UNARY_NODE>", depth);
                           append_line("<OPERATOR>", depth);
                           append_line(pfx->op.value, depth + 1);
                           append_line("</OPERATOR>", depth);
                           visit_expr(pfx->rhs, depth + 1);
                           append_line("</PREFIX_UNARY_NODE>", depth);
                       },
                       [this, depth](const call_e* call) {
                           append_line("<CALL_NODE>", depth);
                           append_line(call->ident, depth);
                           for (auto i{0uz}; i < call->args.size(); i++) {
                               append_line(std::format("arg {}", i), depth);
                               visit_expr(call->args[i], depth + 1);
                           }
                           append_line("</CALL_NODE>", depth);
                       },
                       [this, depth](const assignment_e* ass) {
                           // yes the param is named ass -_-
                           append_line("<ASSIGNMENT_NODE>", depth);
                           visit_expr(ass->target, depth + 1);
                           append_line("<OPERATOR>", depth);
                           append_line(ass->op.value, depth + 1);
                           append_line("</OPERATOR>", depth);
                           visit_expr(ass->rhs, depth + 1);
                           append_line("</ASSIGNMENT_NODE>", depth);
                       },
                       [this, depth](const group_e* group) {
                           append_line("<GROUP_NODE>", depth);
                           visit_expr(group->expression, depth + 1);
                           append_line("</GROUP_NODE>", depth);
                       },
                       [](const std::monostate) {}},
                   node);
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