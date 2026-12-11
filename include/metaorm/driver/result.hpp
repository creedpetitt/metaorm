#pragma once

#include <memory>
#include <string_view>

namespace metaorm {

namespace detail {
class IDbResult;
}

/**
 * Lightweight, copyable handle to a query result set.
 *
 * Returned std::string_view values borrow from the underlying result buffer
 * and remain valid only while at least one Result sharing it is alive.
 */
class Result {
public:
    explicit Result(std::unique_ptr<detail::IDbResult> internalRes);
    Result(const Result&) = default;
    Result& operator=(const Result&) = default;
    Result(Result&&) noexcept = default;
    Result& operator=(Result&&) noexcept = default;
    ~Result() = default;

    int rows() const;
    int columns() const;
    std::string_view columnName(int col) const;
    int affectedRows() const;
    bool isNull(int row, int col) const;
    std::string_view value(int row, int col) const;

private:
    std::shared_ptr<detail::IDbResult> impl_;
};

} // namespace metaorm
