#ifndef PARSER_HPP
#define PARSER_HPP
#include <unordered_map>

#include "../arena.hpp"
#include "../fsm.hpp"
#include "../tokens.hpp"
#include "node.hpp"
namespace monac::semantic {
using tk_t = token::TOKEN_TYPE;

template <typename Storage>
concept storage_like = requires(Storage&& storage) {
    { std::forward<Storage>(storage).template make<int>(42) } -> std::same_as<int*>;
};

class parse_error final : public std::exception {
    std::string _m_what;

   public:
    parse_error() : _m_what{""} {};
    parse_error(const parse_error&) = default;
    parse_error(parse_error&&) = default;
    parse_error& operator=(const parse_error&) = default;
    parse_error& operator=(parse_error&&) = default;
    ~parse_error() = default;
    parse_error(const std::string& what, unsigned int x, unsigned int y) : _m_what{std::format("[MONAC-PARSER-ERROR]: {} at line {}:{}", what, y, x)} {};
    [[nodiscard]] const char* what() const noexcept override {
        return _m_what.c_str();
    };
};

template <storage_like StoragePolicy_>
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
        SUBSCRIPT,
        CALL,
        MEMBER,
        PRIMARY
    };
    using led_fn_t = std::function<expr_t(expr_t, BINDING_POWER)>;
    using nud_fn_t = std::function<expr_t()>;
    std::unordered_map<tk_t, BINDING_POWER> bp_lu;
    std::unordered_map<tk_t, led_fn_t> led_lu;
    std::unordered_map<tk_t, nud_fn_t> nud_lu;
    StoragePolicy_& _m_arenas;
    std::vector<token> _m_tokens;
    worm_machine<std::vector<token>> _m_fsm;
    std::vector<std::string> _m_errors;

    void report(const std::string& str) {
        throw parse_error(str, _m_fsm.peek_prev().location.x, _m_fsm.peek_prev().location.y);
    }
    void set_led(tk_t token, BINDING_POWER bp, led_fn_t handler) {
        bp_lu[token] = bp;
        led_lu[token] = handler;
    };

    void set_nud(tk_t token, nud_fn_t handler) {
        bp_lu[token] = BINDING_POWER::PRIMARY;
        nud_lu[token] = handler;
    };

    template <typename... Ts>
        requires(std::is_same_v<Ts, tk_t> && ...)
    void initialize_primary_nuds(Ts... ts) {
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

    template <typename... Ts>
        requires(std::is_same_v<Ts, tk_t> && ...)
    void initialize_prfix_unary_nuds(Ts... ts) {
        (set_nud(ts, std::bind(&parser::prefix_unary, this)), ...);
    };

    template <typename... Ts>
        requires(std::is_same_v<Ts, tk_t> && ...)
    void initialize_pofx_unary_nuds(Ts... ts) {
        (set_led(ts, BINDING_POWER::UNARY, std::bind(&parser::postfix_unary, this, std::placeholders::_1, std::placeholders::_2)), ...);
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

        set_led(tk_t::TK_LPAREN, BINDING_POWER::CALL, std::bind(&parser::call, this, std::placeholders::_1, std::placeholders::_2));
        set_led(tk_t::TK_LBRACE, BINDING_POWER::SUBSCRIPT, std::bind(&parser::subscript, this, std::placeholders::_1, std::placeholders::_2));

        initialize_prfix_unary_nuds(tk_t::TK_BANG,
                                    tk_t::TK_MINUS,
                                    tk_t::TK_PLUS,
                                    tk_t::TK_STAR,
                                    tk_t::TK_INC,
                                    tk_t::TK_DEC);
        initialize_pofx_unary_nuds(tk_t::TK_INC, tk_t::TK_DEC);
        initialize_primary_nuds(tk_t::TK_INTEGER,
                                tk_t::TK_IDENTIFIER,
                                tk_t::TK_FLOATING_POINT,
                                tk_t::TK_STRING_LIT,
                                tk_t::TK_CHAR_LIT,
                                tk_t::TK_LPAREN);
    };

    expr_t binary(expr_t l, BINDING_POWER bp) {
        auto op = _m_fsm.advance();
        auto right = expr(bp);
        return _m_arenas.template make<binary_e>(l, op, right);
    };

    expr_t prefix_unary() {
        auto op = _m_fsm.advance();
        auto r = expr(BINDING_POWER::MULTIPLICATIVE);
        return _m_arenas.template make<prefix_unary_e>(op, r);
    };

    expr_t postfix_unary(expr_t lhs, [[maybe_unused]] BINDING_POWER bp) {
        auto op = _m_fsm.advance();
        return _m_arenas.template make<postfix_unary_e>(op, lhs);
    }

    expr_t primary() {
        auto prim = _m_fsm.match_any("expected literal or identifier", tk_t::TK_IDENTIFIER, tk_t::TK_STRING_LIT, tk_t::TK_CHAR_LIT, tk_t::TK_FLOATING_POINT, tk_t::TK_INTEGER, tk_t::TK_LPAREN);
        if (!prim) report(std::format("{} where {} ", prim.error(), _m_fsm.peek_prev().value));
        switch (prim.value().type) {
            case tk_t::TK_IDENTIFIER:
                return _m_arenas.template make<identifier_e>(prim.value());
            case tk_t::TK_INTEGER:
                return _m_arenas.template make<literal_e>(std::stoi(prim.value().value));
            case tk_t::TK_FLOATING_POINT:
                return _m_arenas.template make<literal_e>(std::stof(prim.value().value));
            case tk_t::TK_STRING_LIT:
            case tk_t::TK_CHAR_LIT:
                return _m_arenas.template make<literal_e>(prim.value().value);
            case tk_t::TK_LPAREN: {
                auto expression = expr();
                auto close = _m_fsm.match("expected closing parenthesis ')' in grouping expression", tk_t::TK_RPAREN);
                if (!close) report(close.error());
                return _m_arenas.template make<group_e>(expression);
            }
            default:
                break;
        }
        report("unexpected literal type");
        return std::monostate{};
    };

    expr_t subscript(expr_t lhs, [[maybe_unused]] BINDING_POWER bp) {
        auto lbrace = _m_fsm.match("expected opening brace '[' in subscript expression", tk_t::TK_LBRACE);
        if (!lbrace) report(lbrace.error());
        std::vector<expr_t> args;
        if (!_m_fsm.match(tk_t::TK_RBRACE)) {
            do args.push_back(expr(BINDING_POWER::ASSIGNMENT));
            while (_m_fsm.match(tk_t::TK_COMMA));
            auto close = _m_fsm.match("expected closing brace ']' in subscript expression", tk_t::TK_RBRACE);
            if (!close) report(close.error());
        };
        return _m_arenas.template make<subscript_e>(lhs, std::move(args));
    };

    expr_t call(expr_t lhs, [[maybe_unused]] BINDING_POWER bp) {
        auto lparen = _m_fsm.match("expected opening parenthesis '(' in call expression", tk_t::TK_LPAREN);
        if (!lparen) report(lparen.error());
        std::vector<expr_t> args;
        if (!_m_fsm.match(tk_t::TK_RPAREN)) {
            do args.push_back(expr(BINDING_POWER::ASSIGNMENT));
            while (_m_fsm.match(tk_t::TK_COMMA));
            auto close = _m_fsm.match("expected closing parenthesis ')' in call expression", tk_t::TK_RPAREN);
            if (!close) report(close.error());
        }
        return _m_arenas.template make<call_e>(lhs, std::move(args));
    }

    expr_t expr(BINDING_POWER bp = BINDING_POWER::DEFAULT) {
        auto curr = _m_fsm.peek();
        if (!nud_lu.contains(curr.type)) report("expected primary or null denotated expression");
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
        while (token::is_qualifier(_m_fsm.peek())) {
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
            return _m_arenas.template make<declarator_s>(type_to_bind, std::get<identifier_e*>(ident), expr());
        return _m_arenas.template make<declarator_s>(type_to_bind, std::get<identifier_e*>(ident), std::nullopt);
    };
    stmt_t decl(bool IN_LIST_CONTEXT = true) {
        auto* type = _m_arenas.template make<decl_type>(get_type());
        std::vector<declarator_s*> decl_list;
        decl_list.push_back(std::get<declarator_s*>(declarator(type)));
        if (IN_LIST_CONTEXT)
            while (_m_fsm.match(tk_t::TK_COMMA)) {
                decl_list.push_back(std::get<declarator_s*>(declarator(type)));
            }
        return _m_arenas.template make<decl_s>(type, std::move(decl_list));
    };
    stmt_t conditional() {
        auto cond = expr();
        auto then = statement();
        if (_m_fsm.is(tk_t::TK_RESERVED_KW) && _m_fsm.peek().value == "else") {
            _m_fsm.match(tk_t::TK_RESERVED_KW);
            if (_m_fsm.is(tk_t::TK_RESERVED_KW) && _m_fsm.peek().value == "if")
                return (_m_fsm.match(tk_t::TK_RESERVED_KW), _m_arenas.template make<if_s>(cond, then, conditional()));
            return _m_arenas.template make<if_s>(cond, then, statement());
        }
        return _m_arenas.template make<if_s>(cond, then, std::nullopt);
    }

    stmt_t block() {
        auto lc = _m_fsm.match("expected left curly '{' on block statement", tk_t::TK_LCURL);
        if (!lc) report(lc.error());
        auto stmts = process();
        if (!stmts) report("Error parsing scope");
        auto rc = _m_fsm.match("expected closing curly '}' on block statement", tk_t::TK_RCURL);
        if (!rc) report(rc.error());
        return _m_arenas.template make<block_s>(stmts.value());
    };

    stmt_t statement() {
        if (_m_fsm.peek().value == "if") {
            _m_fsm.match(tk_t::TK_RESERVED_KW);
            return conditional();
        }
        if (token::is_type(_m_fsm.peek().value) || token::is_qualifier(_m_fsm.peek().value)) {
            auto ret = decl();
            auto semi = _m_fsm.match("expected semicolon after declaration", tk_t::TK_SEMI);
            if (!semi) report(semi.error());
            return ret;
        }

        if (_m_fsm.is(tk_t::TK_LCURL)) {
            auto ret = block();
            auto semi = _m_fsm.match("expected semicolon after scope", tk_t::TK_SEMI);
            if (!semi) report(semi.error());
            return ret;
        }

        if (_m_fsm.peek().value == "proc") {
            _m_fsm.match(tk_t::TK_RESERVED_KW);
            auto ident = primary();
            if (!std::holds_alternative<identifier_e*>(ident)) report("expected function identifier");
            auto lp = _m_fsm.match("function parameter expected an opening paren '('", tk_t::TK_LPAREN);
            if (!lp) report(lp.error());
            std::vector<stmt_t> params_list;
            while (!_m_fsm.is(tk_t::TK_RPAREN) && !_m_fsm.is_end()) {
                params_list.push_back(decl(false));
                if (_m_fsm.is(tk_t::TK_RPAREN)) break;
                auto comma = _m_fsm.match("missing comma separator", tk_t::TK_COMMA);
                if (!comma) report(comma.error());
            };
            auto rp = _m_fsm.match("missing closing paren for function parameter list", tk_t::TK_RPAREN);
            if (_m_fsm.is_end() || !rp) report(rp.error());
            auto arrow_ret = _m_fsm.match("missing arrow return \"-> [TYPE]\" after function declaration parameter", tk_t::TK_ARROW);
            if (!arrow_ret) report(arrow_ret.error());
            auto type = _m_arenas.template make<decl_type>(get_type());
            auto body = statement();
            if (!std::holds_alternative<block_s*>(body)) report("expected block statement for function body");
            return _m_arenas.template make<func_s>(std::get<identifier_e*>(ident), params_list, type, body);
        };
        auto expression = expr();
        auto semi = _m_fsm.match("expected semicolon", tk_t::TK_SEMI);
        if (!semi) report(semi.error());
        return _m_arenas.template make<expr_s>(expression);
    }
    void panic() {
        while (!_m_fsm.is_end() && !_m_fsm.match(tk_t::TK_SEMI)) _m_fsm.advance();
    };

   public:
    parser(const std::vector<token>& tokens, StoragePolicy_& ar) : _m_arenas{ar}, _m_tokens{tokens}, _m_fsm{_m_tokens} {
        this->initialize_lookups();
    };
    parser(std::vector<token>&& tokens, StoragePolicy_& ar) : _m_arenas{ar}, _m_tokens{std::move(tokens)}, _m_fsm{_m_tokens} {
        this->initialize_lookups();
    };
    parser(const parser&) = delete;
    parser& operator=(const parser&) = delete;
    parser(parser&&) = default;
    parser& operator=(parser&&) = delete;
    parser() = delete;
    ~parser() = default;

    std::expected<std::vector<stmt_t>, std::vector<std::string>> process() {
        std::vector<stmt_t> res{};
        while (!_m_fsm.is_end() && !_m_fsm.is(tk_t::TK_RCURL))
            try {
                res.push_back(statement());
            } catch (const parse_error& err) {
                _m_errors.push_back(err.what());
                panic();
            };
        if (!_m_errors.empty()) return std::unexpected(_m_errors);
        return res;
    };
};
};  // namespace monac::semantic

#endif