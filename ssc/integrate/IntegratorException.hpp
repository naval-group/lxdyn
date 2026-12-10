#pragma once

#include "ssc/exception_handling/Exception.hpp"

class IntegratorException : public ssc::exception_handling::Exception {
public:
    using Exception::Exception;
};
