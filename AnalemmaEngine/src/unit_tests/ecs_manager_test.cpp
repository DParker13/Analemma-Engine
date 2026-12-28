/**
 * @file ecs_manager_test.cpp
 * @author Daniel Parker (DParker13)
 * @brief Unit tests for the ECSManager class.
 * Tests the integrated ECS functionality including entities, components, and systems.
 * @version 0.1
 * @date 2025-07-06
 *
 * @copyright Copyright (c) 2025
 */

#include <catch2/catch_all.hpp>

#include "test_component.hpp"
#include "test_component_2.hpp"
#include "test_system.hpp"
#include <AnalemmaEngine/application/managers/ecs_manager.hpp>

#include <stdexcept>

using namespace AE::Core;
using namespace AE::Application::Managers;

namespace {
    struct RemovalTrackingSystem : GameSystemBase<TestComponent> {
        DEFINE_NAME("RemovalTrackingSystem");

        explicit RemovalTrackingSystem(ECSManager &manager) : m_manager(manager) {}

        void OnEntityRemoved(EntityID entity) override {
            ++m_removed;
            m_component_available = m_manager.TryGetComponent<TestComponent>(entity) != nullptr;
        }

        ECSManager &m_manager;
        int m_removed = 0;
        bool m_component_available = false;
    };

    struct EmptySignatureSystem : GameSystemBase<> {
        DEFINE_NAME("EmptySignatureSystem");
        int m_removed = 0;
        void OnEntityRemoved(EntityID) override { ++m_removed; }
    };

    struct ExistingEntitySystem : GameSystemBase<TestComponent> {
        DEFINE_NAME("ExistingEntitySystem");
        int added = 0;
        void OnEntityAdded(EntityID) override { ++added; }
    };

    struct ThrowingEntitySystem : GameSystemBase<TestComponent> {
        DEFINE_NAME("ThrowingEntitySystem");
        explicit ThrowingEntitySystem(bool &destroyed) : m_destroyed(destroyed) {}
        ~ThrowingEntitySystem() override { m_destroyed = true; }
        void OnEntityAdded(EntityID) override { throw std::runtime_error("entity callback failed"); }
        bool &m_destroyed;
    };
} // namespace

TEST_CASE("ECSManager: Registering systems matches existing entities once") {
    auto logging_manager = std::make_shared<LoggingManager>();
    ECSManager ecs_manager(logging_manager);
    ecs_manager.RegisterComponentID<TestComponent>();
    const auto matching = ecs_manager.CreateEntity();
    const auto other = ecs_manager.CreateEntity();
    ecs_manager.AddComponent<TestComponent>(matching);

    auto &system = ecs_manager.RegisterSystem<ExistingEntitySystem>();
    REQUIRE(system.m_entities.contains(matching));
    REQUIRE_FALSE(system.m_entities.contains(other));
    REQUIRE(system.added == 1);
    REQUIRE(&ecs_manager.RegisterSystem<ExistingEntitySystem>() == &system);
    REQUIRE(system.added == 1);
}

TEST_CASE("ECSManager: Failed entity matching unregisters the system") {
    auto logging_manager = std::make_shared<LoggingManager>();
    ECSManager ecs_manager(logging_manager);
    ecs_manager.RegisterComponentID<TestComponent>();
    const auto entity = ecs_manager.CreateEntity();
    ecs_manager.AddComponent<TestComponent>(entity);
    bool destroyed = false;

    REQUIRE_THROWS_AS(ecs_manager.RegisterSystem<ThrowingEntitySystem>(destroyed), std::runtime_error);
    REQUIRE(destroyed);
    REQUIRE_FALSE(ecs_manager.IsSystemRegistered<ThrowingEntitySystem>());
}

TEST_CASE("ECSManager: Destroying an entity releases components and notifies systems") {
    auto logging_manager = std::make_shared<LoggingManager>();
    ECSManager ecs_manager(logging_manager);
    ecs_manager.RegisterComponentID<TestComponent>();
    auto &system = ecs_manager.RegisterSystem<RemovalTrackingSystem>(ecs_manager);
    auto &empty_system = ecs_manager.RegisterSystem<EmptySignatureSystem>();
    EntityID entity = ecs_manager.CreateEntity();
    ecs_manager.AddComponent<TestComponent>(entity);

    ecs_manager.DestroyEntity(entity);

    REQUIRE(system.m_removed == 1);
    REQUIRE(system.m_component_available);
    REQUIRE_FALSE(system.m_entities.contains(entity));
    REQUIRE(empty_system.m_removed == 1);
    REQUIRE_FALSE(empty_system.m_entities.contains(entity));
    REQUIRE(ecs_manager.TryGetComponent<TestComponent>(entity) == nullptr);
}

TEST_CASE("ECSManager: Entity Creation and Destruction") {
    std::shared_ptr<LoggingManager> logging_manager = std::make_shared<LoggingManager>();
    ECSManager ecs_manager = ECSManager(logging_manager);

    SECTION("Initialize entity count to 0") { REQUIRE(ecs_manager.EntityCount() == 0); }

    SECTION("Create single entity") {
        EntityID entity = ecs_manager.CreateEntity();
        REQUIRE(ecs_manager.EntityCount() == 1);
        REQUIRE(entity == 0);
    }

    SECTION("Create multiple entities") {
        EntityID e1 = ecs_manager.CreateEntity();
        EntityID e2 = ecs_manager.CreateEntity();
        EntityID e3 = ecs_manager.CreateEntity();

        REQUIRE(ecs_manager.EntityCount() == 3);
        REQUIRE(e1 != e2);
        REQUIRE(e2 != e3);
    }

    SECTION("Create max entities") {
        for (int i = 0; i < MAX_ENTITIES; i++) {
            ecs_manager.CreateEntity();
        }
        REQUIRE(ecs_manager.EntityCount() == MAX_ENTITIES);
    }

    SECTION("Create max entities + 1 returns MAX_ENTITIES") {
        for (int i = 0; i < MAX_ENTITIES; i++) {
            ecs_manager.CreateEntity();
        }
        EntityID result = ecs_manager.CreateEntity();
        REQUIRE(result == MAX_ENTITIES);
        REQUIRE(ecs_manager.EntityCount() == MAX_ENTITIES);
    }

    SECTION("Destroy entity") {
        EntityID entity = ecs_manager.CreateEntity();
        ecs_manager.DestroyEntity(entity);
        REQUIRE(ecs_manager.EntityCount() == 0);
    }

    SECTION("Destroy non-existent entity") {
        ecs_manager.DestroyEntity(0);
        REQUIRE(ecs_manager.EntityCount() == 0);
    }

    SECTION("Destroy entity with components") {
        EntityID entity = ecs_manager.CreateEntity();
        TestComponent comp;
        ecs_manager.AddComponent<TestComponent>(entity, comp);

        ecs_manager.DestroyEntity(entity);
        REQUIRE(ecs_manager.EntityCount() == 0);
    }

    SECTION("Destroy all entities") {
        ecs_manager.CreateEntity();
        ecs_manager.CreateEntity();
        ecs_manager.CreateEntity();

        ecs_manager.DestroyAllEntities();
        REQUIRE(ecs_manager.EntityCount() == 0);
    }
}

TEST_CASE("ECSManager: Component Management") {
    std::shared_ptr<LoggingManager> logging_manager = std::make_shared<LoggingManager>();
    ECSManager ecs_manager = ECSManager(logging_manager);
    EntityID entity_1 = ecs_manager.CreateEntity();
    EntityID entity_2 = ecs_manager.CreateEntity();

    SECTION("Add component to entity") {
        TestComponent comp;
        comp.m_value = 42;

        ecs_manager.AddComponent<TestComponent>(entity_1, comp);
        REQUIRE(ecs_manager.HasComponent<TestComponent>(entity_1));
    }

    SECTION("Add empty component to entity") {
        ecs_manager.AddComponent<TestComponent>(entity_1);
        REQUIRE(ecs_manager.HasComponent<TestComponent>(entity_1));
    }

    SECTION("Add registered component by ID or name") {
        ComponentID component_id = ecs_manager.RegisterComponentID<TestComponent>();
        ecs_manager.AddComponent(entity_1, component_id);
        ecs_manager.AddComponent(entity_2, std::string(TestComponent::StaticGetName()));

        REQUIRE(ecs_manager.HasComponent<TestComponent>(entity_1));
        REQUIRE(ecs_manager.HasComponent<TestComponent>(entity_2));
        ecs_manager.GetComponent<TestComponent>(entity_1).m_value = 42;
        ecs_manager.AddComponent(entity_1, component_id);
        REQUIRE(ecs_manager.GetComponent<TestComponent>(entity_1).m_value == 42);
    }

    SECTION("Adding an unregistered component by ID or name fails") {
        REQUIRE_THROWS_AS(ecs_manager.AddComponent(entity_1, ComponentID{0}), ComponentNotRegisteredException);
        REQUIRE_THROWS_AS(ecs_manager.AddComponent(entity_1, std::string("missing")), ComponentNotRegisteredException);
        REQUIRE(ecs_manager.GetAllComponents(entity_1).empty());
    }

    SECTION("Add same component twice is safe") {
        TestComponent comp;
        ecs_manager.AddComponent<TestComponent>(entity_1, comp);
        ecs_manager.AddComponent<TestComponent>(entity_1, comp);
        REQUIRE(ecs_manager.HasComponent<TestComponent>(entity_1));
    }

    SECTION("Has component returns false for different entity") {
        TestComponent comp;
        ecs_manager.AddComponent<TestComponent>(entity_2, comp);
        REQUIRE_FALSE(ecs_manager.HasComponent<TestComponent>(entity_1));
    }

    SECTION("Get component data") {
        TestComponent comp;
        comp.m_value = 99;

        ecs_manager.AddComponent<TestComponent>(entity_1, comp);
        TestComponent &retrieved = ecs_manager.GetComponent<TestComponent>(entity_1);

        REQUIRE(retrieved.m_value == 99);
    }

    SECTION("Modify component data") {
        TestComponent comp;
        comp.m_value = 10;

        ecs_manager.AddComponent<TestComponent>(entity_1, comp);
        TestComponent &retrieved = ecs_manager.GetComponent<TestComponent>(entity_1);
        retrieved.m_value = 50;

        TestComponent &check = ecs_manager.GetComponent<TestComponent>(entity_1);
        REQUIRE(check.m_value == 50);
    }

    SECTION("Add multiple component types to same entity") {
        TestComponent comp1;
        TestComponent2 comp2(1.0f, 2.0f);

        ecs_manager.AddComponent<TestComponent>(entity_1, comp1);
        ecs_manager.AddComponent<TestComponent2>(entity_1, comp2);

        REQUIRE(ecs_manager.HasComponent<TestComponent>(entity_1));
        REQUIRE(ecs_manager.HasComponent<TestComponent2>(entity_1));
    }
}

TEST_CASE("ECSManager: Component Removal") {
    std::shared_ptr<LoggingManager> logging_manager = std::make_shared<LoggingManager>();
    ECSManager ecs_manager = ECSManager(logging_manager);
    EntityID entity_1 = ecs_manager.CreateEntity();
    EntityID entity_2 = ecs_manager.CreateEntity();

    SECTION("Remove component from entity") {
        TestComponent comp;
        ecs_manager.AddComponent<TestComponent>(entity_1, comp);
        ecs_manager.AddComponent<TestComponent>(entity_2, comp);

        ecs_manager.RemoveComponent<TestComponent>(entity_1);

        REQUIRE_FALSE(ecs_manager.HasComponent<TestComponent>(entity_1));
        REQUIRE(ecs_manager.HasComponent<TestComponent>(entity_2));
    }

    SECTION("Remove component from same entity twice is safe") {
        TestComponent comp;
        ecs_manager.AddComponent<TestComponent>(entity_1, comp);
        ecs_manager.AddComponent<TestComponent>(entity_2, comp);

        ecs_manager.RemoveComponent<TestComponent>(entity_1);
        REQUIRE_NOTHROW(ecs_manager.RemoveComponent<TestComponent>(entity_1));
    }

    SECTION("Remove all components from entity") {
        TestComponent comp1;
        TestComponent2 comp2;

        ecs_manager.AddComponent<TestComponent>(entity_1, comp1);
        ecs_manager.AddComponent<TestComponent2>(entity_1, comp2);

        ecs_manager.RemoveAllComponents(entity_1);

        REQUIRE_FALSE(ecs_manager.HasComponent<TestComponent>(entity_1));
        REQUIRE_FALSE(ecs_manager.HasComponent<TestComponent2>(entity_1));
    }
}

TEST_CASE("ECSManager: Component Registration") {
    std::shared_ptr<LoggingManager> logging_manager = std::make_shared<LoggingManager>();
    ECSManager ecs_manager = ECSManager(logging_manager);
    EntityID entity = ecs_manager.CreateEntity();

    SECTION("Component registered after add") {
        TestComponent comp;
        ecs_manager.AddComponent<TestComponent>(entity, comp);

        REQUIRE(ecs_manager.IsComponentRegistered<TestComponent>());
    }

    SECTION("Component not registered initially") { REQUIRE_FALSE(ecs_manager.IsComponentRegistered<TestComponent>()); }

    SECTION("Get component ID after registration") {
        TestComponent comp;
        ecs_manager.AddComponent<TestComponent>(entity, comp);

        ComponentID id = ecs_manager.GetComponentID<TestComponent>();
        REQUIRE(id >= 0);
        REQUIRE(id < MAX_COMPONENTS);
    }

    SECTION("Different component types get different IDs") {
        TestComponent comp1;
        TestComponent2 comp2;

        ecs_manager.AddComponent<TestComponent>(entity, comp1);
        ecs_manager.AddComponent<TestComponent2>(entity, comp2);

        ComponentID id1 = ecs_manager.GetComponentID<TestComponent>();
        ComponentID id2 = ecs_manager.GetComponentID<TestComponent2>();

        REQUIRE(id1 != id2);
    }
}

TEST_CASE("ECSManager: System Integration") {
    std::shared_ptr<LoggingManager> logging_manager = std::make_shared<LoggingManager>();
    ECSManager ecs_manager = ECSManager(logging_manager);

    SECTION("Register system") {
        ecs_manager.RegisterSystem<TestSystem>();
        TestSystem *system = ecs_manager.GetSystem<TestSystem>();

        REQUIRE(system != nullptr);
    }

    SECTION("Unregister system") {
        ecs_manager.RegisterSystem<TestSystem>();
        ecs_manager.UnregisterSystem<TestSystem>();

        TestSystem *system = ecs_manager.GetSystem<TestSystem>();
        REQUIRE(system == nullptr);
    }

    SECTION("Set system signature") {
        ecs_manager.RegisterSystem<TestSystem>();

        Signature sig;
        EntityID entity = ecs_manager.CreateEntity();
        TestComponent comp;
        ecs_manager.AddComponent<TestComponent>(entity, comp);

        ComponentID comp_id = ecs_manager.GetComponentID<TestComponent>();
        sig.set(comp_id);

        ecs_manager.SetSignature<TestSystem, TestComponent>();

        TestSystem *system = ecs_manager.GetSystem<TestSystem>();
        REQUIRE(system != nullptr);
        REQUIRE(ecs_manager.GetSignature<TestSystem>() == sig);
    }
}

TEST_CASE("ECSManager: Entity-Component Integration") {
    std::shared_ptr<LoggingManager> logging_manager = std::make_shared<LoggingManager>();
    ECSManager ecs_manager = ECSManager(logging_manager);

    SECTION("Destroy entity removes its components") {
        EntityID entity = ecs_manager.CreateEntity();
        TestComponent comp;
        ecs_manager.AddComponent<TestComponent>(entity, comp);

        EntityID entity2 = ecs_manager.CreateEntity();
        ecs_manager.AddComponent<TestComponent>(entity2, comp);

        ecs_manager.DestroyEntity(entity);

        REQUIRE(ecs_manager.IsComponentRegistered<TestComponent>());
        REQUIRE(ecs_manager.HasComponent<TestComponent>(entity2));
    }

    SECTION("Create entity with multiple components") {
        EntityID entity = ecs_manager.CreateEntity();

        TestComponent comp1;
        comp1.m_value = 42;
        TestComponent2 comp2(3.14f, 2.71f);

        ecs_manager.AddComponent<TestComponent>(entity, comp1);
        ecs_manager.AddComponent<TestComponent2>(entity, comp2);

        REQUIRE(ecs_manager.GetComponent<TestComponent>(entity).m_value == 42);
        REQUIRE(ecs_manager.GetComponent<TestComponent2>(entity).m_x == 3.14f);
        REQUIRE(ecs_manager.GetComponent<TestComponent2>(entity).m_y == 2.71f);
    }

    SECTION("Recycle entity ID after destroy") {
        EntityID first = ecs_manager.CreateEntity();
        REQUIRE(first == 0);
        ecs_manager.DestroyEntity(first);

        // Next ID comes from front of queue (ID 1), not recycled ID
        EntityID second = ecs_manager.CreateEntity();
        REQUIRE(second == 1);
    }
}
