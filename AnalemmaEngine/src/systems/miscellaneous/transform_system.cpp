#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/systems/miscellaneous/transform_system.hpp>

namespace AE::Systems {
    using Components::Transform2D;
    using Core::EntityID;

    void TransformSystem::OnEntityAdded(EntityID entity) {
        const auto &transform = g_ecs.GetComponent<Transform2D>(entity);
        m_scene_graph.AddEntity(entity, transform.m_parent);
    }

    void TransformSystem::OnEntityRemoved(EntityID entity) { m_scene_graph.RemoveEntity(entity); }

    void TransformSystem::UpdateTransforms() {
        if (!g_app.GetStateManager().IsState(Application::Managers::ApplicationState::Playing)) {
            PropagateTransforms(g_app.GetEditorGUI().GetEditorCameraTransform(), nullptr);
        }

        for (const auto &level : m_scene_graph.GetAllLevels()) {
            for (EntityID entity : level.second) {
                auto &transform = g_ecs.GetComponent<Transform2D>(entity);
                const Transform2D *parent_transform = nullptr;
                if (transform.m_parent != -1) {
                    parent_transform = &g_ecs.GetComponent<Transform2D>(transform.m_parent);
                }
                PropagateTransforms(transform, parent_transform);
            }
        }
    }

    void TransformSystem::PropagateTransforms(Transform2D &transform, const Transform2D *parent_transform) {
        if (transform.m_parent != -1 && parent_transform != nullptr) {
            transform.m_world_position = parent_transform->m_world_position + transform.m_local_position;
            transform.m_world_rotation = parent_transform->m_world_rotation + transform.m_local_rotation;
        }
        else {
            transform.m_world_position = transform.m_local_position;
            transform.m_world_rotation = transform.m_local_rotation;
        }
    }
} // namespace AE::Systems
