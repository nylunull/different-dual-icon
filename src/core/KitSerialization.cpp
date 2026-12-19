#include "KitFields.hpp"
#include <utility>

namespace sdi::kits {
    namespace {
        template <class T> bool decodeField(IconKit &kit, Field<T> const &field, matjson::Value const &value) {
            if constexpr (std::is_same_v<T, bool>) {
                auto parsed = value.asBool();

                if (!parsed.isOk()) {
                    return false;
                }

                kit.*field.member = parsed.unwrap();
            } else {
                auto parsed = value.asInt();

                if (!parsed.isOk() || !std::in_range<int>(parsed.unwrap())) {
                    return false;
                }

                auto minimum = field.member == &IconKit::glowColor ? -1 : 0;

                if (parsed.unwrap() < minimum) {
                    return false;
                }

                kit.*field.member = static_cast<int>(parsed.unwrap());
            }

            return true;
        }
    }

    matjson::Value encode(IconKit const &kit) {
        auto value = matjson::makeObject({});

        std::apply([&](auto const &...field) { ((value[field.key] = kit.*field.member), ...); }, detail::fields);

        value["customIcons"] = std::vector<std::string>(kit.customIcons.begin(), kit.customIcons.end());

        return value;
    }

    std::optional<IconKit> decode(matjson::Value const &value) {
        if (!value.isObject()) {
            return std::nullopt;
        }

        IconKit kit;

        auto valid = std::apply([&](auto const &...field) { return (decodeField(kit, field, value[field.key]) && ...); }, detail::fields);

        if (!valid) {
            return std::nullopt;
        }

        if (value.contains("customIcons")) {
            auto names = value["customIcons"].as<std::vector<std::string>>();

            if (!names.isOk() || names.unwrap().size() != kit.customIcons.size()) {
                return std::nullopt;
            }

            std::ranges::copy(names.unwrap(), kit.customIcons.begin());
        }

        return kit;
    }
}
