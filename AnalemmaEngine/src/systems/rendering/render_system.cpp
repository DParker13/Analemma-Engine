#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/systems/rendering/render_system.hpp>

namespace AE::Systems {
    void RenderSystem::OnEntityAdded(Core::EntityID entity) {
        auto &texture = g_ecs.GetComponent<Components::Texture>(entity);

        // Create a texture for the newly added entity if it doesn't already have one.
        if (texture.m_texture == nullptr) {
            CreateTexture(texture);
        }
    }

    void RenderSystem::OnWindowResize(SDL_Event &event) {
        for (auto &entity : m_entities) {
            auto &texture = g_ecs.GetComponent<Components::Texture>(entity);

            // Recreate the texture for the entity if it already exists.
            if (texture.m_texture != nullptr) {
                SDL_DestroyTexture(texture.m_texture);
                texture.m_texture = nullptr;
                CreateTexture(texture);
            }
        }
    }

    void RenderSystem::Render() {
        using namespace Components;
        using Application::Managers::ApplicationState;

        auto &render_manager = g_app.GetRenderManager();
        if (g_app.GetStateManager().IsState(ApplicationState::Playing)) {
            // Render all entities for each active camera.
            for (Core::EntityID camera_entity : g_app.GetCameraManager().GetAllActiveCameras()) {
                auto &camera = g_ecs.GetComponent<Camera>(camera_entity);
                auto &camera_transform = g_ecs.GetComponent<Transform2D>(camera_entity);
                for (Core::EntityID entity : m_entities) {
                    render_manager.RenderTextureToLayer(camera, camera_transform,
                                                        g_ecs.GetComponent<Transform2D>(entity),
                                                        g_ecs.GetComponent<Texture>(entity));
                }
            }
        }
        else {
            // Render all entities using the editor camera.
            auto &editor = g_app.GetEditorGUI();
            for (Core::EntityID entity : m_entities) {
                render_manager.RenderTextureToLayer(editor.GetEditorCamera(), editor.GetEditorCameraTransform(),
                                                    g_ecs.GetComponent<Transform2D>(entity),
                                                    g_ecs.GetComponent<Texture>(entity));
            }
        }

        render_manager.RenderAllLayers();
    }

    void RenderSystem::CreateTexture(Components::Texture &texture) {
        if (texture.m_texture != nullptr) {
            LOG(Core::LoggingType::Warning, "Previous texture pointer not null before creating a new texture!");
        }

        texture.m_texture = SDL_CreateTexture(g_app.GetRenderer(), SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                              static_cast<int>(texture.m_size.x), static_cast<int>(texture.m_size.y));
        SDL_SetTextureBlendMode(texture.m_texture, SDL_BLENDMODE_BLEND);
    }
} // namespace AE::Systems
