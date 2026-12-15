#pragma once

#include <metaorm/driver/database.hpp>
#include <metaorm/driver/dialect.hpp>
#include <metaorm/driver/result.hpp>
#include <metaorm/mapping/materialize.hpp>
#include <metaorm/sql/create_table.hpp>
#include <metaorm/sql/insert.hpp>
#include <metaorm/sql/remove.hpp>
#include <metaorm/sql/select.hpp>
#include <metaorm/sql/update.hpp>

#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace metaorm {

namespace detail {

template<typename CommandFn>
Result execDialectCommand(Database& db, CommandFn&& makeCommand) {
    switch (db.dialect()) {
        case Dialect::Postgres: {
            const auto cmd{makeCommand(std::integral_constant<Dialect, Dialect::Postgres>{})};
            return db.queryParams(cmd.sql, cmd.parameters);
        }
        case Dialect::Sqlite: {
            const auto cmd{makeCommand(std::integral_constant<Dialect, Dialect::Sqlite>{})};
            return db.queryParams(cmd.sql, cmd.parameters);
        }
        case Dialect::MySql: {
            const auto cmd{makeCommand(std::integral_constant<Dialect, Dialect::MySql>{})};
            return db.queryParams(cmd.sql, cmd.parameters);
        }
    }
    std::unreachable();
}

} // namespace detail

/**
 * Creates tables for all specified entity types if they do not already exist.
 * SQL statements are generated at compile time and executed on db at runtime.
 */
template<typename... Tables>
void initTables(Database& db) {
    static_assert(sizeof...(Tables) > 0, "initTables requires at least one entity type");
    switch (db.dialect()) {
        case Dialect::Postgres:
            (db.query(sql::createTable<Dialect::Postgres, Tables>({.ifNotExists = true})), ...);
            return;
        case Dialect::Sqlite:
            (db.query(sql::createTable<Dialect::Sqlite, Tables>({.ifNotExists = true})), ...);
            return;
        case Dialect::MySql:
            (db.query(sql::createTable<Dialect::MySql, Tables>({.ifNotExists = true})), ...);
            return;
    }
    std::unreachable();
}

/**
 * Inserts an entity into its corresponding table using compile-time SQL
 * and typed parameter binding.
 */
template<typename Table>
Result insert(Database& db, const Table& entity) {
    return detail::execDialectCommand(
        db, [&](const auto d) { return sql::insert<d.value>(entity); });
}

/**
 * Selects all rows from Table's table and materializes them into entities.
 */
template<typename Table>
std::vector<std::remove_cvref_t<Table>> selectAll(Database& db) {
    switch (db.dialect()) {
        case Dialect::Postgres:
            return detail::materialize<Table>(db.query(sql::selectAll<Dialect::Postgres, Table>()));
        case Dialect::Sqlite:
            return detail::materialize<Table>(db.query(sql::selectAll<Dialect::Sqlite, Table>()));
        case Dialect::MySql:
            return detail::materialize<Table>(db.query(sql::selectAll<Dialect::MySql, Table>()));
    }
    std::unreachable();
}

/**
 * Finds a single entity by primary key, returning std::nullopt when no row matches.
 */
template<typename Table, typename... Pks>
std::optional<std::remove_cvref_t<Table>> findByPk(Database& db, const Pks&... pks) {
    const Result res{detail::execDialectCommand(
        db, [&](const auto d) { return sql::findByPk<d.value, Table>(pks...); })};
    auto rows{detail::materialize<Table>(res)};
    if (rows.empty()) {
        return std::nullopt;
    }
    if (rows.size() > 1) {
        throw std::runtime_error{"findByPk returned more than one row"};
    }
    return std::move(rows.front());
}

/**
 * Updates an entity's non-primary, non-generated columns matching its primary key.
 */
template<typename Table>
Result update(Database& db, const Table& entity) {
    return detail::execDialectCommand(
        db, [&](const auto d) { return sql::update<d.value>(entity); });
}

/**
 * Removes the row matching the entity's primary key.
 */
template<typename Table>
Result remove(Database& db, const Table& entity) {
    return detail::execDialectCommand(
        db, [&](const auto d) { return sql::remove<d.value>(entity); });
}

/**
 * Removes the row matching the supplied primary key values.
 */
template<typename Table, typename... Pks>
Result removeByPk(Database& db, const Pks&... pks) {
    return detail::execDialectCommand(
        db, [&](const auto d) { return sql::removeByPk<d.value, Table>(pks...); });
}

} // namespace metaorm
