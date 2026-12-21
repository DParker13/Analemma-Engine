/**
 * @file project_manager.cpp
 * @author Daniel Parker (DParker13)
 * @brief Manages project creation, loading, and saving for the editor. Handles project file parsing and serialization.
 * @version 0.1
 * @date 2026-06-20
 *
 * @copyright Copyright (c) 2026
 *
 */

#include <cctype>
#include <yaml-cpp/yaml.h>

#include <AnalemmaEngine/application/application.hpp>

#include "../editor_utils.hpp"
#include "module_builder.hpp"
#include "project_manager.hpp"

namespace AE::Editor::Managers {
    using namespace Core;

    /**
     * @brief Create a new project at the specified path. This is called after the user selects a path in the new
     * project dialog.
     */
    void ProjectManager::CreateNewProject(const Project &project) {
        LOG(LoggingType::Info,
            "Creating new project at path: " + (project.GetDirectory() / project.GetFileName()).string());
        m_project = project;

        SetupProjectDirectories();
        SaveProject();

        // Update startup project path with newly created project
        g_app.GetConfig().SetStartupProjectPath(GetProjectFile());
        SaveConfig();
    }

    /// @brief Set up the standard project directory structure under the main project path. This includes creating an
    /// "scripts" and "assets" directories, with asset subdirectories for fonts, music, and sprites.
    void ProjectManager::SetupProjectDirectories() {
        LOG(LoggingType::Debug, "Setting up project directories under: " + m_project.GetDirectory().string());
        std::filesystem::create_directories(GetProjectAssets() / "fonts");
        std::filesystem::create_directories(GetProjectAssets() / "music");
        std::filesystem::create_directories(GetProjectAssets() / "sprites");
        std::filesystem::create_directories(GetProjectScripts());
    }

    /// @brief Load the current project using its stored file path.
    void ProjectManager::LoadProject() {
        if (!m_project.GetName().empty() && !m_project.GetDirectory().empty()) {
            LoadProject(GetProjectFile());
        }
        else {
            LOG(LoggingType::Error, "Failed to load project from existing instance");
        }
    }

    /// @brief Load a project from the specified file path.
    /// @param path The file path of the project to load.
    void ProjectManager::LoadProject(std::filesystem::path const &path) {
        LOG(LoggingType::Debug, "Loading project: " + path.string());
        try {
            if (g_app.GetSerializationManager().Deserialize("Serializer", path, m_project)) {
                // Unload any previously loaded game module and load the new project's module (if declared)
                auto &module_manager = g_app.GetModuleManager();
                module_manager.UnloadGameModule();
                if (!BuildModule()) {
                    LOG(LoggingType::Error, "Game module build failed for project: " + m_project.GetName());
                }
                else if (!GetProjectScripts().empty()) {
                    std::filesystem::path module_path = GetProjectDirectory() / "bin/game_module";
                    if (!module_manager.LoadGameModule(module_path)) {
                        LOG(LoggingType::Error, "Failed to load game module for project: " + m_project.GetName());
                    }
                }

                g_app.GetSceneManager().RegisterAllScenesInDirectory(GetProjectScenes());

                // Update startup project path with newly loaded project
                g_app.GetConfig().SetStartupProjectPath(path);
                SaveConfig();

                LOG(LoggingType::Info, "Successfully loaded project: " + m_project.GetName() + "(" +
                                           m_project.GetDirectory().string() + ")");
            }
            else {
                LOG(LoggingType::Error, "Failed to load project: " + path.string());
            }
        } catch (YAML::Exception &) {
            LOG(LoggingType::Error,
                "Failed to load project: " + m_project.GetName() + "(" + m_project.GetDirectory().string() + ")");
        }
    }

    /// @brief Open a project by showing a file dialog to select the project file.
    void ProjectManager::OpenProject() {
        ShowFileDialog(g_app.GetWindow(), kProjectFileFilters, static_cast<int>(std::size(kProjectFileFilters)),
                       [this](std::string_view path) { LoadProject(path); });
    }

    /// @brief Save the current project data to the project file.
    void ProjectManager::SaveProject() {
        if (g_app.GetSerializationManager().Serialize("Serializer", GetProjectFile(), m_project)) {
            LOG(LoggingType::Info, "Project saved successfully: " + m_project.GetName());
        }
        else {
            LOG(LoggingType::Error, "Failed to save project: " + m_project.GetName());
        }
    }

    bool ProjectManager::BuildModule() { return ModuleBuilder::BuildModule(m_project); }

    /// @brief Generate a valid project file name based on the given project name.
    /// @param name The name of the project.
    /// @return A string representing the project file name with a ".yaml" extension.
    std::string MakeProjectFileName(std::string_view name) {
        std::string fileName;
        fileName.reserve(name.size());

        bool lastWasUnderscore = true; // Prevent leading underscore.
        for (unsigned char ch : name) {
            if (std::isalnum(ch)) {
                fileName.push_back(static_cast<char>(std::tolower(ch)));
                lastWasUnderscore = false;
            }

            else if (std::isspace(ch) || ch == '-' || ch == '_') {
                if (lastWasUnderscore) {
                    continue;
                }

                fileName.push_back('_');
                lastWasUnderscore = true;
            }
        }

        // Remove trailing underscore if input ended with separators.
        if (!fileName.empty() && fileName.back() == '_') {
            fileName.pop_back();
        }

        if (fileName.empty()) {
            fileName = "project";
        }

        return fileName + ".yaml";
    }
} // namespace AE::Editor::Managers