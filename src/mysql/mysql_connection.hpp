#pragma once

#include <detail/idb_connection.hpp>
#include <detail/idb_result.hpp>
#include <metaorm/mapping/parameter.hpp>

#include <mysql.h>

#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace metaorm::mysql::detail {

/**
 * MySQL libmysqlclient wrapper implementing IDbConnection.
 *
 * Supported URI format:
 *   mysql://[user[:password]@]host[:port][/database][?socket=...|unix_socket=...|connect_timeout=N]
 */
class MySqlConnection final : public metaorm::detail::IDbConnection {
public:
    explicit MySqlConnection(const std::string& connString);
    MySqlConnection(MySqlConnection&& other) noexcept;
    MySqlConnection& operator=(MySqlConnection&& other) noexcept;
    ~MySqlConnection() override;

    MySqlConnection(const MySqlConnection&) = delete;
    MySqlConnection& operator=(const MySqlConnection&) = delete;

    [[nodiscard]] bool isOpen() const noexcept override;
    std::unique_ptr<metaorm::detail::IDbResult> query(std::string_view sql) override;
    std::unique_ptr<metaorm::detail::IDbResult> queryParams(
        std::string_view sql, std::span<const Parameter> params) override;

private:
    void ensureOpen() const;

    MYSQL* conn_{nullptr};
};

} // namespace metaorm::mysql::detail
