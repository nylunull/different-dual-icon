#pragma once
#include <Geode/Geode.hpp>
#include <Geode/loader/Event.hpp>

namespace sdi {
struct IconPresetApplied : geode::Event<IconPresetApplied, bool()> {};
} // namespace sdi
