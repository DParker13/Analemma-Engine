/**
 * @file project_manager.hpp
 * @author Daniel Parker (DParker13)
 * @brief Manages project creation, loading, and saving.
 * @version 0.1
 * @date 2026-04-12
 *
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <AnalemmaEngine/core/project.hpp>

#include <filesystem>
#include <vector>

namespace AE::Editor::Managers {
    class ProjectManager {
    public:
        Core::Project m_project;

        ProjectManager() = default;
        ~ProjectManager() = default;

        void CreateNewProject(const Core::Project &project);
        void OpenProject();
        void LoadProject(const std::filesystem::path &path);
        void SaveProject();
        bool BuildModule();

        std::filesystem::path GetProjectDirectory() const { return m_project.GetDirectory(); }
        std::filesystem::path GetProjectFile() const { return m_project.GetDirectory() / m_project.GetFileName(); }
        std::filesystem::path GetProjectScripts() const { return m_project.GetDirectory() / "scripts"; }
        std::filesystem::path GetProjectSystems() const { return m_project.GetDirectory() / "systems"; }
        std::filesystem::path GetProjectAssets() const { return m_project.GetDirectory() / "assets"; }
        std::filesystem::path GetProjectScenes() const { return m_project.GetDirectory() / "scenes"; }

    private:
        void LoadProject();
        void SetupProjectDirectories();
    };
} // namespace AE::Editor::Managers