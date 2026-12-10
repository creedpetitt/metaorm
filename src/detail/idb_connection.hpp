#pragma once

#include <detail/idb_result.hpp>
#include <metaorm/mapping/parameter.hpp>

#include <memory>
#include <span>
#include <string_view>

namespace metaorm::detail {

/**
 * Internal backend interface for a single database connection.
 */
class IDbConnection {
public:
    virtual ~IDbConnection() = default;

    virtual bool isOpen() const noexcept = 0;
    virtual std::unique_ptr<IDbResult> query(std::string_view sql) = 0;
    virtual std::unique_ptr<IDbResult> queryParams(
        std::string_view sql, std::span<const Parameter> params) = 0;
};

} // namespace metaorm::detail
