#include "build_manager.hpp"
#include <AnalemmaEngine/application/application.hpp>
#include <filesystem>
#include <string>

namespace AE::Editor::Managers {

    /// @brief Initiates the build process for the current project.
    /// @note This will generate scene binaries, configure the project, build it, and copy the executable to the project
    /// bin directory.
    void BuildManager::BuildProject() {
        if (m_build_in_progress.exchange(true)) {
            LOG(Core::LoggingType::Warning, "A build is already in progress.");
            return;
        }

        if (!g_app.GetAppStateManager().IsState(Application::Managers::ApplicationState::Stopped)) {
            LOG(Core::LoggingType::Warning, "Cannot build project while the application is running.");
            m_build_in_progress = false;
            return;
        }

        CleanBuildDir();
        if (!m_project_manager->BuildModule()) {
            m_build_in_progress = false;
            return;
        }

        LOG(Core::LoggingType::Info, "Starting build process for project: " + m_project_manager->m_project.GetName());

        // Bake scene data first so the release build has the serialized assets it needs.
        if (!GenerateSceneBinaries()) {
            m_build_in_progress = false;
            return;
        };

        // Copy the engine executable to the build directory for the project.
        auto engine_file = g_app.GetApplicationDirectory() / "AnalemmaEngine";
        if (std::filesystem::exists(engine_file)) {
            std::filesystem::path project_executable = m_project_manager->m_project.GetFileName();
            project_executable.replace_extension(engine_file.extension());

            std::filesystem::copy_file(engine_file, GetBuildDir() / project_executable,
                                       std::filesystem::copy_options::overwrite_existing);
            LOG(Core::LoggingType::Info, "Executable copied to: " + (GetBuildDir() / project_executable).string());
        }
        else {
            LOG(Core::LoggingType::Warning, "Executable not found, skipping copy: " + engine_file.string());
        }

        // Copy assets
        std::filesystem::path assets_source = m_project_manager->GetProjectAssets();
        std::filesystem::path assets_destination = GetBuildDir() / "assets";
        if (std::filesystem::exists(assets_source)) {
            std::filesystem::copy(assets_source, assets_destination,
                                  std::filesystem::copy_options::recursive |
                                      std::filesystem::copy_options::overwrite_existing);
            LOG(Core::LoggingType::Info, "Assets copied to: " + assets_destination.string());
        }
        else {
            LOG(Core::LoggingType::Warning, "Assets not found, skipping copy: " + assets_source.string());
        }

        m_build_in_progress = false;
    };

    /// @brief Generates binary files of scene data. Scene order does matter! The topmost scene will be the first scene
    /// the engine loads.
    /// @return True if the binaries are successfully generated
    /// @todo Don't require scenes to be fully loaded in the engine to be exported.
    bool BuildManager::GenerateSceneBinaries() {
        LOG(Core::LoggingType::Info, "Generating binary scenes...");

        auto &scene_manager = g_app.GetSceneManager();

        // Save which scene was loaded so we can restore it afterwards.
        auto previous_scene = scene_manager.GetCurrentScene();

        // Ensure the build directory exists before generating scene binaries.
        std::filesystem::path scene_path;
        try {
            scene_path = GetBuildDir() / "scenes";
            std::filesystem::create_directories(scene_path);
        } catch (const std::filesystem::filesystem_error &error) {
            LOG(Core::LoggingType::Error, "Failed to create binary scene directory: " + std::string(error.what()));
            return false;
        }

        int i = 0;
        for (auto &[name, scene] : scene_manager.m_scenes) {
            if (!std::filesystem::exists(scene->GetFilePath())) {
                LOG(Core::LoggingType::Warning, "Scene file not found, skipping: " + scene->GetFilePath().string());
                continue;
            }

            // Load scene into ECS via the registered YAML serializer.
            scene_manager.LoadScene(scene);

            const auto output_path = scene_path / std::to_string(i);
            g_app.GetSerializationManager().Serialize("Serializer", output_path, "dat", *scene);
            g_app.GetSerializationManager().Serialize("EntitySerializer", output_path, "dat", *scene, true);

            scene_manager.UnloadScene();

            i++;

            LOG(Core::LoggingType::Info, "Generated: " + output_path.string());
        }

        // Restore the previously loaded scene.
        if (previous_scene) {
            scene_manager.LoadScene(previous_scene);
        }

        LOG(Core::LoggingType::Info, "Binary scene generation complete.");
        return true;
    }

    /// @brief Check if a build is currently in progress.
    /// @return True if a build is in progress, false otherwise.
    bool BuildManager::IsBuildInProgress() const { return m_build_in_progress.load(); }

    /// @brief Get the build directory for the project.
    /// @return The build directory path of the project.
    std::filesystem::path BuildManager::GetBuildDir() const {
        std::filesystem::path bin_path = m_project_manager->m_project.GetDirectory() / "bin";

        if (!std::filesystem::exists(bin_path))
            std::filesystem::create_directories(bin_path);

        return bin_path;
    }

    /// @brief Clean the build directory by removing all its contents.
    void BuildManager::CleanBuildDir() {
        std::filesystem::path build_dir = GetBuildDir();
        if (std::filesystem::exists(build_dir)) {
            std::filesystem::remove_all(build_dir);
        }
    }
} // namespace AE::Editor::Managers