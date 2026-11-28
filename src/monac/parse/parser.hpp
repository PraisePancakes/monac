#ifndef PARSER_HPP
#define PARSER_HPP
#include "../arena.hpp"
#include "../fsm.hpp"
#include "../tokens.hpp"
#include "node.hpp"
namespace monac::semantic {
using tk_t = token::TOKEN_TYPE;
class parser final {
    monac::memory::arena_list _m_arenas;
    std::vector<token> _m_tokens;
    worm_machine<std::vector<token>> _m_fsm;

    expr_t literal() {

    };

    expr_t pofx_unary() {
        auto rhs = literal();
        auto op = _m_fsm.match_any("expected unary operator", tk_t::TK_INC, tk_t::TK_DEC);
        if (op) return _m_arenas.make<postfix_unary>(op.value(), rhs);
        return rhs;
    }

    expr_t prfx_unary() {
        auto op = _m_fsm.match_any("expected unary operator", tk_t::TK_STAR, tk_t::TK_BANG, tk_t::TK_MINUS, tk_t::TK_PLUS, tk_t::TK_INC, tk_t::TK_DEC);
        if (op) return _m_arenas.make<prefix_unary>(op.value(), expr());
        return pofx_unary();
    }

    expr_t unary() {
        return prfx_unary();
    };

    expr_t factor() {
        auto lhs = unary();
        auto op = _m_fsm.match_any("expected binary operator", tk_t::TK_STAR, tk_t::TK_SLASH);
        if (op) return _m_arenas.make<binary>(lhs, op.value(), expr());
        return lhs;
    }
    expr_t term() {
        auto lhs = factor();
        auto op = _m_fsm.match_any("expected binary operator", tk_t::TK_PLUS, tk_t::TK_MINUS);
        if (op) return _m_arenas.make<binary>(lhs, op.value(), expr());
        return lhs;
    };
    // 1
    expr_t expr() {
        
    };

   public:
    parser(const std::vector<token>& tokens) : _m_arenas{}, _m_tokens{tokens}, _m_fsm{_m_tokens} {};
    parser(std::vector<token>&& tokens) : _m_arenas{}, _m_tokens{std::move(tokens)}, _m_fsm{_m_tokens} {};
    parser(const parser&) = default;
    parser(parser&&) = default;
    parser& operator=(parser&&) = default;
    parser& operator=(const parser&) = default;
    parser() = delete;
    ~parser() = default;
};
};  // namespace monac::semantic

#endif