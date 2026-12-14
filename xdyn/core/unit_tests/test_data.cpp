#include "xdyn/core/unit_tests/test_data.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

std::string test_data::path(const std::string& name)
{
    const char* const moved = std::getenv("XDYN_TEST_DATA_DIR");
    const std::string dir = moved != nullptr and *moved != '\0' ? moved : XDYN_TEST_DATA_DIR;
    return dir + "/" + name;
}

std::string test_data::read(const std::string& name)
{
    std::ifstream file(path(name), std::ios::binary);
    if (not file)
        throw std::runtime_error("Cannot open test fixture " + path(name));
    std::stringstream contents;
    contents << file.rdbuf();
    return contents.str();
}
