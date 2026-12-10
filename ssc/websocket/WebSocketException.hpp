#pragma once

#include "ssc/exception_handling/Exception.hpp"

namespace ssc {
namespace websocket {
class WebSocketException : public ::ssc::exception_handling::Exception {
public:
    using Exception::Exception;
};
}  // namespace websocket
}  // namespace ssc
