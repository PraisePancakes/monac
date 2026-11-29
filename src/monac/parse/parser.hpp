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

    expr_t lit() {
        auto lit = _m_fsm.match_any("expected literal", tk_t::TK_IDENTIFIER, tk_t::TK_FLOATING_POINT, tk_t::TK_INTEGER);
        if (!lit) throw std::runtime_error(std::format("{} at line {}:{}", lit.error(), _m_fsm.peek().location.y, _m_fsm.peek().location.x));
        switch (lit.value().type) {
            case tk_t::TK_IDENTIFIER:
                return _m_arenas.make<variable>(lit.value().value);
            case tk_t::TK_INTEGER:
                return _m_arenas.make<literal>(std::stoi(lit.value().value));
            case tk_t::TK_FLOATING_POINT:
                return _m_arenas.make<literal>(std::stof(lit.value().value));
            case tk_t::TK_STRING_LIT:
            case tk_t::TK_CHAR_LIT:
                return _m_arenas.make<literal>(lit.value().value);
            default:
                break;
        }
        throw std::runtime_error(std::format("unexpected literal type at line {}:{}", _m_fsm.peek().location.y, _m_fsm.peek().location.x));
    };

    expr_t pofx_unary() {
        auto lhs = lit();
        auto op = _m_fsm.match_any("expected unary operator", tk_t::TK_INC, tk_t::TK_DEC);
        if (op) return _m_arenas.make<postfix_unary>(op.value(), lhs);
        return lhs;
    }

    expr_t prfx_unary() {
        auto op = _m_fsm.match_any("expected unary operator", tk_t::TK_STAR, tk_t::TK_BANG, tk_t::TK_MINUS, tk_t::TK_PLUS, tk_t::TK_INC, tk_t::TK_DEC);
        if (op) return _m_arenas.make<prefix_unary>(op.value(), expr());
        return pofx_unary();
    }

    expr_t factor() {
        auto lhs = prfx_unary();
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

   public:
    parser(const std::vector<token>& tokens) : _m_arenas{}, _m_tokens{tokens}, _m_fsm{_m_tokens} {};
    parser(std::vector<token>&& tokens) : _m_arenas{}, _m_tokens{std::move(tokens)}, _m_fsm{_m_tokens} {};
    parser(const parser&) = default;
    parser(parser&&) = default;
    parser& operator=(parser&&) = default;
    parser& operator=(const parser&) = default;
    parser() = delete;
    ~parser() = default;

    expr_t expr() {
        return term();
    };
};
};  // namespace monac::semantic

#endif