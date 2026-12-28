/**
 * @file entity_window.cpp
 * @author Daniel Parker (DParker13)
 * @brief Implementation of the entity window for browsing and selecting entities.
 * Displays entities organized by their systems and allows component property editing.
 * @version 0.1
 * @date 2025-10-30
 *
 * @copyright Copyright (c) 2025
 */

#include "entity_window.hpp"

namespace AE::Editor {
    using namespace Core;

    void EntityWindow::RenderWindow() {
        if (ImGui::Begin(m_name.c_str(), &m_open)) {
            for (auto &system : g_ecs.GetAllSystems()) {
                if (system->m_entities.empty()) {
                    ImGui::TreeNodeEx(system->GetName().data(),
                                      ImGuiTreeNodeFlags_CollapsingHeader | ImGuiTreeNodeFlags_Leaf);
                }
                else {
                    ImGui::BeginGroup();
                    if (ImGui::CollapsingHeader(system->GetName().data(), ImGuiTreeNodeFlags_Framed)) {
                        ImGui::PushID(system);
                        for (auto &entity : system->m_entities) {
                            std::string entity_label = "Entity " + std::to_string(entity);
                            if (ImGui::MenuItem(entity_label.c_str())) {
                                EntitySelected(entity);
                            }
                        }
                        ImGui::PopID();
                    }
                    ImGui::EndGroup();
                }
            }

            ImGui::Separator();

            ImGui::BeginDisabled(g_app.GetSceneManager().GetCurrentScene() == nullptr);
            if (ImGui::Button("Create Entity")) {
                EntityID entity = g_ecs.CreateEntity();
                EntitySelected(entity);
            }

            ImGui::SameLine();

            if (ImGui::Button("Delete Entity")) {
                if (m_property_window) {
                    EntityID entity = m_property_window->GetSelectedEntity();
                    if (entity != -1) {
                        g_ecs.DestroyEntity(entity);
                        m_property_window->SetSelectedEntity(-1);
                    }
                }
            }
            ImGui::EndDisabled();
        }
        ImGui::End();
    }

    void EntityWindow::EntitySelected(EntityID entity) {
        if (m_property_window) {
            m_property_window->SetSelectedEntity(entity);
        }
        else {
            LOG(LoggingType::Error, "Property window was never setup.");
        }
    }
} // namespace AE::Editor