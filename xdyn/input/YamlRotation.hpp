#pragma once

#include <string>
#include <vector>

struct YamlRotation {
    YamlRotation();
    YamlRotation(const std::string& order_by_, const std::vector<std::string>& convention_);
    std::string order_by;
    std::vector<std::string> convention;
};
