#pragma once

#include <string_view>

namespace metaorm::detail {

/**
 * Internal backend interface for query result sets.
 */
class IDbResult {
public:
    virtual ~IDbResult() = default;

    virtual int rows() const = 0;
    virtual int columns() const = 0;
    virtual std::string_view columnName(int col) const = 0;
    virtual int affectedRows() const = 0;
    virtual bool isNull(int row, int col) const = 0;
    virtual std::string_view value(int row, int col) const = 0;
};

} // namespace metaorm::detail
