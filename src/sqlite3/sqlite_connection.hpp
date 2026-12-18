#pragma once

#include <detail/idb_connection.hpp>
#include <detail/idb_result.hpp>
#include <metaorm/mapping/parameter.hpp>

#include <sqlite3.h>

#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace metaorm::sqlite::detail {
/**
 * SQLite3 wrapper implementing IDbConnection.
 */
class SqliteConnection final : public metaorm::detail::IDbConnection {
public:
    explicit SqliteConnection(const std::string& connString);
    SqliteConnection(SqliteConnection&& other) noexcept;
    SqliteConnection& operator=(SqliteConnection&& other) noexcept;
    ~SqliteConnection() override;

    SqliteConnection(const SqliteConnection&) = delete;
    SqliteConnection& operator=(const SqliteConnection&) = delete;

    [[nodiscard]] bool isOpen() const noexcept override;
    std::unique_ptr<metaorm::detail::IDbResult> query(std::string_view sql) override;
    std::unique_ptr<metaorm::detail::IDbResult> queryParams(
        std::string_view sql, std::span<const Parameter> params) override;

private:
    void ensureOpen() const;

    sqlite3* db_{nullptr};
};
}


