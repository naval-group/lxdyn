#pragma once
#include <iostream>

#define QUOTE_ME(x) #x
#define QUOTE(x) QUOTE_ME(x)
#define COUT(val)                                                                           \
    std::cout << "in file " << __FILE__ << ":" << __LINE__ << " " << #val << " = " << (val) \
              << std::endl;
#define CERR(val)                                                                           \
    std::cerr << "in file " << __FILE__ << ":" << __LINE__ << " " << #val << " = " << (val) \
              << std::endl;
