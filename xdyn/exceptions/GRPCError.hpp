#pragma once

#include "ssc/exception_handling.hpp"

class GRPCError : public ssc::exception_handling::Exception {
public:
    using Exception::Exception;
};
