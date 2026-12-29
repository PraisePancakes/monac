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
                       [this, depth](const std::nullopt_t) {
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
                           append_line(ident->ident.value, depth + 1);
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
                           visit_expr(call->callee, depth);
                           for (auto i{0uz}; i < call->args.size(); i++) {
                               append_line(std::format("arg {}", i), depth);
                               visit_expr(call->args[i], depth + 1);
                           }
                           append_line("</CALL_NODE>", depth);
                       },
                       [this, depth](const subscript_e* se) {
                           append_line("<SUBSCRIPT_NODE>", depth);
                           visit_expr(se->outer, depth);
                           for (auto i{0uz}; i < se->args.size(); i++) {
                               append_line(std::format("arg {}", i), depth);
                               visit_expr(se->args[i], depth + 1);
                           }
                           append_line("</SUBSCRIPT_NODE>", depth);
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

    void print_qualifiers(const qualifier& qual, std::size_t depth) {
        if (qual.contains(qualifier::field::MUT))
            append_line("<QUALIFIER>MUT</QUALIFIER>", depth);

        if (qual.contains(qualifier::field::VOLATILE))
            append_line("<QUALIFIER>VOLATILE</QUALIFIER>", depth);
    }

    void visit_type(const decl_type& type, int depth = 0) {
        std::visit(utils::overload{
                       [this, depth](const fundamental& node) {
                           append_line("<FUNDAMENTAL_TYPE>", depth);
                           print_qualifiers(node.qual, depth + 1);
                           append_line(std::format("<NAME>{}</NAME>", node.type.value), depth + 1);
                           append_line("</FUNDAMENTAL_TYPE>", depth);
                       },

                       [this, depth](const pointer& node) {
                           append_line("<POINTER_TYPE>", depth);
                           print_qualifiers(node.qual, depth + 1);
                           if (node.child)
                               visit_type(*node.child, depth + 1);
                           append_line("</POINTER_TYPE>", depth);
                       },

                       [this, depth](const array& node) {
                           append_line("<ARRAY_TYPE>", depth);
                           print_qualifiers(node.qual, depth + 1);
                           if (node.size)
                               append_line(std::format("<SIZE>{}</SIZE>", *node.size), depth + 1);
                           if (node.child)
                               visit_type(*node.child, depth + 1);
                           append_line("</ARRAY_TYPE>", depth);
                       }},
                   type);
    }
    void visit_stmt(const stmt_t& node, int depth = 0) {
        std::visit(utils::overload{
                       [this, depth](const decl_s* decl) {
                           append_line("<DECLARATION_NODE>", depth);
                           append_line("[TYPE]", depth);
                           visit_type(*decl->type, depth);
                           for (auto i{0uz}; i < decl->decl_list.size(); i++) {
                               append_line(std::format("Declarator {}:", i), depth);
                               visit_stmt(decl->decl_list[i], depth);
                           }
                           append_line("</DECLARATION_NODE>", depth);
                       },
                       [this, depth](const declarator_s* declarator) {
                           if (!declarator) return;
                           append_line("<DECLARATOR_NODE>", depth);
                           visit_expr(declarator->ident);
                           append_line("[TYPE_BINDING]", depth);
                           visit_type(*declarator->bind);
                           append_line("[VALUE]", depth);
                           if (declarator->value)
                               visit_expr(declarator->value.value());
                           else
                               append_line("{}", depth);
                           append_line("</DECLARATOR_NODE>", depth);
                       },
                       [this, depth](const expr_s* expr_stmt) {
                           append_line("<EXPRESSION_NODE>", depth);
                           visit_expr(expr_stmt->expression, depth + 1);
                           append_line("</EXPRESSION_NODE>", depth);
                       },
                       [this, depth](const if_s* if_stmt) {
                           append_line("<IF_NODE>", depth);
                           append_line("[CONDITION]", depth);
                           visit_expr(if_stmt->condition, depth);
                           append_line("[BODY]", depth);
                           visit_stmt(if_stmt->if_branch, depth);
                           append_line("</IF_NODE>", depth);
                           if (if_stmt->else_branch.has_value()) {
                               append_line("<ELSE_NODE>", depth);
                               visit_stmt(if_stmt->else_branch.value(), depth);
                               append_line("</ELSE_NODE>", depth);
                           }
                       },
                       [this, depth](const func_s* func) {
                           append_line("<FUNCTION_NODE>", depth);
                           append_line("[FUNCTION NAME]", depth);
                           visit_expr(func->ident, depth);
                           append_line("[FUNCTION PARAMS]", depth);
                           for (auto i{0uz}; i < func->parameters.size(); i++) {
                               append_line(std::format("Parameter {}:", i), depth);
                               visit_stmt(func->parameters[i], depth);
                           }
                           append_line("[FUNCTION RETURN TYPE]", depth);
                           visit_type(*func->type, depth);
                           append_line("[FUNCTION BODY]", depth);
                           visit_stmt(func->body, depth);
                           append_line("</FUNCTION_NODE>", depth);
                       },
                       [this, depth](const block_s* blck) {
                           append_line("<BLOCK_NODE>", depth);
                           for (const auto& s : blck->statements) visit_stmt(s, depth + 1);
                           append_line("</BLOCK_NODE>", depth);
                       },
                       [this, depth](const std::monostate) {
                           append_line("<UNSUPPORTED_NODE>", depth);

                           append_line("</UNSUPPORTED_NODE>", depth);
                       }},
                   node);
    }

    std::vector<stmt_t> statements;

   public:
    ast_printer(const std::vector<stmt_t>& statements)
        : statements{statements} {};

    std::string as_string() {
        for (const auto& n : statements) {
            visit_stmt(n);
        }
        return _m_contents;
    };
};
};  // namespace printer

#endif