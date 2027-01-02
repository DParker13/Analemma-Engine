/**
 * @file shape.hpp
 * @author Daniel Parker (DParker13)
 * @brief Shape component. Used for rendering a shape.
 * @version 0.1
 * @date 2025-02-23
 *
 * @copyright Copyright (c) 2025
 */

#pragma once

#include <AnalemmaEngine/core/all_core.hpp>

namespace AE::Components {

    /// @brief Component for defining a renderable shape.
    /// @details Supports different shape types such as boxes and circles, and allows specifying fill and color.
    struct Shape : public Core::IComponent, public Core::DirtyFlagBase {
        enum class ShapeType { Box, Circle };

        ShapeType m_type = ShapeType::Box;
        bool m_filled = false;
        SDL_Color m_color = {255, 255, 255, 255};

        DEFINE_NAME("Shape");
        Shape() = default;

        void Serialize(Core::ISerializationWriter &out) const override;
        void Deserialize(Core::ISerializationReader &in) override;
    };
} // namespace AE::Components