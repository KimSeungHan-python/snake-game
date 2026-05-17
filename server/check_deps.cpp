#include <boost/version.hpp>
#include <iostream>

#if __has_include(<nlohmann/json.hpp>)
#include <nlohmann/json.hpp>
#define HAS_JSON 1
#else
#define HAS_JSON 0
#endif

int main() {
    std::cout << "Boost version: " << BOOST_LIB_VERSION << std::endl;
    std::cout << "JSON library found: " << (HAS_JSON ? "Yes" : "No") << std::endl;
    return 0;
}
