#ifndef ENV_HPP
#define ENV_HPP
#include <memory>
#include <unordered_map>
#include <vector>

namespace monac::semantic {

template <typename K_, typename V_>
class environment final {
    std::shared_ptr<environment> _m_parent;
    std::vector<std::unique_ptr<environment>> _m_children;
    std::unordered_map<K_, V_> _m_symbols;

   public:
    environment() : _m_parent{nullptr}, _m_children{}, _m_symbols{} {};
    environment(const environment&) = default;
    environment(environment&&) = default;
    environment& operator=(const environment&) = default;
    environment& operator=(environment&&) = default;
    ~environment() = default;

    environment* get(const K_ key) const noexcept {
        if (_m_symbols.contains(key)) return this;
        environment* current = this;
        if (current->_m_parent) {
            current = _m_parent;
            return get(key);
        }
        return nullptr;
    };

    bool is_visible_symbol(const K_ key) const noexcept {
        const environment* found = get(key);
        return found;
    };

    V_ resolve(const K_ key) noexcept {
        if (_m_symbols.contains(key)) return _m_symbols[key];
        const environment* found = get(key);
        return found->_m_symbols[key];
    };
    void insert(const K_ key, V_ value) {
        _m_symbols.insert(std::make_pair(key, value));
    };

    void add_child(std::unique_ptr<environment> c) {
        this->_m_children.push_back(c);
    }
};

};  // namespace monac::semantic

#endif