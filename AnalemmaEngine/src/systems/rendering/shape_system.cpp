/**
 * @file shape_system.cpp
 * @author Daniel Parker
 * @brief System for rendering 2D shapes to a texture.
 * @version 0.1
 * @date 2025-09-11
 *
 * @copyright Copyright (c) 2025
 */

#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/systems/rendering/shape_system.hpp>

namespace AE::Systems {
    void ShapeSystem::OnWindowResize(SDL_Event &event) {
        // Mark all shapes as dirty when the window is resized as their rendering may need to be updated to fit the new
        // window size
        for (auto &entity : m_entities) {
            auto &shape = g_ecs.GetComponent<Shape>(entity);

            shape.MarkDirty();
        }
    }

    void ShapeSystem::OnRender() {
        for (auto &entity : m_entities) {
            auto &texture = g_ecs.GetComponent<Texture>(entity);
            auto &shape = g_ecs.GetComponent<Shape>(entity);

            if (shape.IsDirty() && texture.m_texture) {
                SDL_SetRenderTarget(g_app.GetRenderer(), texture.m_texture);
                SDL_SetRenderDrawColor(g_app.GetRenderer(), 0, 0, 0, 0);
                SDL_RenderClear(g_app.GetRenderer());
                SDL_SetRenderDrawColor(g_app.GetRenderer(), shape.m_color.r, shape.m_color.g, shape.m_color.b,
                                       shape.m_color.a);

                switch (shape.m_type) {
                case Shape::ShapeType::Box: {
                    const SDL_FRect rect = SDL_FRect({0, 0, texture.m_size.x, texture.m_size.y});
                    if (shape.m_filled) {
                        SDL_RenderFillRect(g_app.GetRenderer(), &rect);
                    }
                    else {
                        SDL_RenderRect(g_app.GetRenderer(), &rect);
                    }
                } break;
                }

                shape.MarkClean();
            }
        }
    }
} // namespace AE::Systems