#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/application/game_module.hpp>
#include <AnalemmaEngine/components/miscellaneous/name.hpp>

class ModuleTestSystem : public AE::Core::GameSystemBase<AE::Components::Name> {
public:
    DEFINE_NAME("ModuleTestSystem");

    ~ModuleTestSystem() override {
        for (auto &entity : m_entities) {
            g_ecs.GetComponent<AE::Components::Name>(entity).m_name = "destroyed";
        }
    }

    void OnEntityAdded(AE::Core::EntityID entity) override {
        g_ecs.GetComponent<AE::Components::Name>(entity).m_name = "added";
    }

    void OnUpdate() override {
        for (auto &entity : m_entities) {
            g_ecs.GetComponent<AE::Components::Name>(entity).m_name = "updated";
        }
    }
};

AE_REGISTER_SYSTEM(ModuleTestSystem)

class ModuleTestScript : public AE::Core::ScriptBase {};
AE_REGISTER_SCRIPT_AS(ModuleTestScript, "ModuleTestScript")

#ifdef AE_TEST_DUPLICATE_SYSTEM
AE_REGISTER_SYSTEM(ModuleTestSystem)
#endif

#ifdef AE_TEST_MISSING_COMPONENT
struct MissingComponent {
    static std::string_view StaticGetName() { return "MissingComponent"; }
};

class MissingComponentSystem : public AE::Core::GameSystemBase<MissingComponent> {
public:
    DEFINE_NAME("MissingComponentSystem");
};
AE_REGISTER_SYSTEM(MissingComponentSystem)
#endif
