/**
 * @file module_manager.cpp
 * @author Daniel Parker (DParker13)
 * @brief Loads and unloads native game modules (shared libraries) at runtime.
 * @version 0.1
 * @date 2026-10-30
 *
 * @copyright Copyright (c) 2026
 */

#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/application/managers/module_manager.hpp>

#include <utility>

namespace AE::Application::Managers {
    using Core::LoggingType;

    namespace {
        constexpr const char *GAME_LIBRARY_ID = "game";

        // Platform-specific module prefix and extension
#ifdef _WIN32
        constexpr const char *MODULE_PREFIX = "";
        constexpr const char *MODULE_EXTENSION = ".dll";
#elif defined(__APPLE__)
        constexpr const char *MODULE_PREFIX = "lib";
        constexpr const char *MODULE_EXTENSION = ".dylib";
#else
        constexpr const char *MODULE_PREFIX = "lib";
        constexpr const char *MODULE_EXTENSION = ".so";
#endif

        /// @brief Opens a dynamic library at the specified path.
        /// @param path The path to the dynamic library.
        /// @return A handle to the opened library, or nullptr if opening failed.
        SDL_SharedObject *OpenLibrary(const std::filesystem::path &path) {
            return SDL_LoadObject(path.string().c_str());
        }

        /// @brief Closes a previously opened dynamic library.
        /// @param handle The handle to the dynamic library to close.
        void CloseLibrary(SDL_SharedObject *handle) { SDL_UnloadObject(handle); }

        /// @brief Retrieves the last error message from the dynamic library system.
        /// @return A string describing the last error.
        std::string GetLibraryError() {
            const char *error = SDL_GetError();
            return error && error[0] ? std::string(error) : std::string("Unknown error");
        }
    } // namespace

    ModuleManager::~ModuleManager() {
        UnloadGameModule();
        while (!m_libraries.empty()) {
            UnloadLibrary(m_libraries.begin()->first);
        }
    }

    /// @brief Resolves the full path to a library, considering platform-specific prefixes and extensions.
    /// @param path The initial path to the library.
    /// @return The resolved path if the library exists, or an empty path if it cannot be found.
    std::filesystem::path ModuleManager::ResolveLibraryPath(const std::filesystem::path &path) {
        // Check if the given path exists and is a regular file. If so, return it as-is.
        if (std::filesystem::exists(path) && std::filesystem::is_regular_file(path)) {
            return path;
        }

        // Try appending the platform extension ("bin/module" -> "bin/module.so")
        std::filesystem::path with_extension = path;
        with_extension += MODULE_EXTENSION;
        if (std::filesystem::exists(with_extension)) {
            return with_extension;
        }

        // Try the platform prefix and extension ("bin/module" -> "bin/libmodule.so")
        std::filesystem::path with_prefix =
            path.parent_path() / (MODULE_PREFIX + path.filename().string() + MODULE_EXTENSION);
        if (std::filesystem::exists(with_prefix)) {
            return with_prefix;
        }

        return {};
    }

    /// @brief Loads a shared library and associates it with an ID.
    /// @param id Unique ID used to retrieve and unload the library.
    /// @param path Path to the shared library.
    /// @return True if the library was loaded successfully.
    bool ModuleManager::LoadLibrary(const std::string &id, const std::filesystem::path &path) {
        if (id == GAME_LIBRARY_ID) {
            LOG(LoggingType::Error, "Load game libraries through LoadGameModule.");
            return false;
        }

        return LoadLibraryInternal(id, path);
    }

    bool ModuleManager::LoadLibraryInternal(const std::string &id, const std::filesystem::path &path) {
        if (id.empty()) {
            LOG(LoggingType::Error, "Cannot load a shared library with an empty ID.");
            return false;
        }
        if (m_libraries.contains(id)) {
            LOG(LoggingType::Error, "A shared library is already loaded with ID: " + id);
            return false;
        }

        const std::filesystem::path resolved_path = ResolveLibraryPath(path);
        if (resolved_path.empty()) {
            LOG(LoggingType::Error, "Shared library not found: " + path.string());
            return false;
        }

        LOG(LoggingType::Info, "Loading shared library: " + resolved_path.string());
        SDL_ClearError();
        SDL_SharedObject *handle = OpenLibrary(resolved_path);
        if (!handle) {
            LOG(LoggingType::Error, "Failed to load shared library: " + GetLibraryError());
            return false;
        }

        m_libraries.emplace(id, LoadedLibrary{handle, resolved_path});
        LOG(LoggingType::Info, "Shared library loaded: " + resolved_path.string());
        return true;
    }

    /// @brief Unloads a shared library associated with an ID.
    /// @param id ID supplied when the library was loaded.
    void ModuleManager::UnloadLibrary(const std::string &id) {
        if (id == GAME_LIBRARY_ID) {
            UnloadGameModule();
            return;
        }

        UnloadLibraryInternal(id);
    }

    void ModuleManager::UnloadLibraryInternal(const std::string &id) {
        const auto library = m_libraries.find(id);
        if (library == m_libraries.end()) {
            return;
        }

        LOG(LoggingType::Info, "Unloading shared library: " + library->second.path.string());
        CloseLibrary(library->second.handle);
        m_libraries.erase(library);
    }

    /// @brief Checks whether a library with the given ID is loaded.
    /// @param id ID supplied when the library was loaded.
    /// @return True if the library is loaded.
    bool ModuleManager::IsLibraryLoaded(const std::string &id) const { return m_libraries.contains(id); }

    /// @brief Retrieves a symbol from a loaded library.
    /// @param id ID supplied when the library was loaded.
    /// @param name The name of the symbol to retrieve.
    /// @return A pointer to the symbol, or nullptr if the symbol cannot be found.
    void *ModuleManager::GetLibrarySymbol(const std::string &id, const char *name) const {
        const auto library = m_libraries.find(id);
        if (library == m_libraries.end()) {
            return nullptr;
        }

        return reinterpret_cast<void *>(SDL_LoadFunction(library->second.handle, name));
    }

    /// @brief Loads a game module from the specified path.
    /// @param path The path to the game module to load.
    /// @return True if the module was successfully loaded, false otherwise.
    bool ModuleManager::LoadGameModule(const std::filesystem::path &path) {
        UnloadGameModule();

        if (!LoadLibraryInternal(GAME_LIBRARY_ID, path)) {
            return false;
        }

        const auto module_path = m_libraries.at(GAME_LIBRARY_ID).path;
        auto register_fn =
            reinterpret_cast<RegisterGameModuleFn>(GetLibrarySymbol(GAME_LIBRARY_ID, "RegisterGameModule"));
        if (!register_fn) {
            LOG(LoggingType::Error, "Game module does not export RegisterGameModule: " + module_path.string());
            UnloadLibraryInternal(GAME_LIBRARY_ID);
            return false;
        }

        bool registered = false;
        m_registering_game_module = true;
        try {
            registered = register_fn(*this);
        } catch (const std::exception &error) {
            LOG(LoggingType::Error, "Game module registration error: " + std::string(error.what()));
        }
        m_registering_game_module = false;
        if (!registered) {
            LOG(LoggingType::Error, "RegisterGameModule failed for: " + module_path.string());
            UnloadGameModule();
            return false;
        }

        LOG(LoggingType::Info, "Game module registered: " + module_path.string());
        return true;
    }

    /// @brief Unloads the game module, cleaning up any resources it registered.
    void ModuleManager::UnloadGameModule() {
        if (!IsLibraryLoaded(GAME_LIBRARY_ID)) {
            return;
        }

        LOG(LoggingType::Info, "Unloading game module: " + m_libraries.at(GAME_LIBRARY_ID).path.string());

        // Destroy module-owned objects (e.g. script instances) before closing the library
        for (auto &[id, callback] : m_pre_unload_callbacks) {
            callback();
        }

        // Unregister module-provided scenes, unloading the current scene if it belongs to the module
        auto &scene_manager = g_app.GetSceneManager();
        for (const auto &scene_name : m_module_scene_names) {
            auto current_scene = scene_manager.GetCurrentScene();
            if (current_scene && current_scene->GetName() == scene_name) {
                scene_manager.UnloadScene();
            }

            scene_manager.UnregisterScene(scene_name);
        }

        m_module_scene_names.clear();
        m_script_factories.clear();

        // Allow the module to clean up anything else it registered (e.g. custom systems)
        if (auto unregister_fn =
                reinterpret_cast<UnregisterGameModuleFn>(GetLibrarySymbol(GAME_LIBRARY_ID, "UnregisterGameModule"))) {
            unregister_fn();
        }

        auto &ecs = GetECS();
        for (auto *system : m_module_systems) {
            const auto systems = ecs.GetAllSystems();
            if (std::find(systems.begin(), systems.end(), system) != systems.end()) {
                ecs.UnregisterSystem(system);
            }
        }
        m_module_systems.clear();

        g_app.GetEventManager().Clear();

        UnloadLibraryInternal(GAME_LIBRARY_ID);

        LOG(LoggingType::Info, "Game module unloaded.");
    }

    /// @brief Check if a script with the given name has been registered by the module.
    /// @param name Name of the script to check.
    /// @return true if the script is registered, false otherwise.
    bool ModuleManager::HasScript(const std::string &name) const {
        return m_script_factories.find(name) != m_script_factories.end();
    }

    ECSManager &ModuleManager::GetECS() { return g_app.GetECSManager(); }

    void ModuleManager::LogSystemRegistrationError(const std::string &message) { LOG(LoggingType::Error, message); }

    /// @brief Create a new instance of a registered script.
    /// @param name Registered script name.
    /// @return New script instance, or nullptr if the name is not registered.
    std::unique_ptr<Core::ScriptBase> ModuleManager::CreateScript(const std::string &name) const {
        auto it = m_script_factories.find(name);
        if (it == m_script_factories.end()) {
            return nullptr;
        }

        return it->second();
    }

    /// @brief Add a callback to be invoked before the module is unloaded.
    /// @param callback Function to call before unloading the module.
    /// @return Callback id for later removal.
    size_t ModuleManager::AddPreUnloadCallback(std::function<void()> callback) {
        size_t id = m_next_callback_id++;
        m_pre_unload_callbacks[id] = std::move(callback);
        return id;
    }

    /// @brief Remove a previously added pre-unload callback.
    /// @param id Callback id returned by AddPreUnloadCallback.
    void ModuleManager::RemovePreUnloadCallback(size_t id) { m_pre_unload_callbacks.erase(id); }
} // namespace AE::Application::Managers
