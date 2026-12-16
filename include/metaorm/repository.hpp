#pragma once

#include <metaorm/driver/database.hpp>
#include <metaorm/driver/result.hpp>
#include <metaorm/orm.hpp>

#include <optional>
#include <type_traits>
#include <vector>

namespace metaorm {

/**
 * Per-entity repository handle forwarding CRUD operations to a borrowed Database.
 */
template<typename Table>
class Repository {
public:
    using EntityType = std::remove_cvref_t<Table>;

    explicit Repository(Database& db) : db_{db} {}

    Result insert(const EntityType& entity) const {
        return metaorm::insert(db_, entity);
    }

    Result update(const EntityType& entity) const {
        return metaorm::update(db_, entity);
    }

    Result remove(const EntityType& entity) const {
        return metaorm::remove(db_, entity);
    }

    template<typename... Pks>
    Result removeByPk(const Pks&... pks) const {
        return metaorm::removeByPk<EntityType>(db_, pks...);
    }

    std::vector<EntityType> all() const {
        return metaorm::selectAll<EntityType>(db_);
    }

    template<typename... Pks>
    std::optional<EntityType> find(const Pks&... pks) const {
        return metaorm::findByPk<EntityType>(db_, pks...);
    }

private:
    Database& db_;
};

} // namespace metaorm
