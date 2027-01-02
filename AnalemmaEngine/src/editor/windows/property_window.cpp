/**
 * @file property_window.cpp
 * @author Daniel Parker (DParker13)
 * @brief Implementation of the property window for editing entity properties.
 * Displays and manages component properties with collapsible sections.
 * @version 0.1
 * @date 2025-10-30
 *
 * @copyright Copyright (c) 2025
 */

#include "property_window.hpp"

#include <AnalemmaEngine/components/all_components.hpp>

namespace AE::Editor {
    namespace {
        template <typename T>
        void ComponentMenuItem(Core::EntityID entity) {
            if (ImGui::MenuItem(T::StaticGetName().data(), nullptr, false, !g_ecs.HasComponent<T>(entity))) {
                g_ecs.AddComponent<T>(entity);
            }
        }
    } // namespace

    /// @brief Render the property window, displaying component and custom properties for the selected entity.
    /// @details If an entity is selected, its components are rendered using the appropriate component renderers.
    ///          Custom properties set via SetProperties are also rendered with collapsible headers.
    void PropertyWindow::RenderWindow() {
        if (ImGui::Begin(m_name.c_str(), &m_open)) {
            int id = 0;
            std::vector<std::string> removed_components;
            if (m_selected_entity) {
                if (auto *name = g_ecs.TryGetComponent<Components::Name>(*m_selected_entity)) {
                    if (const auto *renderer = m_component_renderers.Find(*name)) {
                        (*renderer)(*name, id);
                        ImGui::Spacing();
                    }
                }

                // Render all components for the selected entity
                for (auto *component : g_ecs.GetAllComponents(*m_selected_entity)) {
                    if (auto *renderer = m_component_renderers.Find(*component)) {
                        const auto component_name = component->GetName();

                        if (component_name == "Name") {
                            continue;
                        }
                        else if (ImGui::CollapsingHeader(component->GetName().data(), ImGuiTreeNodeFlags_DefaultOpen)) {
                            (*renderer)(*component, id);

                            ImGui::Separator();

                            ImGui::PushID(component_name.data(), component_name.data() + component_name.size());
                            if (ImGui::Button("Remove Component")) {
                                removed_components.emplace_back(component_name);
                            }
                            ImGui::PopID();
                        }
                    }
                }

                // Remove all components that were marked for removal
                for (const auto &component_name : removed_components) {
                    g_ecs.RemoveComponent(*m_selected_entity, component_name);
                }

                ImGui::Separator();

                if (ImGui::Button("Add Component")) {
                    ImGui::OpenPopup("AddComponentPopup");
                }
                if (ImGui::BeginPopup("AddComponentPopup")) {
                    ComponentMenuItem<Components::AudioSource>(*m_selected_entity);
                    ComponentMenuItem<Components::Camera>(*m_selected_entity);
                    ComponentMenuItem<Components::Checkbox>(*m_selected_entity);
                    ComponentMenuItem<Components::Collider2D>(*m_selected_entity);
                    ComponentMenuItem<Components::Controller>(*m_selected_entity);
                    ComponentMenuItem<Components::Interactive>(*m_selected_entity);
                    ComponentMenuItem<Components::Name>(*m_selected_entity);
                    ComponentMenuItem<Components::RigidBody>(*m_selected_entity);
                    ComponentMenuItem<Components::Script>(*m_selected_entity);
                    ComponentMenuItem<Components::Shape>(*m_selected_entity);
                    ComponentMenuItem<Components::Slider>(*m_selected_entity);
                    ComponentMenuItem<Components::Sprite>(*m_selected_entity);
                    ComponentMenuItem<Components::Text>(*m_selected_entity);
                    ComponentMenuItem<Components::Texture>(*m_selected_entity);
                    ComponentMenuItem<Components::Transform2D>(*m_selected_entity);
                    ComponentMenuItem<Components::UIRect>(*m_selected_entity);
                    ImGui::EndPopup();
                }
            }

            // Render all custom properties for the selected entity
            for (auto &property : m_properties) {
                if (ImGui::CollapsingHeader(property.first.data(), ImGuiTreeNodeFlags_DefaultOpen)) {
                    property.second->RenderProperties(id);
                }
            }
        }
        ImGui::End();
    }
} // namespace AE::Editor