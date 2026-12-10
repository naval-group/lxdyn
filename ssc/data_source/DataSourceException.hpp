#pragma once

#include "ssc/exception_handling/Exception.hpp"

namespace ssc {
namespace data_source {
class DataSourceException : public ::ssc::exception_handling::Exception {
public:
    using Exception::Exception;
};
}  // namespace data_source
}  // namespace ssc
