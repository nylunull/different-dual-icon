#include "../src/core/LinkMigration.hpp"
#include <cassert>

int main() {
    using namespace sdi::kits;

    for (unsigned mask = 0; mask < 64; ++mask) {
        LinkValues legacy{};

        for (unsigned i = 0; i < legacy.size(); ++i) {
            legacy[i] = (mask & (1u << i)) != 0;
        }

        assert(migrateLegacyLinks(legacy, false, false) == legacy);
        assert(migrateLegacyLinks(legacy, true, true) == legacy);

        auto migrated = migrateLegacyLinks(legacy, true, false);

        for (unsigned i = 0; i < legacy.size(); ++i) {
            assert(migrated[i] == (i == 1 || i == 2 || legacy[i]));
        }
    }
}
