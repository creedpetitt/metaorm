#pragma once

#include <metaorm/mapping/parameter.hpp>

#include <string_view>
#include <vector>

namespace metaorm::sql {

/**
 * Generated SQL statement and its ordered bound parameters.
 */
struct Command {
    std::string_view sql;
    std::vector<Parameter> parameters;
};

} // namespace metaorm::sql
