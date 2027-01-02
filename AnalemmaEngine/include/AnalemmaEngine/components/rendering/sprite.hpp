/**
 * @file sprite.hpp
 * @author Daniel Parker (DParker13)
 * @brief Sprite component. Used for rendering a sprite.
 * @version 0.1
 * @date 2026-12-30
 *
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <AnalemmaEngine/core/all_core.hpp>

namespace AE::Components {

    /**
     * @brief Sprite rendering component
     *
     * Renders 2D sprites with texture support.
     * Supports basic sprite properties like size, color, and visibility.
     */
    struct Sprite : public Core::IComponent, public Core::DirtyFlagBase {
        std::filesystem::path m_texture_path;

        DEFINE_NAME("Sprite");
        Sprite() = default;

        void Serialize(Core::ISerializationWriter &out) const override;
        void Deserialize(Core::ISerializationReader &in) override;
    };
} // namespace AE::Components