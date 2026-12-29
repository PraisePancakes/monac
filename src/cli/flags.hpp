#ifndef FLAGS_HPP
#define FLAGS_HPP
namespace cli {
#define FLAG_ENTRY_LIST                     \
    X(FLAG_HELP, "help", 'h', 1 << 0)       \
    X(FLAG_VERSION, "version", 'v', 1 << 1) \
    X(FLAG_OUTPUT, "output", 'o', 1 << 2)   \
    X(FLAG_NORM, "norm", 'N', 1 << 5)       \
    X(FLAG_PREP, "prep", 'P', 1 << 6)       \
    X(FLAG_LEX, "lex", 'l', 1 << 7)         \
    X(FLAG_AST, "ast", 'p', 1 << 8)         \
    X(FLAG_SYM, "sym", 's', 1 << 9)

enum class CLI_FLAGS : u32 {
#define X(e, _, __, v) e = v,
    FLAG_ENTRY_LIST
#undef X
};

struct flag_handler final {
   private:
    using flag_t = std::underlying_type_t<CLI_FLAGS>;
    flag_t _m_flags{0};

   public:
    template <typename... Flags_>
        requires(std::is_same_v<Flags_, CLI_FLAGS> && ...)
    [[nodiscard]] bool is_set_and(Flags_... flags) const noexcept {
        return (is_set(flags) && ...);
    }

    template <typename... Flags_>
        requires(std::is_same_v<Flags_, CLI_FLAGS> && ...)
    [[nodiscard]] bool is_set_or(Flags_... flags) const noexcept {
        return (is_set(flags) || ...);
    }

    [[nodiscard]] bool is_set(CLI_FLAGS flag) const noexcept {
        return (_m_flags & static_cast<flag_t>(flag));
    }

    [[nodiscard]] bool any_set() const noexcept {
#define X(e, _, __, ___) \
    if (is_set(CLI_FLAGS::e)) return true;
        FLAG_ENTRY_LIST
#undef X
        return false;
    };
    template <typename... Flags_>
        requires((std::is_same_v<Flags_, CLI_FLAGS> && ...))
    void set_flags(Flags_... flags) noexcept {
        return (set_flag(flags), ...);
    }
    void set_flag(CLI_FLAGS flag) noexcept {
        _m_flags |= static_cast<flag_t>(flag);
    };

    [[nodiscard]] bool valid_flag(const std::string& s) const noexcept {
#define X(_, ln, __, ___) \
    if (s == ln) return true;
        FLAG_ENTRY_LIST
#undef X
        return false;
    };
    [[nodiscard]] bool valid_flag(const char c) const noexcept {
#define X(_, __, sn, ___) \
    if (c == sn) return true;
        FLAG_ENTRY_LIST
#undef X
        return false;
    };
};

}  // namespace cli
#endif