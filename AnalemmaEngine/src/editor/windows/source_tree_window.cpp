/**
 * @file source_tree_window.cpp
 * @author Daniel Parker (DParker13)
 * @brief Implementation of the window for viewing discovered script sources.
 * @version 0.1
 * @date 2026-12-02
 *
 * @copyright Copyright (c) 2026
 */

#include "source_tree_window.hpp"
#include "../managers/project_manager.hpp"

#include <AnalemmaEngine/utilities/tree/tree.hpp>
#include <algorithm>
#include <filesystem>
#include <imgui.h>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace AE::Editor {
    namespace {
        struct SourceEntry {
            std::string name;
            std::filesystem::path path;
            bool is_file = false;

            bool operator==(const SourceEntry &) const = default;
        };

        using SourceTree = AE::Utilities::Tree<SourceEntry>;
        using SourceNode = AE::Utilities::Node<SourceEntry>;

        /// @brief Inserts a source file into the tree, creating any missing directory nodes.
        /// @param tree The source tree to update
        /// @param project_directory The root directory of the project
        /// @param source_file The path of the source file to insert
        void InsertSource(SourceTree &tree, const std::filesystem::path &project_directory,
                          const std::filesystem::path &source_file) {
            const auto absolute_file =
                (source_file.is_absolute() ? source_file : project_directory / source_file).lexically_normal();
            auto relative_file = absolute_file.lexically_relative(project_directory.lexically_normal());
            if (relative_file.empty()) {
                relative_file = absolute_file;
            }

            auto *parent = &tree.GetRoot();
            auto absolute_path = project_directory.lexically_normal();
            for (auto component = relative_file.begin(); component != relative_file.end(); ++component) {
                const bool is_file = std::next(component) == relative_file.end();
                const auto name = component->string();
                absolute_path /= *component;

                SourceEntry entry{name, is_file ? source_file : absolute_path, is_file};
                auto &children = parent->GetChildren();
                auto child = std::find_if(children.begin(), children.end(), [&](const SourceNode &candidate) {
                    return candidate.GetItem().name == entry.name && candidate.GetItem().is_file == is_file;
                });

                if (child == children.end()) {
                    parent = &parent->AddChild(std::move(entry));
                }
                else {
                    parent = &*child;
                }
            }
        }

        /// @brief Renders a source tree node and its descendants.
        /// @param node The node whose children are rendered
        void RenderNode(const SourceNode &node) {
            std::vector<const SourceNode *> children;
            children.reserve(node.GetChildren().size());
            for (const auto &child : node.GetChildren()) {
                children.push_back(&child);
            }
            std::sort(children.begin(), children.end(), [](const SourceNode *left, const SourceNode *right) {
                const auto &left_entry = left->GetItem();
                const auto &right_entry = right->GetItem();
                if (left_entry.is_file != right_entry.is_file) {
                    return !left_entry.is_file;
                }
                return left_entry.name < right_entry.name;
            });

            for (const SourceNode *child : children) {
                const auto &entry = child->GetItem();
                ImGui::PushID(entry.path.string().c_str());
                if (!entry.is_file) {
                    const bool open = ImGui::TreeNodeEx(entry.name.c_str(),
                                                        ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed);
                    if (open) {
                        RenderNode(*child);
                        ImGui::TreePop();
                    }
                }
                else {
                    ImGui::TreeNodeEx(entry.name.c_str(),
                                      ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen);
                    if (ImGui::IsItemHovered()) {
                        ImGui::SetTooltip("%s", entry.path.string().c_str());
                    }
                }
                ImGui::PopID();
            }
        }
    } // namespace

    void SourceTreeWindow::RenderWindow() {
        if (ImGui::Begin(m_name.c_str(), &m_open)) {
            auto &project = m_project_manager.m_project;
            const auto scripts_directory = m_project_manager.GetProjectScripts();

            if (!std::filesystem::exists(scripts_directory)) {
                ImGui::TextUnformatted("No script sources found. Open or create a project to add scripts.");
            }
            else if (!std::filesystem::is_directory(scripts_directory)) {
                ImGui::TextUnformatted("Script sources path is not a directory.");
            }
            else {
                const auto project_directory = std::filesystem::absolute(project.GetDirectory()).lexically_normal();
                const auto root_name = project_directory.filename().string();
                SourceTree tree(SourceEntry{root_name.empty() ? "Project" : root_name, project_directory, false});
                for (const auto &file : std::filesystem::directory_iterator(scripts_directory)) {
                    InsertSource(tree, project_directory, file);
                }

                if (std::filesystem::is_empty(scripts_directory)) {
                    ImGui::TextUnformatted("No script sources found. Add files to scripts/ and build the module.");
                }
                RenderNode(tree.GetRoot());
            }
        }
        ImGui::End();
    }
} // namespace AE::Editor