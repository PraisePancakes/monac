#ifndef PARSER_HPP
#define PARSER_HPP
#include <unordered_map>

#include "../arena.hpp"
#include "../fsm.hpp"
#include "../tokens.hpp"
#include "node.hpp"
namespace monac::semantic {
using tk_t = token::TOKEN_TYPE;
class parser final {
    enum class BINDING_POWER {
        DEFAULT = 0,
        COMMA,
        ASSIGNMENT,
        LOGICAL_OR,
        LOGICAL_AND,
        BIT_OR,
        BIT_XOR,
        BIT_AND,
        EQUALITY,
        RELATIONAL,
        BIT_DIRECTION,
        ADDITIVE,
        MULTIPLICATIVE,
        UNARY,
        CALL,
        MEMBER,
        PRIMARY
    };

    std::unordered_map<tk_t, BINDING_POWER> bp_lu;
    std::unordered_map<tk_t, std::function<expr_t(expr_t, BINDING_POWER)>> led_lu;
    std::unordered_map<tk_t, std::function<expr_t()>> nud_lu;
    std::unordered_map<tk_t, std::function<void()>> stmt_lu;
    monac::memory::arena_list _m_arenas;
    std::vector<token> _m_tokens;
    worm_machine<std::vector<token>> _m_fsm;
    void report(const std::string& str) {
        throw std::runtime_error(std::format("{} at line {}:{}", str, _m_fsm.peek_prev().location.y, _m_fsm.peek_prev().location.x));
    }
    void set_led(tk_t token, BINDING_POWER bp, std::function<expr_t(expr_t, BINDING_POWER)> handler) {
        bp_lu[token] = bp;
        led_lu[token] = handler;
    };

    void set_nud(tk_t token, std::function<expr_t()> handler) {
        bp_lu[token] = BINDING_POWER::PRIMARY;
        nud_lu[token] = handler;
    };

    void set_stmt(tk_t token, auto handler) {
        bp_lu[token] = BINDING_POWER::DEFAULT;
        stmt_lu[token] = handler;
    };

    template <typename... Ts>
        requires(std::is_same_v<Ts, tk_t> && ...)
    void initialize_nuds(Ts... ts) {
        (set_nud(ts, std::bind(&parser::primary, this)), ...);
    };

    template <typename T, typename U>
        requires(std::is_same_v<T, tk_t> && std::is_same_v<U, BINDING_POWER>)
    void initialize_led_helper(std::pair<T, U> pair) {
        set_led(pair.first, pair.second, std::bind(&parser::binary, this, std::placeholders::_1, std::placeholders::_2));
    };

    template <typename... Pairs>
    void initialize_leds(Pairs&&... pairs) {
        (initialize_led_helper(std::forward<Pairs>(pairs)), ...);
    };

    void initialize_lookups() {
        initialize_leds(std::make_pair(tk_t::TK_LOGICAND, BINDING_POWER::LOGICAL_AND),
                        std::make_pair(tk_t::TK_LOGICOR, BINDING_POWER::LOGICAL_OR),
                        std::make_pair(tk_t::TK_AMPERSAND, BINDING_POWER::BIT_AND),
                        std::make_pair(tk_t::TK_PIPE, BINDING_POWER::BIT_OR),
                        std::make_pair(tk_t::TK_CARET, BINDING_POWER::BIT_XOR),
                        std::make_pair(tk_t::TK_LT, BINDING_POWER::RELATIONAL),
                        std::make_pair(tk_t::TK_GT, BINDING_POWER::RELATIONAL),
                        std::make_pair(tk_t::TK_LTE, BINDING_POWER::RELATIONAL),
                        std::make_pair(tk_t::TK_GTE, BINDING_POWER::RELATIONAL),
                        std::make_pair(tk_t::TK_EQUALITY, BINDING_POWER::RELATIONAL),
                        std::make_pair(tk_t::TK_BANG_EQ, BINDING_POWER::RELATIONAL),
                        std::make_pair(tk_t::TK_PLUS, BINDING_POWER::ADDITIVE),
                        std::make_pair(tk_t::TK_MINUS, BINDING_POWER::ADDITIVE),
                        std::make_pair(tk_t::TK_STAR, BINDING_POWER::MULTIPLICATIVE),
                        std::make_pair(tk_t::TK_SLASH, BINDING_POWER::MULTIPLICATIVE),
                        std::make_pair(tk_t::TK_EQ, BINDING_POWER::ASSIGNMENT),
                        std::make_pair(tk_t::TK_PLUS_EQ, BINDING_POWER::ASSIGNMENT),
                        std::make_pair(tk_t::TK_MINUS_EQ, BINDING_POWER::ASSIGNMENT));

        initialize_nuds(tk_t::TK_INTEGER,
                        tk_t::TK_IDENTIFIER,
                        tk_t::TK_FLOATING_POINT,
                        tk_t::TK_STRING_LIT,
                        tk_t::TK_CHAR_LIT,
                        tk_t::TK_LPAREN);
    };

    expr_t binary(expr_t l, BINDING_POWER bp) {
        auto op = _m_fsm.advance();
        auto right = expr(bp);
        return _m_arenas.make<binary_e>(l, op, right);
    };

    expr_t unary(BINDING_POWER bp) {};

    expr_t primary() {
        auto prim = _m_fsm.match_any("expected literal", tk_t::TK_IDENTIFIER, tk_t::TK_STRING_LIT, tk_t::TK_CHAR_LIT, tk_t::TK_FLOATING_POINT, tk_t::TK_INTEGER, tk_t::TK_LPAREN);
        if (!prim) report(std::format("{} where {} ", prim.error(), _m_fsm.peek_prev().value));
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
                if (!close) report(close.error());
                return _m_arenas.make<group_e>(expression);
            }
            default:
                break;
        }
        report("unexpected literal type");
    };

    expr_t call() {
        auto lhs = primary();
        std::string ident = _m_fsm.peek_prev().value;
        if (_m_fsm.match(tk_t::TK_LPAREN)) {
            std::vector<expr_t> args;
            while (!_m_fsm.match(tk_t::TK_RPAREN)) {
                args.push_back(expr());
                if (!_m_fsm.match(tk_t::TK_COMMA) && !_m_fsm.is(tk_t::TK_RPAREN))
                    report("missing comma-separator ',' for arguement");
                if (_m_fsm.is_end())
                    report("unbounded call expression, missing ')'");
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

    expr_t expr(BINDING_POWER bp = BINDING_POWER::DEFAULT) {
        auto curr = _m_fsm.peek();
        if (!nud_lu.contains(curr.type)) report("expected null denotated expression");
        auto left = nud_lu[curr.type]();
        while (bp_lu[_m_fsm.peek().type] > bp) {
            auto curr = _m_fsm.peek();
            if (!led_lu.contains(curr.type)) report("expected left denotated expression");
            left = led_lu[curr.type](left, bp_lu[_m_fsm.peek().type]);
        }
        return left;
    };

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
                    report("duplicate mutable qualifier");
                qual.add(qualifier::field::MUT);
            }

            if (tok.value().value == "vol") {
                if (qual.contains(qualifier::field::VOLATILE))
                    report("duplicate volatile qualifier");
                qual.add(qualifier::field::VOLATILE);
            }
        }
        return qual;
    };
    decl_type fundamental_type() {
        auto tok = _m_fsm.match("expected fundamental type", tk_t::TK_RESERVED_KW);
        if (!tok || !token::is_type(tok.value()))
            report(tok.error());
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

    stmt_t declarator(decl_type* type_to_bind) {
        auto ident = primary();
        if (!std::holds_alternative<identifier_e*>(ident)) report("expected identifier for declaration");
        if (_m_fsm.match(tk_t::TK_EQ))
            return _m_arenas.make<declarator_s>(type_to_bind, ident, expr());
        return _m_arenas.make<declarator_s>(type_to_bind, ident, std::nullopt);
    };
    stmt_t decl() {
        auto* type = _m_arenas.make<decl_type>(get_type());
        std::vector<stmt_t> decl_list;
        decl_list.push_back(declarator(type));
        while (_m_fsm.match(tk_t::TK_COMMA)) {
            decl_list.push_back(declarator(type));
        }
        return _m_arenas.make<decl_s>(type, std::move(decl_list));
    };
    stmt_t conditional() {
        auto cond = expr();
        auto then = statement();
        if (_m_fsm.is(tk_t::TK_RESERVED_KW) && _m_fsm.peek().value == "else") {
            _m_fsm.match(tk_t::TK_RESERVED_KW);
            if (_m_fsm.is(tk_t::TK_RESERVED_KW) && _m_fsm.peek().value == "if")
                return (_m_fsm.match(tk_t::TK_RESERVED_KW), _m_arenas.make<if_s>(cond, then, conditional()));
            return _m_arenas.make<if_s>(cond, then, statement());
        }
        return _m_arenas.make<if_s>(cond, then, std::nullopt);
    }
    stmt_t statement() {
        if (_m_fsm.is(tk_t::TK_RESERVED_KW) && _m_fsm.peek().value == "if") {
            _m_fsm.match(tk_t::TK_RESERVED_KW);
            return conditional();
        }
        if (token::is_type(_m_fsm.peek().value) || token::is_qualifier(_m_fsm.peek().value)) {
            auto ret = decl();
            auto semi = _m_fsm.match("expected semicolon", tk_t::TK_SEMI);
            if (!semi) report(semi.error());
            return ret;
        }
        throw std::runtime_error("unsupported");
    }

   public:
    parser(const std::vector<token>& tokens) : _m_arenas{}, _m_tokens{tokens}, _m_fsm{_m_tokens} {
        this->initialize_lookups();
    };
    parser(std::vector<token>&& tokens) : _m_arenas{}, _m_tokens{std::move(tokens)}, _m_fsm{_m_tokens} {
        this->initialize_lookups();
    };
    parser(const parser&) = default;
    parser(parser&&) = default;
    parser& operator=(parser&&) = default;
    parser& operator=(const parser&) = default;
    parser() = delete;
    ~parser() = default;

    std::vector<stmt_t> parse() {
        std::vector<stmt_t> res{};
        while (!_m_fsm.is_end())
            res.push_back(statement());
        return res;
    };
};
};  // namespace monac::semantic

#endif