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

    expr_t primary() {
        auto prim = _m_fsm.match_any("expected literal", tk_t::TK_IDENTIFIER, tk_t::TK_STRING_LIT, tk_t::TK_CHAR_LIT, tk_t::TK_FLOATING_POINT, tk_t::TK_INTEGER, tk_t::TK_LPAREN);
        if (!prim) throw std::runtime_error(std::format("{} at line {}:{} where {}", prim.error(), _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x, _m_fsm.peek_prev().value));
        switch (prim.value().type) {
            case tk_t::TK_IDENTIFIER:
                return _m_arenas.make<identifier_e>(prim.value().value);
            case tk_t::TK_INTEGER:
                return _m_arenas.make<literal_e>(std::stoi(prim.value().value));
            case tk_t::TK_FLOATING_POINT:
                return _m_arenas.make<literal_e>(std::stof(prim.value().value));
            case tk_t::TK_STRING_LIT:
            case tk_t::TK_CHAR_LIT:
                return _m_arenas.make<literal_e>(prim.value().value);
            case tk_t::TK_LPAREN: {
                auto expression = expr();
                auto close = _m_fsm.match("expected closing paren ')'", tk_t::TK_RPAREN);
                if (!close) throw std::runtime_error(std::format("{} at line {}:{}", close.error(), _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x));
                return _m_arenas.make<group_e>(expression);
            }
            default:
                break;
        }
        throw std::runtime_error(std::format("unexpected literal type at line {}:{}", _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x));
    };

    expr_t call() {
        auto lhs = primary();
        std::string ident = _m_fsm.peek_prev().value;
        if (_m_fsm.match(tk_t::TK_LPAREN)) {
            std::vector<expr_t> args;
            while (!_m_fsm.match(tk_t::TK_RPAREN)) {
                args.push_back(expr());
                if (!_m_fsm.match(tk_t::TK_COMMA) && !_m_fsm.is(tk_t::TK_RPAREN))
                    throw std::runtime_error(std::format("missing comma-separator ',' for arguement at line {}:{}", _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x));
                if (_m_fsm.is_end())
                    throw std::runtime_error(std::format("unbounded call expression, missing ')' at line {}:{}", _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x));
            }
            return _m_arenas.make<call_e>(ident, args);
        };
        return lhs;
    };

    expr_t pofx_unary() {
        auto lhs = call();
        auto op = _m_fsm.match_any(tk_t::TK_INC, tk_t::TK_DEC);
        if (op) return _m_arenas.make<postfix_unary_e>(op.value(), lhs);
        return lhs;
    }

    expr_t prfx_unary() {
        auto op = _m_fsm.match_any(tk_t::TK_STAR, tk_t::TK_BANG, tk_t::TK_MINUS, tk_t::TK_PLUS, tk_t::TK_INC, tk_t::TK_DEC);
        if (op) return _m_arenas.make<prefix_unary_e>(op.value(), expr());
        return pofx_unary();
    }

    expr_t factor() {
        auto lhs = prfx_unary();
        auto op = _m_fsm.match_any(tk_t::TK_STAR, tk_t::TK_SLASH);
        if (op) return _m_arenas.make<binary_e>(lhs, op.value(), expr());
        return lhs;
    }
    expr_t term() {
        auto lhs = factor();
        auto op = _m_fsm.match_any(tk_t::TK_PLUS, tk_t::TK_MINUS);
        if (op) return _m_arenas.make<binary_e>(lhs, op.value(), expr());
        return lhs;
    };

    expr_t relation() {
        auto lhs = term();
        auto op = _m_fsm.match_any(tk_t::TK_LT, tk_t::TK_GT, tk_t::TK_LTE, tk_t::TK_GTE);
        if (op) return _m_arenas.make<binary_e>(lhs, op.value(), expr());
        return lhs;
    }

    expr_t equality() {
        auto lhs = relation();
        auto op = _m_fsm.match_any(tk_t::TK_EQUALITY, tk_t::TK_BANG_EQ);
        if (op) return _m_arenas.make<binary_e>(lhs, op.value(), expr());
        return lhs;
    }

    expr_t bitwand() {
        auto lhs = equality();
        auto op = _m_fsm.match(tk_t::TK_AMPERSAND);
        if (op) return _m_arenas.make<binary_e>(lhs, op.value(), expr());
        return lhs;
    }

    expr_t bitwxor() {
        auto lhs = bitwand();
        auto op = _m_fsm.match(tk_t::TK_CARET);
        if (op) return _m_arenas.make<binary_e>(lhs, op.value(), expr());
        return lhs;
    }

    expr_t bitwor() {
        auto lhs = bitwxor();
        auto op = _m_fsm.match(tk_t::TK_PIPE);
        if (op) return _m_arenas.make<binary_e>(lhs, op.value(), expr());
        return lhs;
    }

    expr_t logicand() {
        auto lhs = bitwor();
        auto op = _m_fsm.match(tk_t::TK_LOGICAND);
        if (op) return _m_arenas.make<binary_e>(lhs, op.value(), expr());
        return lhs;
    }

    expr_t logicor() {
        auto lhs = logicand();
        auto op = _m_fsm.match(tk_t::TK_LOGICOR);
        if (op) return _m_arenas.make<binary_e>(lhs, op.value(), expr());
        return lhs;
    }
    expr_t assignment() {
        auto lhs = logicor();
        auto op = _m_fsm.match_any("expected assignment operator", tk_t::TK_EQ);
        if (!op) return lhs;
        // would evntually like to check for subscript or member access here (though member access may fall under variable too we'll see)
        if (!std::holds_alternative<identifier_e*>(lhs))
            throw std::runtime_error(std::format("expected lvalue target on assignment at line {}:{}",
                                                 _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x));
        return _m_arenas.make<assignment_e>(lhs, op.value(), expr());
    }

    /*
        declaration
            := Type Identifier;

        Type := FundamentalType
            | PointerType
            | ArrayType ;

        FundamentalType := qualifier? Fundamental ;

        PointerType
            := Type qualifier? * ;

        ArrayType
            := Type [] ;

        qualifier
            := MUTABLE
            | VOLATILE ;

        Fundamental
            := I8 | I16 | I32 | I64
            U0 | U8 | U16 | U32 | U64
            | BOOL ;
    */

    qualifier qual() {
        qualifier qual;
        if (token::is_qualifier(_m_fsm.peek())) {
            auto tok = _m_fsm.match(tk_t::TK_RESERVED_KW);
            if (tok.value().value == "mut") {
                if (qual.contains(qualifier::field::MUT))
                    throw std::runtime_error(std::format("duplicate mutable qualifier at line {}:{}",
                                                         _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x));
                qual.add(qualifier::field::MUT);
            }

            if (tok.value().value == "vol") {
                if (qual.contains(qualifier::field::VOLATILE))
                    throw std::runtime_error(std::format("duplicate volatile qualifier at line {}:{}",
                                                         _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x));
                qual.add(qualifier::field::VOLATILE);
            }
        }
        return qual;
    };
    decl_type fundamental_type() {
        auto tok = _m_fsm.match("expected fundamental type", tk_t::TK_RESERVED_KW);
        if (!tok || !token::is_type(tok.value()))
            throw std::runtime_error(tok ? "expected fundamental type" : tok.error());
        return fundamental{.type = tok.value()};
    }

    decl_type get_type() {
        auto qualifiers = qual();
        auto base = fundamental_type();
        std::get<fundamental>(base).qual = qualifiers;
        while (true) {
            if (_m_fsm.is(tk_t::TK_STAR)) {
                _m_fsm.match(tk_t::TK_STAR);
                pointer ptr;
                ptr.qual = qual();
                ptr.child = std::make_unique<decl_type>(std::move(base));
                base = std::move(ptr);
                continue;
            }
            if (_m_fsm.is(tk_t::TK_LBRACE)) {
                _m_fsm.match(tk_t::TK_LBRACE);
                array arr;
                arr.child = std::make_unique<decl_type>(std::move(base));
                _m_fsm.match(tk_t::TK_RBRACE);
                base = std::move(arr);
                continue;
            }
            break;
        }

        return base;
    }

    stmt_t declarator() {
        auto ident = primary();
        if (!std::holds_alternative<identifier_e*>(ident)) throw std::runtime_error(std::format("expected identifier for declaration at line {}:{}",
                                                                                                _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x));

        if (_m_fsm.match(tk_t::TK_EQ))
            return _m_arenas.make<declarator_s>(ident, expr());
        return _m_arenas.make<declarator_s>(ident, std::nullopt);
    };
    // TO DO add decl list in which all the declarators refer to the same type
    // int x = 5, y = 2, z;
    stmt_t decl() {
        auto type = get_type();
        std::vector<stmt_t> decl_list;
        decl_list.push_back(declarator());
        while (_m_fsm.match(tk_t::TK_COMMA)) {
            decl_list.push_back(declarator());
        }
        return _m_arenas.make<decl_s>(std::move(type), std::move(decl_list));
    };

    stmt_t statement() {
        // declarative statements
        if (token::is_type(_m_fsm.peek().value) || token::is_qualifier(_m_fsm.peek().value))
            return decl();
        // conditional statements
        // expression statements
        // compound statements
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

    expr_t expr() {
        return assignment();
    };

    std::vector<stmt_t> parse() {
        std::vector<stmt_t> res{};
        while (!_m_fsm.is_end()) {
            res.push_back(statement());
            auto semi = _m_fsm.match("expected semi colon", tk_t::TK_SEMI);
            if (!semi) throw std::runtime_error(std::format("{} at line {}:{}", semi.error(),
                                                            _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x));
        }
        return res;
    };
};
};  // namespace monac::semantic

#endif