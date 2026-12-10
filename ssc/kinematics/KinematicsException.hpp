#pragma once

#include "ssc/exception_handling/Exception.hpp"

namespace ssc {
namespace kinematics {
class KinematicsException : public ::ssc::exception_handling::Exception {
public:
    using Exception::Exception;
};
}  // namespace kinematics
}  // namespace ssc
