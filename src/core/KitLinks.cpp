#include "KitManagement.hpp"

namespace sdi::kits {
    namespace {
        constexpr std::array linkKeys{
            "link-p2-icons", "link-p2-primary", "link-p2-secondary", "link-p2-glow", "link-p2-effects", "invert-p2-colors",
        };

        constexpr std::array savedLinkKeys{
            "kit-link-icons", "kit-link-primary", "kit-link-secondary", "kit-link-glow", "kit-link-effects", "kit-link-invert",
        };

        constexpr auto linksMigratedKey = "migrated-kit-links-v1";

        struct Links {
            LinkValues values{};

            Links() {
                auto mod = geode::Mod::get();

                if (!mod -> getSavedValue<bool>(linksMigratedKey, false)) {
                    auto &settings = mod -> getSavedSettingsData();

                    LinkValues legacy{};

                    for (size_t i = 0; i < linkKeys.size(); ++i) {
                        legacy[i] = settings[linkKeys[i]].asBool().unwrapOr(false);
                    }

                    legacy = migrateLegacyLinks(legacy, settings["link-p2-colors"].asBool().unwrapOr(false), settings["migrated-p2-palette-links"].asBool().unwrapOr(false));

                    for (size_t i = 0; i < savedLinkKeys.size(); ++i) {
                        // Preserve values already written if a previous migration was interrupted.
                        if (!mod -> hasSavedValue(savedLinkKeys[i])) {
                            mod -> setSavedValue<bool>(savedLinkKeys[i], legacy[i]);
                        }
                    }

                    mod -> setSavedValue<bool>(linksMigratedKey, true);
                }

                for (size_t i = 0; i < savedLinkKeys.size(); ++i) {
                    values[i] = mod -> getSavedValue<bool>(savedLinkKeys[i], false);
                }
            }
        };

        Links &links() {
            static Links links;

            return links;
        }

    }

    void initializeKitLinks() {
        (void)links();
    }

    bool isLinked(Link link) {
        return links().values[static_cast<size_t>(link)];
    }

    LinkValues kitLinks() {
        return links().values;
    }

    void saveKitLinks(LinkValues const &values) {
        auto &state = links().values;

        for (size_t i = 0; i < state.size(); ++i) {
            if (state[i] != values[i]) {
                state[i] = values[i];
                geode::Mod::get() -> setSavedValue<bool>(savedLinkKeys[i], values[i]);
            }
        }
    }

    void setLink(Link link, bool enabled) {
        auto values = kitLinks();
        auto index = static_cast<size_t>(link);

        if (values[index] != enabled) {
            auto before = capture();

            values[index] = enabled;

            saveKitLinks(values);
            finishOperation(before);
        }
    }
}
