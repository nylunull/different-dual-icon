#include "KitActions.hpp"
#include "PopupControls.hpp"
#include "../DualIconTools.hpp"
#include "../Notifications.hpp"
#include <algorithm>

namespace sdi::ui::tools {
    using kits::Category;

    namespace {
        constexpr CCSize modalButtonSize {92.f, 27.f};

        void copyKit(KitSlot from, Category category) {
            auto to = from == KitSlot::P1 ? KitSlot::P2 : KitSlot::P1;
            auto before = sdi::kits::capture();

            sdi::kits::copy(from, to, category);

            if (from == KitSlot::P1 && (category == Category::All || category == Category::Icons)) {
                sdi::kits::setP2PreviewMode(sdi::kits::garagePreviewMode(KitSlot::P1));
            }

            if (from == KitSlot::P1 && category == Category::All) {
                sdi::kits::saveKitLinks({});
            }

            if (sdi::kits::finishOperation(before)) {
                showKitNotification(fmt::format("{} copied to {}.", categoryName(category), playerName(to)), NotificationIcon::Success);
            } else {
                showKitNotification("The selected kit values already match.", NotificationIcon::Info);
            }
        }

        class ConfirmPopup : public ToolsPopup {
            geode::Function<void()> m_confirm;

            bool init(std::string title, std::string heading, std::string detail, std::string note, char const *verb, GeodeButtonSprite style, geode::Function<void()> confirm) {
                auto width = std::min(318.f, CCDirector::get() -> getWinSize().width - 44.f);

                if (!ToolsPopup::init(width, 162.f, GeodePopupStyle::Alt)) {
                    return false;
                }

                m_confirm = std::move(confirm);
                m_noElasticity = true;

                setTitle(std::move(title));
                setID("kit-confirmation-popup"_spr);

                auto center = width / 2.f;
                auto summaryWidth = width - 44.f;
                auto summary = panel({summaryWidth, 66.f}, 70);

                if (!summary) {
                    return false;
                }

                summary -> setPosition({center, 85.f});
                m_mainLayer -> addChild(summary);

                auto addLine = [&](std::string const &text, float y, float scale, ccColor3B color) {
                    auto line = label(summary, text.c_str(), {summaryWidth / 2.f, y}, scale);
                    line -> setColor(color);
                    line -> limitLabelWidth(summaryWidth - 20.f, scale, 0.23f);
                };

                addLine(heading, note.empty() ? 45.f : 49.f, 0.49f, {255, 255, 255});
                addLine(detail, note.empty() ? 22.f : 30.f, 0.36f, {255, 255, 255});

                if (!note.empty()) {
                    addLine(note, 14.f, 0.31f, secondaryText());
                }

                actionButton(m_mainLayer, "Cancel", nullptr, {center - 53.f, 27.f}, modalButtonSize, GeodeButtonSprite::Default, "cancel", [this](auto sender) { onClose(sender); });
                actionButton(m_mainLayer, verb, nullptr, {center + 53.f, 27.f}, modalButtonSize, style, "confirm", [this](auto sender) {
                    auto confirm = std::move(m_confirm);
                    onClose(sender);
                    confirm();
                });

                return true;
            }

        public:
            static void open(std::string title, std::string heading, std::string detail, std::string note, char const *verb, GeodeButtonSprite style, geode::Function<void()> confirm) {
                auto popup = new ConfirmPopup();

                if (popup -> init(std::move(title), std::move(heading), std::move(detail), std::move(note), verb, style, std::move(confirm))) {
                    popup -> autorelease();
                    popup -> show();
                } else {
                    delete popup;
                }
            }
        };
    }

    void requestCopy(KitSlot from, Category category) {
        auto title = from == KitSlot::P1 ? "Copy P1 to P2?" : "Copy P2 to P1?";
        auto contents = copyContents[static_cast<size_t>(category)];

        auto note = from == KitSlot::P1 && category == Category::All ? "Turns off P2 links so the copy can be edited independently." : "P2's active links stay enabled.";

        ConfirmPopup::open(title, categoryName(category), contents, note, "Copy", GeodeButtonSprite::Enable, [from, category] { copyKit(from, category); });
    }

    void requestReset() {
        ConfirmPopup::open("Reset P2?", "Restore P2's defaults", "Icons, general and mode colors, glow and effects", "Also turns off all P2 links and color inversion.", "Reset", GeodeButtonSprite::Delete, [] {
            auto changed = sdi::kits::resetP2();
            showKitNotification(changed ? "P2 kit reset." : "P2 already uses the defaults.", changed ? NotificationIcon::Success : NotificationIcon::Info);
        });
    }
}

using namespace sdi::ui::tools;

void sdi::ui::offerInitialCopy() {
    auto mod = Mod::get();

    constexpr auto key = "offered-initial-p2-copy";

    if (mod -> getSavedValue<bool>(key, false) || kits::hasSavedP2Kit()) {
        return;
    }

    mod -> setSavedValue(key, true);

    ConfirmPopup::open("Start P2 from P1?", "Use P1's kit as a starting point", copyContents[0], "P2 can still be customized afterwards.", "Copy Kit", GeodeButtonSprite::Enable, [] {
        if (!kits::hasSavedP2Kit()) {
            copyKit(KitSlot::P1, Category::All);
        }
    });
}
