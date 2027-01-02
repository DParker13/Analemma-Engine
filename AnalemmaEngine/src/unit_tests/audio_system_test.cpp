#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/factories/component_factory.hpp>
#include <AnalemmaEngine/systems/audio/audio_system.hpp>
#include <catch2/catch_all.hpp>

#include <array>
#include <fstream>
#include <optional>
#include <random>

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

    struct WaveFile {
        std::filesystem::path path = std::filesystem::temp_directory_path() /
                                     ("ae-audio-test-" + std::to_string(std::random_device{}()) + "-" +
                                      std::to_string(std::random_device{}()) + ".wav");

        WaveFile() {
            constexpr std::array<unsigned char, 44> header = {
                'R', 'I', 'F', 'F', 0x64, 0x1f, 0x00, 0x00, 'W', 'A', 'V', 'E',
                'f', 'm', 't', ' ', 0x10, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00,
                0x40, 0x1f, 0x00, 0x00, 0x40, 0x1f, 0x00, 0x00, 0x01, 0x00, 0x08, 0x00,
                'd', 'a', 't', 'a', 0x40, 0x1f, 0x00, 0x00};
            std::ofstream file(path, std::ios::binary);
            file.write(reinterpret_cast<const char *>(header.data()), header.size());
            std::array<char, 8000> samples;
            samples.fill(static_cast<char>(128));
            file.write(samples.data(), samples.size());
            if (!file) {
                throw std::runtime_error("Failed to create test audio file");
            }
        }

        ~WaveFile() { std::filesystem::remove(path); }
    };
} // namespace

TEST_CASE("AudioSystem manages independent entity playback") {
    HintRestore video_hint(SDL_HINT_VIDEO_DRIVER);
    HintRestore audio_hint(SDL_HINT_AUDIO_DRIVER);
    REQUIRE(SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy"));
    REQUIRE(SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy"));
    WaveFile wave;
    AE::Application::Application app(std::make_unique<AE::Factories::ComponentFactory>());
    auto &ecs = app.GetECSManager();
    const std::array<std::string_view, 9> expected_systems{
        "Transform System", "Audio System", "Physics System", "Collision System",
        "Shape System", "Text System", "Interact System", "Script System", "Render System"};
    const auto systems = ecs.GetAllSystems();
    REQUIRE(systems.size() == expected_systems.size());
    for (size_t i = 0; i < systems.size(); ++i) {
        REQUIRE(systems[i]->GetName() == expected_systems[i]);
    }
    auto &audio = *ecs.GetSystem<AE::Systems::AudioSystem>();

    AE::Components::AudioSource source;
    source.m_path = wave.path;
    auto first = ecs.CreateEntity();
    ecs.AddComponent(first, source);
    audio.OnStart();
    REQUIRE(audio.Play(first, -1));
    audio.OnStart();
    REQUIRE(audio.Play(first, -1));

    auto second = ecs.CreateEntity();
    ecs.AddComponent(second, source);
    REQUIRE(audio.Play(second));
    REQUIRE_FALSE(audio.Play(second, -2));

    ecs.DestroyEntity(first);
    REQUIRE_FALSE(audio.Play(first));
    REQUIRE(audio.Play(second));

    auto &second_source = ecs.GetComponent<AE::Components::AudioSource>(second);
    second_source.m_path = wave.path.string() + ".missing";
    REQUIRE_FALSE(audio.Play(second));
    second_source.m_path = wave.path;
    second_source.m_volume = 0.5f;
    REQUIRE(audio.Play(second));

    ecs.DestroyAllEntities();
    REQUIRE_FALSE(audio.Play(second));
}
