/**
 * @file module_builder.hpp
 * @author Daniel Parker (DParker13)
 * @brief Builds a project's game module from its source directories.
 * @version 0.1
 * @date 2026-10-31
 *
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <AnalemmaEngine/core/project.hpp>

#include <filesystem>
#include <vector>

namespace AE::Editor::Managers {
    /**
     * @brief Compiles a project's game module at runtime.
     *
     * Discovers sources under "<project>/scripts" and "<project>/systems" and generates a CMake project under
     * "<project>/.ae/module_build" using the module SDK produced by the engine build.
     */
    class ModuleBuilder {
    public:
        /**
         * @brief Discover module sources and build the project's game module.
         * @param project Project whose source directories contain module sources.
         * @return true if there are no sources or the module was built successfully.
         */
        static bool BuildModule(const Core::Project &project);

        /// @brief Discover C/C++ sources and headers recursively under scripts/ and systems/.
        static std::vector<std::filesystem::path> DiscoverSources(const std::filesystem::path &project_directory);
    };
} // namespace AE::Editor::Managers
