/**
 * @file sprite_system.hpp
 * @author Daniel Parker (DParker13)
 * @brief System for 2D sprite rendering.
 * @version 0.1
 * @date 2026-12-30
 *
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <AnalemmaEngine/components/miscellaneous/transform_2d.hpp>
#include <AnalemmaEngine/components/rendering/sprite.hpp>
#include <AnalemmaEngine/components/rendering/texture.hpp>
#include <AnalemmaEngine/core/system.hpp>

namespace AE::Systems {
    using Components::Sprite;
    using Components::Texture;
    using Components::Transform2D;
    using Core::EntityID;

    // Forward declaration
    class CameraSystem;

    /**
     * @brief Renders 2D sprites
     *
     * Draws textured sprites to screen.
     * Processes entities with Transform2D and Texture components.
     */
    class SpriteSystem : public Core::GameSystemBase<Transform2D, Texture, Sprite> {
    public:
        DEFINE_NAME("Sprite System")

    public:
        SpriteSystem() = default;

        void OnWindowResize(SDL_Event &event) override;
        void OnRender() override;
    };
} // namespace AE::Systems