#include "Macros.hpp"
#include "../compatibility/Appearance.hpp"
#include "../core/KitStorage.hpp"
#include "../ui/DualIconTools.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/CharacterColorPage.hpp>
#include <array>
using namespace geode::prelude;

class $modify(MyCharacterColorPage, CharacterColorPage) {
    static constexpr std::array colorLinks{
        sdi::kits::Link::Primary, sdi::kits::Link::Secondary, sdi::kits::Link::Glow,
    };

    struct Fields {
        Ref<CCLabelBMFont> m_pLabel;
        std::array<CCMenuItemSpriteExtra*, 3> linkButtons{};
        geode::comm::ListenerHandle linkListener;
    };

    static void onModify(auto& self) {
        (void)self.setHookPriority("CharacterColorPage::onPlayerColor", Priority::Replace);
        (void)self.setHookPriority("CharacterColorPage::toggleGlow", Priority::Replace);
    }

    CCNode* colorCursor(int index) {
        if (!m_cursors || index < 0 || static_cast<unsigned>(index) >= m_cursors->count()) return nullptr;
        return typeinfo_cast<CCNode*>(m_cursors->objectAtIndex(index));
    }

    void refreshLinks() {
        if (!SDI_GET_VALUE(bool, "2pselected", false)) return;
        if (m_glowToggler) m_glowToggler->setEnabled(!sdi::kits::isLinked(sdi::kits::Link::Glow));
        for (size_t i = 0; i < colorLinks.size(); ++i) {
            auto link = m_fields->linkButtons[i];
            if (!link) continue;
            auto mode = typeinfo_cast<CCNode*>(m_modeButtons->objectAtIndex(i));
            link->setVisible(mode && mode->isVisible() && sdi::kits::isLinked(colorLinks[i]));
            if (mode) {
                auto position = mode->convertToWorldSpaceAR({12.f, 12.f});
                auto menu = link->getParent();
                link->setPosition(menu->convertToNodeSpace(position));
            }
        }
    }

    void unlinkColor(CCObject* sender) {
        sdi::kits::setLink(colorLinks[sender->getTag()], false);
    }

    bool init() {
        if (!CharacterColorPage::init()) return false;

        bool secondPlayer = SDI_GET_VALUE(bool, "2pselected", false);
        if (secondPlayer && m_playerObjects) {
            auto kit = sdi::kits::loadEffective(sdi::KitSlot::P2);
            static constexpr IconType icons[] = {
                IconType::Cube, IconType::Ship, IconType::Ball, IconType::Ufo,
                IconType::Wave, IconType::Robot, IconType::Spider, IconType::Swing,
            };
            for (unsigned i = 0; i < std::size(icons) && i < m_playerObjects->count(); ++i) {
                if (auto icon = typeinfo_cast<SimplePlayer*>(m_playerObjects->objectAtIndex(i))) {
                    icon->updatePlayerFrame(kit.*sdi::kits::frame(icons[i]), icons[i]);
                }
            }
            if (m_glowToggler) {
                m_glowToggler->toggle(!kit.glow);
            }
            updateIconColors();
        }

        if (auto cursor = colorCursor(0)) {
            auto label = CCLabelBMFont::create(secondPlayer ? "P2" : "P1", "bigFont.fnt");
            m_fields->m_pLabel = label;
            label->setScale(0.3f);
            label->setAnchorPoint({secondPlayer ? 1.f : 0.f, 1.f});
            label->setColor(secondPlayer ? ccc3(0, 255, 255) : ccc3(255, 255, 0));
            label->setID("player-label"_spr);
            cursor->addChild(label);
            label->setPosition({secondPlayer ? cursor->getContentWidth() - 2.5f : 2.5f, cursor->getContentHeight() - 1.f});
        }
        if (secondPlayer && m_modeButtons && m_buttonMenu) {
            for (unsigned i = 0; i < colorLinks.size() && i < m_modeButtons->count(); ++i) {
                auto sprite = sdi::ui::linkSprite(13.f);
                if (!sprite) continue;
                auto link = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(MyCharacterColorPage::unlinkColor));
                link->setID(fmt::format("{}/unlink-color-{}", Mod::get()->getID(), i));
                link->setTag(i);
                m_buttonMenu->addChild(link, 10);
                m_fields->linkButtons[i] = link;
            }
            refreshLinks();
            m_fields->linkListener = sdi::kits::AppearanceChanged{}.listen([this] {
                if (!isRunning()) return;
                updateColorMode(m_colorMode);
                if (m_glowToggler) m_glowToggler->toggle(!sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::glow));
                updateIconColors();
            });
        }
        return true;
    }

    void toggleShip(CCObject* sender) {
        CharacterColorPage::toggleShip(sender);

        if (SDI_GET_VALUE(bool, "2pselected", false)) {
            auto button = typeinfo_cast<CCMenuItemSprite*>(sender);
            auto ship = button ? typeinfo_cast<SimplePlayer*>(button->getNormalImage()) : nullptr;
            if (!ship) return;

            switch (sender->getTag()) {
                case 1:
                    ship->updatePlayerFrame(sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::ship), IconType::Ship);
                    break;
                case 8:
                    ship->updatePlayerFrame(sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::jetpack), IconType::Jetpack);
                    break;
                default:
                    log::warn("Color picker toggleShip: unexpected tag {}", sender->getTag());
                    break;
            }
        }
    }


    void updateColorMode(int p0) {
        CharacterColorPage::updateColorMode(p0);
        refreshLinks();

        if (auto cursor = colorCursor(p0); cursor && m_fields->m_pLabel) {
            m_fields->m_pLabel->removeFromParentAndCleanup(false);
            cursor->addChild(m_fields->m_pLabel.data());
        }

        if (SDI_GET_VALUE(bool, "2pselected", false) && m_colorButtons && m_buttonMenu && m_mainLayer) {
            auto kit = sdi::kits::loadEffective(sdi::KitSlot::P2);
            auto color1 = kit.primary;
            auto color2 = kit.secondary;
            auto colorglow = kit.resolvedGlowColor();

            for (auto [i, sprite] : CCDictionaryExt<intptr_t, ColorChannelSprite*>(m_colorButtons)) {
                if (auto cursor = colorCursor(0); i == color1 && cursor && sprite && sprite->getParent()) {
                    cursor->setPosition(m_mainLayer->convertToNodeSpace(
                        m_buttonMenu->convertToWorldSpace(sprite->getParent()->getPosition())
                    ));
                }
                if (auto cursor = colorCursor(1); i == color2 && cursor && sprite && sprite->getParent()) {
                    cursor->setPosition(m_mainLayer->convertToNodeSpace(
                        m_buttonMenu->convertToWorldSpace(sprite->getParent()->getPosition())
                    ));
                }
                if (auto cursor = colorCursor(2); i == colorglow && cursor && sprite && sprite->getParent()) {
                    cursor->setPosition(m_mainLayer->convertToNodeSpace(
                        m_buttonMenu->convertToWorldSpace(sprite->getParent()->getPosition())
                    ));
                }
            }
        }
    }

    void onPlayerColor(CCObject* sender) {
        if (!sender) return;
        if (SDI_GET_VALUE(bool, "2pselected", false) && m_colorMode >= 0 && m_colorMode <= 2) {
            auto link = colorLinks[m_colorMode];
            if (sdi::kits::isLinked(link)) {
                sdi::ui::showLinkedHint();
                return;
            }
        }

        UnlockType ut;
        auto GM = GameManager::get();

        switch (m_colorMode) {
            case 0:
                ut = UnlockType::Col1;
                break;
            default:
                ut = UnlockType::Col2;
                break;
        }

        if (m_colorMode >= 0 && m_colorMode <= 2 &&
            SDI_GET_VALUE(bool, "2pselected", false) && GM->isColorUnlocked(sender->getTag(), ut)) {
            static constexpr auto fields = {sdi::kits::primary, sdi::kits::secondary, sdi::kits::glowColor};
            auto const& field = fields.begin()[m_colorMode];

            if (sdi::kits::read(sdi::KitSlot::P2, field) != sender->getTag()) {
                auto node = typeinfo_cast<CCNode*>(sender);
                if (auto cursor = colorCursor(m_colorMode); cursor && node && m_mainLayer && m_buttonMenu) {
                    cursor->setPosition(m_mainLayer->convertToNodeSpace(
                        m_buttonMenu->convertToWorldSpace(node->getPosition())
                    ));
                }
                sdi::kits::write(sdi::KitSlot::P2, field, sender->getTag());
            } else if (m_delegate) {
                m_delegate->showUnlockPopup(sender->getTag(), ut);
            }

            updateIconColors();
        } else {
            CharacterColorPage::onPlayerColor(sender);
        }
        sdi::appearance::queueUpdate();
    }

    void toggleGlow(CCObject* sender) {
        if (SDI_GET_VALUE(bool, "2pselected", false)) {
            if (sdi::kits::isLinked(sdi::kits::Link::Glow)) return;
            sdi::kits::write(sdi::KitSlot::P2, sdi::kits::glow, static_cast<CCMenuItemToggler*>(sender)->isOn());
            updateIconColors();
        } else {
            CharacterColorPage::toggleGlow(sender);
        }
        sdi::appearance::queueUpdate();
    }

    void updateIconColors() {
        CharacterColorPage::updateIconColors();

        if (SDI_GET_VALUE(bool, "2pselected", false) && m_playerObjects) {
            auto GM = GameManager::get();
            auto kit = sdi::kits::loadEffective(sdi::KitSlot::P2);
            for (auto* icon : CCArrayExt<SimplePlayer*>(m_playerObjects)) {
                icon->setColor(GM->colorForIdx(kit.primary));
                icon->setSecondColor(GM->colorForIdx(kit.secondary));
                icon->enableCustomGlowColor(GM->colorForIdx(kit.resolvedGlowColor()));
                icon->m_hasGlowOutline = kit.glow;
                icon->updateColors();
            }
        }
    }
};
