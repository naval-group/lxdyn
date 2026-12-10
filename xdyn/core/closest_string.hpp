/*
 * closest_string.hpp
 */

#pragma once

#include <string>
#include <vector>

/** By Levenshtein distance; "" when `strings_to_test` is empty */
std::string closest_string(
    const std::string& string_to_match,
    const std::vector<std::string>& strings_to_test);
