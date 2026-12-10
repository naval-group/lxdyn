#pragma once

#include "xdyn/hydro_db/hdb_parser_internal_data_structures.hpp"

std::ostream& operator<<(std::ostream& os, const hdb::Key<double>& k);
std::ostream& operator<<(std::ostream& os, const hdb::Key<std::string>& k);
std::ostream& operator<<(std::ostream& os, const hdb::Values& k);
std::ostream& operator<<(std::ostream& os, const hdb::MatrixSection& k);
std::ostream& operator<<(std::ostream& os, const hdb::AST& f);
