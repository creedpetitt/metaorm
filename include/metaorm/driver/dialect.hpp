#pragma once

namespace metaorm {

/**
 * Supported SQL backend dialects.
 */
enum class Dialect {
    Postgres,
    Sqlite,
    MySql
};

} // namespace metaorm
