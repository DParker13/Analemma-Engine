/**
 * @file module_manager.hpp
 * @author Daniel Parker (DParker13)
 * @brief Loads and unloads native shared libraries and game modules at runtime.
 * @version 0.1
 * @date 2026-10-30
 *
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include <SDL3/SDL_loadso.h>

#include <AnalemmaEngine/application/managers/ecs_manager.hpp>
#include <AnalemmaEngine/core/scene.hpp>
#include <AnalemmaEngine/core/script_base.hpp>

namespace AE::Application::Managers {
    class ModuleManager;

    /// @brief Entry point signature every game module must export as `RegisterGameModule`.
    using RegisterGameModuleFn = bool (*)(ModuleManager &);

    /// @brief Optional entry point signature a game module may export as `UnregisterGameModule`.
    using UnregisterGameModuleFn = void (*)();

    /// @brief Manages runtime-loaded libraries and game-module registrations.
    class ModuleManager {
    public:
        using ScriptFactory = std::function<std::unique_ptr<Core::ScriptBase>()>;

        ModuleManager() = default;
        ~ModuleManager();

        ModuleManager(const ModuleManager &) = delete;
        ModuleManager &operator=(const ModuleManager &) = delete;

        // Shared library management

        /// @brief Load a shared library and associate it with an ID.
        /// @param id Unique ID used to retrieve and unload the library.
        /// @param path Path to the shared library.
        /// @return True if the library was loaded successfully.
        bool LoadLibrary(const std::string &id, const std::filesystem::path &path);

        /// @brief Unload a library by ID.
        /// @param id ID supplied when the library was loaded.
        void UnloadLibrary(const std::string &id);

        /// @brief Whether a library with the given ID is loaded.
        bool IsLibraryLoaded(const std::string &id) const;

        /// @brief Retrieve a symbol from a loaded library.
        /// @param id ID supplied when the library was loaded.
        /// @param name Exported symbol name.
        /// @return The symbol address, or nullptr if unavailable.
        void *GetLibrarySymbol(const std::string &id, const char *name) const;

        /// @brief Resolve a library path, trying platform-specific prefixes/extensions.
        /// @param path Path to the library.
        /// @return The resolved path, or an empty path if no candidate exists.
        static std::filesystem::path ResolveLibraryPath(const std::filesystem::path &path);

        // Game module lifecycle

        /// @brief Load a game module and call its RegisterGameModule entry point.
        /// @param path Path to the game module library.
        /// @return True if the module was loaded and registered successfully.
        bool LoadGameModule(const std::filesystem::path &path);

        /// @brief Unload the game module, destroying module-owned objects first.
        void UnloadGameModule();

        // Script registry

        /// @brief Register a script type under a name.
        /// @tparam T Script type inheriting from AE::Core::ScriptBase.
        /// @param name Name used to identify the script type.
        template <typename T>
        void RegisterScript(const std::string &name) {
            static_assert(std::is_base_of_v<Core::ScriptBase, T>, "T must inherit from AE::Core::ScriptBase");
            RegisterScriptFactory(name, []() -> std::unique_ptr<Core::ScriptBase> { return std::make_unique<T>(); });
        }

        /// @brief Register a script factory provided by a loaded game module.
        /// @param name Name used to identify the script type.
        /// @param factory Function that creates a new script instance.
        void RegisterScriptFactory(const std::string &name, ScriptFactory factory) {
            m_script_factories[name] = std::move(factory);
        }

        /// @brief Check if a script with the given name has been registered.
        /// @param name Registered script name.
        /// @return True if the script is registered, false otherwise.
        bool HasScript(const std::string &name) const;

        /// @brief Create a new instance of a registered script.
        /// @param name Registered script name.
        /// @return New script instance, or nullptr if the name is not registered.
        std::unique_ptr<Core::ScriptBase> CreateScript(const std::string &name) const;

        /// @brief Register a game-module system during module registration.
        /// @return False if registration is not allowed or its name is already in use.
        template <typename T>
        bool RegisterSystem() {
            static_assert(std::is_base_of_v<Core::SystemBase, T>, "T must inherit from AE::Core::SystemBase");
            if (!m_registering_game_module) {
                LogSystemRegistrationError("Game systems may only be registered during module registration.");
                return false;
            }
            auto &ecs = GetECS();
            if (ecs.IsSystemRegistered<T>()) {
                LogSystemRegistrationError("Game system name already registered: " + std::string(T::StaticGetName()));
                return false;
            }
            auto &system = ecs.RegisterSystem<T>();
            m_module_systems.push_back(&system);
            return true;
        }

        // Game module unload callbacks

        /// @brief Add a callback invoked before the module is unloaded.
        /// @param callback Function to invoke before unloading.
        /// @return Callback id for later removal.
        size_t AddPreUnloadCallback(std::function<void()> callback);

        /// @brief Remove a previously added pre-unload callback.
        /// @param id Callback id returned by AddPreUnloadCallback.
        void RemovePreUnloadCallback(size_t id);

    private:
        struct LoadedLibrary {
            SDL_SharedObject *handle = nullptr;
            std::filesystem::path path;
        };

        std::unordered_map<std::string, LoadedLibrary> m_libraries;
        std::unordered_map<std::string, ScriptFactory> m_script_factories;
        std::vector<std::string> m_module_scene_names;
        std::vector<Core::SystemBase *> m_module_systems;
        bool m_registering_game_module = false;
        std::unordered_map<size_t, std::function<void()>> m_pre_unload_callbacks;
        size_t m_next_callback_id = 0;

        bool LoadLibraryInternal(const std::string &id, const std::filesystem::path &path);
        void UnloadLibraryInternal(const std::string &id);
        ECSManager &GetECS();
        void LogSystemRegistrationError(const std::string &message);
    };
} // namespace AE::Application::Managers
