#ifndef TYPE_HPP
#define TYPE_HPP
#include <cstdint>

#include "../../defs.hpp"
#include "../tokens.hpp"
namespace monac::semantic {
class qualifier {
   public:
    using field_t = u8;
    enum class field : field_t {
        MUT = 1 << 0,
        VOLATILE = 1 << 1
    };

   private:
    field_t qualifiers{0};

   public:
    void add(const field f) noexcept {
        qualifiers |= (field_t)f;
    }

    [[nodiscard]] bool contains(const field f) const noexcept {
        return (qualifiers & (field_t)f) == (field_t)f;
    };
};

struct pointer;
struct array;
struct fundamental;

using decl_type = std::variant<pointer, array, fundamental>;

struct pointer {
    qualifier qual;
    std::unique_ptr<decl_type> child;
};

struct array {
    qualifier qual;
    std::unique_ptr<decl_type> child;
    std::optional<std::size_t> size;
};

struct fundamental {
    qualifier qual;
    token type;
};
};  // namespace monac::semantic

#endif