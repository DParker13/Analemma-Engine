/**
 * @file render_manager.hpp
 * @author Daniel Parker (DParker13)
 * @brief Manages render layers within the application.
 * @version 0.1
 * @date 2026-01-28
 *
 * @copyright Copyright (c) 2026
 */
#pragma once

#include <map>

#include <AnalemmaEngine/components/miscellaneous/camera.hpp>
#include <AnalemmaEngine/components/miscellaneous/transform_2d.hpp>
#include <AnalemmaEngine/components/rendering/texture.hpp>

namespace AE::Application::Managers {
    class RenderManager {
    private:
        /**
         * @brief Map of layer indices to SDL_Texture pointers for offscreen rendering.
         */
        std::map<int, SDL_Texture *> m_layers;
    public:
        /**
         * @brief Destructor. Cleans up all SDL_Texture layers.
         */
        ~RenderManager();

        /**
         * @brief Handles window resize events to update layer textures.
         * @param event The SDL window event.
         */
        void OnWindowResize(SDL_Event &event);

        /**
         * @brief Called after rendering to clear layer textures.
         */
        void OnPostRender();

        /**
         * @brief Get a copy of all current layer textures.
         * @return Map of layer indices to SDL_Texture pointers.
         */
        std::map<int, SDL_Texture *> GetAllLayers() const;

        /**
         * @brief Renders an entity's texture to its assigned layer.
         * @param camera Camera component.
         * @param camera_transform Camera transform component.
         * @param entity_transform Entity transform component.
         * @param texture Entity texture component.
         */
        void RenderTextureToLayer(const Components::Camera &camera, const Components::Transform2D &camera_transform,
                                  const Components::Transform2D &entity_transform, const Components::Texture &texture);

        /**
         * @brief Renders all layer textures to the screen in order.
         */
        void RenderAllLayers();

    private:
        /**
         * @brief Creates a texture layer for the entity's layer if it doesn't already exist.
         * @param transform Entity transform component.
         */
        void CreateLayerTextureForEntity(const Components::Transform2D &transform);

        /**
         * @brief Computes final screen position for an entity relative to a camera.
         * @param camera Camera component.
         * @param camera_transform Camera transform component.
         * @param entity_transform Entity transform component.
         * @param texture Entity texture component.
         * @return Screen-space position.
         */
        glm::vec2 CalculateFinalPosition(const Components::Camera &camera,
                                         const Components::Transform2D &camera_transform,
                                         const Components::Transform2D &entity_transform,
                                         const Components::Texture &texture);
    };
} // namespace AE::Application::Managers