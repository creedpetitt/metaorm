#include <metaorm/driver/database.hpp>

#include <detail/idb_connection.hpp>

#ifdef METAORM_HAS_POSTGRES
#include <postgres/pg_connection.hpp>
#endif

#ifdef METAORM_HAS_SQLITE3
#include <sqlite3/sqlite_connection.hpp>
#endif

#ifdef METAORM_HAS_MYSQL
#include <mysql/mysql_connection.hpp>
#endif

#include <stdexcept>
#include <utility>

namespace metaorm {

namespace {

struct ConnectionSetup {
    Dialect dialect;
    std::unique_ptr<detail::IDbConnection> conn;
};

ConnectionSetup makeConnection(const std::string& connString) {
    if (connString.starts_with("postgres://") || connString.starts_with("postgresql://")) {
#ifdef METAORM_HAS_POSTGRES
        return {Dialect::Postgres, std::make_unique<postgres::detail::PgConnection>(connString)};
#else
        throw std::runtime_error{"PostgreSQL driver support is not enabled in this build"};
#endif
    }

    if (connString.starts_with("sqlite://")) {
#ifdef METAORM_HAS_SQLITE3
        return {Dialect::Sqlite, std::make_unique<sqlite::detail::SqliteConnection>(connString)};
#else
        throw std::runtime_error{"SQLite3 driver support is not enabled in this build"};
#endif
    }

    if (connString.starts_with("mysql://")) {
#ifdef METAORM_HAS_MYSQL
        return {Dialect::MySql, std::make_unique<mysql::detail::MySqlConnection>(connString)};
#else
        throw std::runtime_error{"MySQL driver support is not enabled in this build"};
#endif
    }

    throw std::invalid_argument{"Unsupported database URI scheme: " + connString};
}

} // namespace

class Database::Impl {
public:
    explicit Impl(const std::string& connString) {
        auto [dialect, conn]{makeConnection(connString)};
        dialect_ = dialect;
        conn_ = std::move(conn);
    }

    Dialect dialect_{};
    std::unique_ptr<detail::IDbConnection> conn_{};
};

Database::Database(std::string connString)
    : impl_{std::make_unique<Impl>(connString)} {}

Database::Database(Database&&) noexcept = default;
Database& Database::operator=(Database&&) noexcept = default;
Database::~Database() = default;

Dialect Database::dialect() const noexcept {
    return impl_->dialect_;
}

Result Database::query(const std::string_view sql) const {
    return Result{impl_->conn_->query(sql)};
}

Result Database::queryParams(
    const std::string_view sql, const std::span<const Parameter> params) const {
    return Result{impl_->conn_->queryParams(sql, params)};
}

} // namespace metaorm
