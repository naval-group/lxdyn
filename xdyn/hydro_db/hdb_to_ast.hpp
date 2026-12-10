#pragma once

#include "xdyn/hydro_db/hdb_parser_internal_data_structures.hpp"

namespace hdb {
AST parse(const std::string& contents);
}
