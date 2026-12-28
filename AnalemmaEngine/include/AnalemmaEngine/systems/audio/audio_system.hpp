/**
 * @file audio_system.hpp
 * @author Daniel Parker (DParker13)
 * @brief Audio System for managing audio playback.
 * @version 0.1
 * @date 2026-12-27
 *
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <AnalemmaEngine/components/audio/audio_source.hpp>
#include <AnalemmaEngine/core/all_core.hpp>
#include <SDL3_mixer/SDL_mixer.h>
#include <map>

namespace AE::Systems {
    /**
     * @class AudioSystem
     * @brief System for managing audio playback.
     *
     * Owns playback resources for AudioSource components. Call Play explicitly to start a source.
     */
    class AudioSystem : public Core::GameSystemBase<Components::AudioSource> {
    private:
        /// @brief Represents an audio source managed by the system. Used to compare and manage playback state.
        struct Source {
            std::filesystem::path path;
            float volume = 1.0f;
            MIX_Audio *audio = nullptr;
            MIX_Track *track = nullptr;
        };

        MIX_Mixer *m_mixer = nullptr;
        std::map<Core::EntityID, Source> m_sources;

        void UpdateSource(Core::EntityID entity);
        void DestroySource(Core::EntityID entity);

    public:
        DEFINE_NAME("Audio System");

        AudioSystem() = default;
        ~AudioSystem() override;
        AudioSystem(const AudioSystem &) = delete;
        AudioSystem &operator=(const AudioSystem &) = delete;

        void OnStart() override;
        void OnUpdate() override;
        void OnEntityAdded(Core::EntityID entity) override;
        void OnEntityRemoved(Core::EntityID entity) override;

        /// Plays the entity's source after OnStart; loops is the number of repeats, or -1 for infinite.
        bool Play(Core::EntityID entity, int loops = 0);
    };
} // namespace AE::Systems