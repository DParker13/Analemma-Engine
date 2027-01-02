#pragma once

#include <AnalemmaEngine/components/miscellaneous/transform_2d.hpp>
#include <AnalemmaEngine/core/system.hpp>
#include <AnalemmaEngine/utilities/scene_graph.hpp>

namespace AE::Systems {
    class TransformSystem : public Core::GameSystemBase<Components::Transform2D> {
    private:
        Utilities::SceneGraph m_scene_graph;

    public:
        DEFINE_NAME("Transform System")

        void OnEntityAdded(Core::EntityID entity) override;
        void OnEntityRemoved(Core::EntityID entity) override;
        /// Called before physics and gameplay updates in both playing and editor modes.
        void UpdateTransforms();

        Utilities::SceneGraph &GetSceneGraph() { return m_scene_graph; }
        const Utilities::SceneGraph &GetSceneGraph() const { return m_scene_graph; }

    private:
        void PropagateTransforms(Components::Transform2D &transform, const Components::Transform2D *parent_transform);
    };
} // namespace AE::Systems
