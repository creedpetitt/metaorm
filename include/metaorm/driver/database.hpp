#pragma once

#include <metaorm/driver/dialect.hpp>
#include <metaorm/driver/result.hpp>
#include <metaorm/mapping/parameter.hpp>

#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace metaorm {

/**
 * RAII handle to an active database connection.
 */
class Database {
public:
    explicit Database(std::string connString);
    Database(Database&&) noexcept;
    Database& operator=(Database&&) noexcept;
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    Dialect dialect() const noexcept;
    Result query(std::string_view sql) const;
    Result queryParams(std::string_view sql, std::span<const Parameter> params) const;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace metaorm
