#pragma once

#include <detail/idb_connection.hpp>
#include <metaorm/mapping/parameter.hpp>
#include <postgres/pg_result.hpp>

#include <libpq-fe.h>

#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace metaorm::postgres::detail {

/**
 * PostgreSQL libpq wrapper implementing IDbConnection.
 */
class PgConnection final : public metaorm::detail::IDbConnection {
public:
    explicit PgConnection(const std::string& connString);
    PgConnection(PgConnection&& other) noexcept;
    PgConnection& operator=(PgConnection&& other) noexcept;
    ~PgConnection() override;

    PgConnection(const PgConnection&) = delete;
    PgConnection& operator=(const PgConnection&) = delete;

    bool isOpen() const noexcept override;
    std::unique_ptr<metaorm::detail::IDbResult> query(std::string_view sql) override;
    std::unique_ptr<metaorm::detail::IDbResult> queryParams(
        std::string_view sql, std::span<const Parameter> params) override;

private:
    void ensureOpen() const;
    std::unique_ptr<PgResult> checkAndWrap(PGresult* raw) const;

    PGconn* conn_{nullptr};
};

} // namespace metaorm::postgres::detail
