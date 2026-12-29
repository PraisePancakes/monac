#ifndef NODE_HPP
#define NODE_HPP
#include <iostream>
#include <variant>
#include <vector>

#include "../../defs.hpp"
#include "../tokens.hpp"
#include "type.hpp"
namespace monac::semantic {

#define EXPR_NODE_LIST \
    X(literal_e)       \
    X(identifier_e)    \
    X(binary_e)        \
    X(prefix_unary_e)  \
    X(postfix_unary_e) \
    X(assignment_e)    \
    X(group_e)         \
    X(call_e)          \
    X(subscript_e)

#define X(t) struct t;
EXPR_NODE_LIST
#undef X

#define STMT_NODE_LIST \
    S(expr_s)          \
    S(if_s)            \
    S(block_s)         \
    S(decl_s)          \
    S(func_s)          \
    S(declarator_s)

#define S(t) struct t;
STMT_NODE_LIST
#undef S

using stmt_t = std::variant<std::monostate
#define S(t) , no_own_ref<t>
                                STMT_NODE_LIST
#undef S
                            >;
using value_t = std::variant<std::string, float, int, bool, char, std::nullopt_t>;
using expr_t = std::variant<std::monostate
#define X(t) , no_own_ref<t>
                                EXPR_NODE_LIST
#undef X
                            >;

struct literal_e {
    value_t value;
};

struct identifier_e {
    token ident;
};
struct postfix_unary_e {
    token op;
    expr_t lhs;
};

struct prefix_unary_e {
    token op;
    expr_t rhs;
};
struct binary_e {
    expr_t lhs;
    token op;
    expr_t rhs;
};
struct group_e {
    expr_t expression;
};
struct assignment_e {
    expr_t target;
    token op;
    expr_t rhs;
};
struct call_e {
    expr_t callee;
    std::vector<expr_t> args;
};

struct subscript_e {
    expr_t outer;
    std::vector<expr_t> args;
};

struct expr_s {
    expr_t expression;
};

struct declarator_s {
    no_own_ref<decl_type> bind;
    no_own_ref<identifier_e> ident;
    std::optional<expr_t> value;
};

struct decl_s {
    // eventually indexed into an (implicit) type conversion table
    no_own_ref<decl_type> type;
    std::vector<no_own_ref<declarator_s>> decl_list;
};

struct if_s {
    expr_t condition;
    stmt_t if_branch;
    std::optional<stmt_t> else_branch;
};

struct block_s {
    std::vector<stmt_t> statements;
};

struct func_s {
    no_own_ref<identifier_e> ident;
    std::vector<stmt_t> parameters;
    no_own_ref<decl_type> type;
    stmt_t body;
};

};  // namespace monac::semantic

#endif