/**
 * @file sprite_system.cpp
 * @author Daniel Parker
 * @brief System for rendering 2D sprites to a texture.
 * @version 0.1
 * @date 2025-09-11
 *
 * @copyright Copyright (c) 2025
 */

#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/systems/rendering/sprite_system.hpp>

#include <SDL3_image/SDL_image.h>

namespace AE::Systems {
    void SpriteSystem::OnWindowResize(SDL_Event &event) {
        for (auto &entity : m_entities) {
            auto &sprite = g_ecs.GetComponent<Sprite>(entity);
            sprite.MarkDirty();
        }
    }

    void SpriteSystem::OnRender() {
        for (auto &entity : m_entities) {
            auto &sprite = g_ecs.GetComponent<Sprite>(entity);

            if (sprite.IsDirty()) {
                auto &texture = g_ecs.GetComponent<Texture>(entity);
                SDL_DestroyTexture(texture.m_texture);

                SDL_Texture *sprite_texture = IMG_LoadTexture(g_app.GetRenderer(), sprite.m_texture_path.c_str());
                if (sprite_texture) {
                    SDL_GetTextureSize(sprite_texture, &texture.m_size.x, &texture.m_size.y);
                    texture.m_texture = sprite_texture;
                }

                sprite.MarkClean();
            }
        }
    }
} // namespace AE::Systems