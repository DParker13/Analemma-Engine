#pragma once

#include <AnalemmaEngine/components/miscellaneous/transform_2d.hpp>
#include <AnalemmaEngine/components/rendering/texture.hpp>
#include <AnalemmaEngine/core/system.hpp>

namespace AE::Systems {
    class RenderSystem : public Core::GameSystemBase<Components::Texture, Components::Transform2D> {
    public:
        DEFINE_NAME("Render System")

        void OnEntityAdded(Core::EntityID entity) override;
        void OnWindowResize(SDL_Event &event) override;

        /// Draw after all systems have prepared their textures for this frame.
        void Render();

    private:
        void CreateTexture(Components::Texture &texture);
    };
} // namespace AE::Systems
