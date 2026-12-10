#ifndef ENV_HPP
#define ENV_HPP
#include <memory>
#include <unordered_map>
#include <vector>

namespace monac::semantic {

template <typename K, typename V>
class environment {
    std::vector<std::unique_ptr<environment>> _m_children;
    std::unordered_map<K, V> _m_symbols;

   public:
   
};

};  // namespace monac::semantic

#endif