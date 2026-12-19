#pragma once
#include <Geode/Geode.hpp>
#include <array>
#include <cmath>
#include <numbers>

namespace sdi::ui {
    using namespace geode::prelude;

    class SelectionCorners final : public CCNode {
    public:
        static SelectionCorners *create(CCSize size) {
            auto corners = new SelectionCorners;

            if (!corners -> init()) {
                delete corners;

                return nullptr;
            }

            corners -> m_size = size;

            for (auto &segment : corners -> m_segments) {
                segment = CCLayerColor::create({255, 255, 255, 255}, 1.f, 1.f);
                segment -> setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
                corners -> addChild(segment);
            }

            corners -> updateAppearance(0.f);
            corners -> setVisible(false);
            corners -> autorelease();

            return corners;
        }

        void setMode(IconType mode) {
            if (m_mode == mode) {
                return;
            }

            m_mode = mode;
            updateAppearance(m_expansion);
        }

        void setActive(bool active) {
            if (active == isVisible()) {
                return;
            }

            setVisible(active);

            if (active) {
                m_elapsed = 0.f;
                updateAppearance(0.f);
                scheduleUpdate();
            } else {
                unscheduleUpdate();
            }
        }

        void update(float delta) override {
            constexpr float openingTime = 1.05f;
            constexpr float closingTime = 1.45f;
            m_elapsed = std::fmod(m_elapsed + delta, openingTime + closingTime);

            bool opening = m_elapsed < openingTime;
            float progress = opening ? m_elapsed / openingTime : (m_elapsed - openingTime) / closingTime;
            float eased = .5f * (1.f - std::cos(std::numbers::pi_v<float> * progress));

            updateAppearance(opening ? eased : 1.f - eased);
        }

    private:
        struct Padding {
            float left, top, right, bottom;
        };

        CCSize m_size;

        IconType m_mode = IconType::Cube;

        std::array<CCLayerColor *, 4> m_segments{};

        float m_elapsed = 0.f;
        float m_expansion = 0.f;

        Padding padding() const {
            switch (m_mode) {
                case IconType::Ufo:
                    return {2.f, 3.f, 4.f, 4.f};
                case IconType::Spider:
                    return {4.f, 9.f, 3.f, 5.f};
                case IconType::Swing:
                    return {3.f, 4.f, 2.f, 1.f};
                default:
                    return {};
            }
        }

        void updateAppearance(float expansion) {
            m_expansion = expansion;

            constexpr float maxSpread = 1.45f;

            float spread = maxSpread * expansion;
            float x = m_size.width / 2.f + spread;
            float y = m_size.height / 2.f + spread;

            auto extra = padding();

            float left = -x - extra.left;
            float top = y + extra.top;
            float right = x + extra.right;
            float bottom = -y - extra.bottom;

            constexpr float length = 10.f;
            constexpr float thickness = 1.4f;
            constexpr float minimumOpacity = .65f;

            auto opacity = static_cast<GLubyte>(std::lround(255.f * std::lerp(1.f, minimumOpacity, expansion)));

            // Butt the arms together so the joint has the same opacity as the stroke.
            const std::array positions{
                CCPoint{left, top - thickness},
                CCPoint{left, top - length},
                CCPoint{right - length, bottom},
                CCPoint{right - thickness, bottom + thickness},
            };

            const std::array sizes{
                CCSize{length, thickness},
                CCSize{thickness, length - thickness},
                CCSize{length, thickness},
                CCSize{thickness, length - thickness},
            };

            for (size_t i = 0; i < m_segments.size(); ++i) {
                m_segments[i] -> setPosition(positions[i]);

                if (m_segments[i] -> getContentSize() != sizes[i]) {
                    m_segments[i] -> setContentSize(sizes[i]);
                }

                m_segments[i] -> setOpacity(opacity);
            }
        }
    };
}
