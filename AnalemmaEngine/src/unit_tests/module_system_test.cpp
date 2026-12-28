#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/components/miscellaneous/name.hpp>
#include <AnalemmaEngine/factories/component_factory.hpp>
#include <catch2/catch_all.hpp>

#include <algorithm>
#include <optional>

namespace {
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

    bool HasModuleSystem(AE::Application::Managers::ECSManager &ecs) {
        const auto systems = ecs.GetAllSystems();
        return std::any_of(systems.begin(), systems.end(),
                           [](const auto *system) { return system->GetName() == "ModuleTestSystem"; });
    }
} // namespace

TEST_CASE("Game module systems match entities and unload safely") {
    HintRestore video_hint(SDL_HINT_VIDEO_DRIVER);
    HintRestore audio_hint(SDL_HINT_AUDIO_DRIVER);
    REQUIRE(SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy"));
    REQUIRE(SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy"));
    AE::Application::Application app(std::make_unique<AE::Factories::ComponentFactory>());
    auto &ecs = app.GetECSManager();
    auto &modules = app.GetModuleManager();
    const auto entity = ecs.CreateEntity();
    auto &name = ecs.GetComponent<AE::Components::Name>(entity);
    const auto other = ecs.CreateEntity();
    ecs.RemoveComponent<AE::Components::Name>(other);

    SECTION("Registration, update, unload, and reload") {
        REQUIRE(modules.LoadGameModule(AE_TEST_SYSTEM_MODULE));
        REQUIRE(HasModuleSystem(ecs));
        REQUIRE(modules.HasScript("ModuleTestScript"));
        REQUIRE(name.m_name == "added");
        const auto systems = ecs.GetAllSystems();
        const auto system = std::find_if(systems.begin(), systems.end(),
                                         [](const auto *item) { return item->GetName() == "ModuleTestSystem"; });
        REQUIRE(system != systems.end());
        REQUIRE_FALSE((*system)->m_entities.contains(other));
        ecs.AddComponent<AE::Components::Name>(other);
        REQUIRE((*system)->m_entities.contains(other));
        ecs.IterateSystems(AE::Core::GameLoopState::OnUpdate);
        REQUIRE(name.m_name == "updated");
        modules.UnloadGameModule();
        REQUIRE_FALSE(HasModuleSystem(ecs));
        REQUIRE_FALSE(modules.HasScript("ModuleTestScript"));
        REQUIRE(name.m_name == "destroyed");
        REQUIRE(modules.LoadGameModule(AE_TEST_SYSTEM_MODULE));
        REQUIRE(name.m_name == "added");
        modules.UnloadGameModule();
    }

    SECTION("Duplicate registration rolls back the first system") {
        REQUIRE_FALSE(modules.LoadGameModule(AE_TEST_DUPLICATE_SYSTEM_MODULE));
        REQUIRE_FALSE(HasModuleSystem(ecs));
        REQUIRE(name.m_name == "destroyed");
        REQUIRE_FALSE(modules.IsLibraryLoaded("game"));
        REQUIRE_FALSE(modules.HasScript("ModuleTestScript"));
    }

    SECTION("Missing component rolls back the first system") {
        REQUIRE_FALSE(modules.LoadGameModule(AE_TEST_MISSING_COMPONENT_MODULE));
        REQUIRE_FALSE(HasModuleSystem(ecs));
        REQUIRE(name.m_name == "destroyed");
        REQUIRE_FALSE(modules.IsLibraryLoaded("game"));
        REQUIRE_FALSE(modules.HasScript("ModuleTestScript"));
    }
}
