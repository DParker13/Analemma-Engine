/**
 * @file sprite.cpp
 * @author Daniel Parker (DParker13)
 * @brief Sprite component. Used for rendering a sprite.
 * @version 0.1
 * @date 2026-12-30
 *
 * @copyright Copyright (c) 2026
 */

#include <AnalemmaEngine/components/rendering/sprite.hpp>

namespace AE::Components {
    void Sprite::Serialize(Core::ISerializationWriter &out) const {
        out.BeginSection("Sprite");
        if (!m_texture_path.empty()) {
            out.Write("texture_path", m_texture_path);
        }
        out.EndSection();
    }

    void Sprite::Deserialize(Core::ISerializationReader &in) {
        in.BeginSection("Sprite");
        in.Read("texture_path", m_texture_path);
        in.EndSection();
    }

} // namespace AE::Components