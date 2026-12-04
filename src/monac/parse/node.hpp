#ifndef NODE_HPP
#define NODE_HPP
#include <iostream>
#include <variant>
#include <vector>

#include "../tokens.hpp"
namespace monac::semantic {

#define EXPR_NODE_LIST \
    X(literal_e)       \
    X(identifier_e)    \
    X(binary_e)        \
    X(prefix_unary_e)  \
    X(postfix_unary_e) \
    X(assignment_e)    \
    X(group_e)         \
    X(call_e)

#define X(t) struct t;
EXPR_NODE_LIST
#undef X

#define STMT_NODE_LIST \
    S(function_s)      \
    S(expr_s)          \
    S(if_s)            \
    S(block_s)         \
    S(decl_s)          \
    S(else_s)

#define S(t) struct t;
STMT_NODE_LIST
#undef S

using stmt_t = std::variant<std::monostate
#define S(t) , t*
                                STMT_NODE_LIST
#undef S
                            >;
using value_t = std::variant<std::string, float, int, bool, char, std::nullopt_t>;
using expr_t = std::variant<std::monostate
#define X(t) , t*
                                EXPR_NODE_LIST
#undef X
                            >;

struct literal_e {
    value_t value;
};

struct identifier_e {
    std::string ident;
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
    std::string ident;
    std::vector<expr_t> args;
};

struct expr_s {
    expr_t expression;
};

struct type_info {
    type_info* child;
    token primitive;
    std::optional<token> qualifier;
};

struct decl_s {
    // eventually a type struct that can be indexed into an (implicit) type conversion table
    token type;
    expr_t ident;
    std::optional<expr_t> value;
};

};  // namespace monac::semantic

#endif