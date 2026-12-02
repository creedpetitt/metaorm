#include <metaorm/entity/reflection.hpp>

#include <iostream>
#include <string>

/*
 * This is a simple example of using the metaorm library to reflect on a struct.
 */

namespace {
struct User {
    int id;
    std::string name;
    double balance;
};
}  // namespace

int main() {
    User user{.id = 1, .name = "Pegasus", .balance = 250.50};

    metaorm::forEachField(user,
        [](const std::string_view name, const auto& value) {
            std::cout << name << ": " << value << '\n';
        }
    );
}