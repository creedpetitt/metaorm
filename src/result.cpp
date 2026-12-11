#include <metaorm/driver/result.hpp>

#include <detail/idb_result.hpp>

#include <memory>
#include <utility>

namespace metaorm {

Result::Result(std::unique_ptr<detail::IDbResult> internalRes)
    : impl_{std::move(internalRes)} {}

int Result::rows() const {
    return impl_->rows();
}

int Result::columns() const {
    return impl_->columns();
}

std::string_view Result::columnName(const int col) const {
    return impl_->columnName(col);
}

int Result::affectedRows() const {
    return impl_->affectedRows();
}

bool Result::isNull(const int row, const int col) const {
    return impl_->isNull(row, col);
}

std::string_view Result::value(const int row, const int col) const {
    return impl_->value(row, col);
}

} // namespace metaorm
