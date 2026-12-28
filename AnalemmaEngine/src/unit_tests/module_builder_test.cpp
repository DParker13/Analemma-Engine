#include "../editor/managers/module_builder.hpp"

#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/factories/component_factory.hpp>
#include <catch2/catch_all.hpp>

#include <algorithm>
#include <fstream>
#include <optional>
#include <random>
#include <stdexcept>

namespace {
    class TemporaryProject {
    public:
        TemporaryProject() {
            std::random_device random;
            for (int attempt = 0; attempt < 100; ++attempt) {
                auto candidate = std::filesystem::temp_directory_path() /
                                 ("ae-module-builder-test-" + std::to_string(random()));
                if (std::filesystem::create_directory(candidate)) {
                    path = std::move(candidate);
                    return;
                }
            }
            throw std::runtime_error("Could not create a unique temporary project directory.");
        }

        ~TemporaryProject() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }

        void Write(const std::filesystem::path &relative_path, const std::string &contents) const {
            const auto file_path = path / relative_path;
            std::filesystem::create_directories(file_path.parent_path());
            std::ofstream file(file_path);
            file << contents;
            if (!file) {
                throw std::runtime_error("Failed to write test source: " + file_path.string());
            }
        }

        std::filesystem::path path;
    };

#ifdef AE_TEST_SYSTEM_MODULE
    struct HintRestore {
        const char *name;
        std::optional<std::string> value;
        explicit HintRestore(const char *hint) : name(hint) {
            if (const char *previous = SDL_GetHint(hint)) {
                value = previous;
            }
        }
        ~HintRestore() {
            if (value) {
                SDL_SetHint(name, value->c_str());
            }
            else {
                SDL_ResetHint(name);
            }
        }
    };
#endif
} // namespace

TEST_CASE("ModuleBuilder discovers scripts and systems recursively") {
    TemporaryProject project;
    using AE::Editor::Managers::ModuleBuilder;

    REQUIRE(ModuleBuilder::DiscoverSources(project.path).empty());
    project.Write("scripts/example.cpp", "");
    project.Write("systems/nested/movement.cpp", "");
    project.Write("systems/nested/movement.hpp", "");
    project.Write("systems/notes.txt", "");
    const auto sources = ModuleBuilder::DiscoverSources(project.path);
    REQUIRE(sources.size() == 3);
    REQUIRE(std::find(sources.begin(), sources.end(), project.path / "scripts/example.cpp") != sources.end());
    REQUIRE(std::find(sources.begin(), sources.end(), project.path / "systems/nested/movement.cpp") != sources.end());
    REQUIRE(std::find(sources.begin(), sources.end(), project.path / "systems/nested/movement.hpp") != sources.end());
}

TEST_CASE("ModuleBuilder reports invalid system source directories") {
    TemporaryProject project;
    project.Write("systems", "not a directory");
    REQUIRE_THROWS_AS(AE::Editor::Managers::ModuleBuilder::DiscoverSources(project.path),
                      std::filesystem::filesystem_error);
}

#ifdef AE_TEST_SYSTEM_MODULE
TEST_CASE("ModuleBuilder builds systems-only and mixed projects") {
    HintRestore video_hint(SDL_HINT_VIDEO_DRIVER);
    HintRestore audio_hint(SDL_HINT_AUDIO_DRIVER);
    REQUIRE(SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy"));
    REQUIRE(SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy"));
    AE::Application::Application app(std::make_unique<AE::Factories::ComponentFactory>());

    TemporaryProject directory;
    directory.Write("systems/nested/game_system.cpp", R"(
#include <AnalemmaEngine/application/game_module.hpp>
class BuilderSystem : public AE::Core::GameSystemBase<> {
public:
    DEFINE_NAME("BuilderSystem");
};
AE_REGISTER_SYSTEM(BuilderSystem)
)");
    AE::Core::Project project;
    project.SetDirectory(directory.path);
    project.SetName("Builder Test");
    auto &modules = app.GetModuleManager();
    const auto module_path = directory.path / "bin/game_module";

    REQUIRE(AE::Editor::Managers::ModuleBuilder::BuildModule(project));
    REQUIRE(modules.LoadGameModule(module_path));
    auto systems = app.GetECSManager().GetAllSystems();
    REQUIRE(std::any_of(systems.begin(), systems.end(),
                        [](const auto *system) { return system->GetName() == "BuilderSystem"; }));
    modules.UnloadGameModule();

    directory.Write("scripts/game_script.cpp", R"(
#include <AnalemmaEngine/application/game_module.hpp>
class BuilderScript : public AE::Core::ScriptBase {};
AE_REGISTER_SCRIPT_AS(BuilderScript, "BuilderScript")
)");
    REQUIRE(AE::Editor::Managers::ModuleBuilder::BuildModule(project));
    REQUIRE(modules.LoadGameModule(module_path));
    REQUIRE(modules.HasScript("BuilderScript"));
    systems = app.GetECSManager().GetAllSystems();
    REQUIRE(std::any_of(systems.begin(), systems.end(),
                        [](const auto *system) { return system->GetName() == "BuilderSystem"; }));
    modules.UnloadGameModule();
}
#endif
