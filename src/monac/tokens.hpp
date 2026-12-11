#ifndef TOKENS_HPP
#define TOKENS_HPP
#include <iostream>

#include "../defs.hpp"
namespace monac::semantic {

#define TOKEN_TABLE                \
    TOKEN(TK_SEMI, ';')            \
    TOKEN(TK_DOT, '.')             \
    TOKEN(TK_COLON, ':')           \
    TOKEN(TK_COMMA, ',')           \
    TOKEN(TK_SLASH, '/')           \
    TOKEN(TK_MINUS, '-')           \
    TOKEN(TK_PLUS, '+')            \
    TOKEN(TK_STAR, '*')            \
    TOKEN(TK_LPAREN, '(')          \
    TOKEN(TK_RPAREN, ')')          \
    TOKEN(TK_LBRACE, '[')          \
    TOKEN(TK_RBRACE, ']')          \
    TOKEN(TK_LCURL, '{')           \
    TOKEN(TK_RCURL, '}')           \
    TOKEN(TK_EQ, '=')              \
    TOKEN(TK_DOLLA, '$')           \
    TOKEN(TK_LT, '<')              \
    TOKEN(TK_GT, '>')              \
    TOKEN(TK_BANG, '!')            \
    TOKEN(TK_CARET, '^')           \
    TOKEN(TK_AMPERSAND, '&')       \
    TOKEN(TK_PIPE, '|')            \
    TOKEN(TK_LTE, 0x80)            \
    TOKEN(TK_GTE, 0x81)            \
    TOKEN(TK_EQUALITY, 0x82)       \
    TOKEN(TK_IDENTIFIER, 0x83)     \
    TOKEN(TK_INTEGER, 0x84)        \
    TOKEN(TK_RESERVED_KW, 0x85)    \
    TOKEN(TK_STRING_LIT, 0x86)     \
    TOKEN(TK_DEC, 0x87)            \
    TOKEN(TK_INC, 0x88)            \
    TOKEN(TK_PLUS_EQ, 0x89)        \
    TOKEN(TK_MINUS_EQ, 0x8A)       \
    TOKEN(TK_STAR_EQ, 0x8B)        \
    TOKEN(TK_BANG_EQ, 0x8C)        \
    TOKEN(TK_FLOATING_POINT, 0x8D) \
    TOKEN(TK_CHAR_LIT, 0x8E)       \
    TOKEN(TK_LOGICAND, 0x8F)       \
    TOKEN(TK_LOGICOR, 0x90)        \
    TOKEN(TK_ARROW, 0x91)          \
    TOKEN(TK_UNKNOWN, 0xFF)

#define IS_PRIMITIVE_TYPE true
#define IS_QUALIFIER true
#define KW_TABLE                                      \
    KW("if", !IS_PRIMITIVE_TYPE, !IS_QUALIFIER)       \
    KW("else", !IS_PRIMITIVE_TYPE, !IS_QUALIFIER)     \
    KW("return", !IS_PRIMITIVE_TYPE, !IS_QUALIFIER)   \
    KW("break", !IS_PRIMITIVE_TYPE, !IS_QUALIFIER)    \
    KW("case", !IS_PRIMITIVE_TYPE, !IS_QUALIFIER)     \
    KW("proc", !IS_PRIMITIVE_TYPE, !IS_QUALIFIER)     \
    KW("TRUE", !IS_PRIMITIVE_TYPE, !IS_QUALIFIER)     \
    KW("FALSE", !IS_PRIMITIVE_TYPE, !IS_QUALIFIER)    \
    KW("template", !IS_PRIMITIVE_TYPE, !IS_QUALIFIER) \
    KW("mut", !IS_PRIMITIVE_TYPE, IS_QUALIFIER)       \
    KW("vol", !IS_PRIMITIVE_TYPE, IS_QUALIFIER)       \
    KW("U0", IS_PRIMITIVE_TYPE, !IS_QUALIFIER)        \
    KW("U8", IS_PRIMITIVE_TYPE, !IS_QUALIFIER)        \
    KW("U16", IS_PRIMITIVE_TYPE, !IS_QUALIFIER)       \
    KW("U32", IS_PRIMITIVE_TYPE, !IS_QUALIFIER)       \
    KW("U64", IS_PRIMITIVE_TYPE, !IS_QUALIFIER)       \
    KW("I8", IS_PRIMITIVE_TYPE, !IS_QUALIFIER)        \
    KW("I16", IS_PRIMITIVE_TYPE, !IS_QUALIFIER)       \
    KW("I32", IS_PRIMITIVE_TYPE, !IS_QUALIFIER)       \
    KW("I64", IS_PRIMITIVE_TYPE, !IS_QUALIFIER)       \
    KW("BOOL", IS_PRIMITIVE_TYPE, !IS_QUALIFIER)

struct token {
   private:
    struct location_t final {
        unsigned int x{0};
        unsigned int y{0};
    };

   public:
    location_t location{0};
    enum class TOKEN_TYPE : u8 {
#define TOKEN(ENUM, VALUE) ENUM = VALUE,
        TOKEN_TABLE
#undef TOKEN
    } type = TOKEN_TYPE::TK_UNKNOWN;
    std::string value{""};
    [[nodiscard]] static std::string type_to_string(const TOKEN_TYPE token) noexcept {
        switch (token) {
#define TOKEN(ENUM, _)                     \
    case TOKEN_TYPE::ENUM:                 \
        return std::format("[{}]", #ENUM); \
        break;
            TOKEN_TABLE
#undef TOKEN
        };
    };

    [[nodiscard]] static bool is_keyword(const std::string& word) noexcept {
#define KW(STR, _, __) \
    if (STR == word) return true;
        KW_TABLE
#undef KW
        return false;
    };

    [[nodiscard]] static bool is_keyword(const token& tok) noexcept {
#define KW(STR, _, __) \
    if (STR == tok.value) return true;
        KW_TABLE
#undef KW
        return false;
    };

    [[nodiscard]] static bool is_type(const std::string& word) noexcept {
        if (!is_keyword(word)) return false;
#define KW(STR, B, _) \
    if (STR == word) return B;
        KW_TABLE
#undef KW
        return false;
    }

    [[nodiscard]] static bool is_type(const token& tok) noexcept {
        if (!is_keyword(tok.value)) return false;
#define KW(STR, B, _) \
    if (STR == tok.value) return B;
        KW_TABLE
#undef KW
        return false;
    }

    [[nodiscard]] static bool is_qualifier(const std::string& word) noexcept {
        if (!is_keyword(word)) return false;
#define KW(STR, _, B) \
    if (STR == word) return B;
        KW_TABLE
#undef KW
        return false;
    }

    [[nodiscard]] static bool is_qualifier(const token& tok) noexcept {
        if (!is_keyword(tok.value)) return false;
#define KW(STR, _, B) \
    if (STR == tok.value) return B;
        KW_TABLE
#undef KW
        return false;
    }

    friend std::ostream& operator<<(std::ostream& os, const token& t) {
        os << std::format("[{}] : {} at line {}:{}", token::type_to_string(t.type), t.value, t.location.y, t.location.x);
        return os;
    };
    [[nodiscard]] friend bool operator==(const token& a, TOKEN_TYPE t) noexcept {
        return a.type == t;
    }

    [[nodiscard]] friend bool operator!=(const token& a, TOKEN_TYPE t) noexcept {
        return !(a == t);
    }
    [[nodiscard]] friend bool operator==(const token& a, const token& b) noexcept {
        return a.type == b.type;
    };

    [[nodiscard]] friend bool operator!=(const token& a, const token& b) noexcept {
        return !(a == b);
    }
};

};  // namespace monac::semantic

#endif