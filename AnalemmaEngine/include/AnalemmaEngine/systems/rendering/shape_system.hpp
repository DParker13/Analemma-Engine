/**
 * @file shape_system.hpp
 * @author Daniel Parker (DParker13)
 * @brief System for 2D basic shape rendering.
 * @version 0.1
 * @date 2025-03-02
 *
 * @copyright Copyright (c) 2025
 */

#pragma once

#include <AnalemmaEngine/components/miscellaneous/transform_2d.hpp>
#include <AnalemmaEngine/components/rendering/shape.hpp>
#include <AnalemmaEngine/components/rendering/texture.hpp>
#include <AnalemmaEngine/core/system.hpp>

namespace AE::Systems {
    using Components::Shape;
    using Components::Texture;
    using Components::Transform2D;
    using Core::EntityID;

    // Forward declaration
    class CameraSystem;

    /// @brief System responsible for rendering 2D shapes based on their Transform2D, Texture, and Shape components.
    /// @details This system iterates over all entities with Transform2D, Texture, and Shape components and renders them
    /// accordingly.
    class ShapeSystem : public Core::GameSystemBase<Transform2D, Texture, Shape> {
    public:
        DEFINE_NAME("Shape System")

    public:
        ShapeSystem() = default;

        void OnWindowResize(SDL_Event &event) override;
        void OnRender() override;
    };
} // namespace AE::Systems