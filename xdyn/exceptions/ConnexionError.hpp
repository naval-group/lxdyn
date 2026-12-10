#pragma once

#include "ssc/exception_handling.hpp"

class ConnexionError : public ssc::exception_handling::Exception {
public:
    using Exception::Exception;
};
