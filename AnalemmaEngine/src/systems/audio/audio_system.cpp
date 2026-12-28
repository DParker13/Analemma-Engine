/**
 * @file audio_system.cpp
 * @author Daniel Parker (DParker13)
 * @brief Audio System for managing audio playback.
 * @version 0.1
 * @date 2026-12-27
 *
 * @copyright Copyright (c) 2026
 */

#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/systems/audio/audio_system.hpp>

namespace AE::Systems {
    using Application::Managers::ApplicationState;
    using Core::LoggingType;

    AudioSystem::~AudioSystem() {
        while (!m_sources.empty()) {
            DestroySource(m_sources.begin()->first);
        }
        if (m_mixer) {
            MIX_DestroyMixer(m_mixer);
        }
    }

    void AudioSystem::OnStart() {
        if (!m_mixer) {
            m_mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
            if (!m_mixer) {
                LOG(LoggingType::Error, std::string("Failed to create audio mixer: ") + SDL_GetError());
                return;
            }
        }

        // Clear existing sources to ensure they are reloaded with the new mixer.
        while (!m_sources.empty()) {
            DestroySource(m_sources.begin()->first);
        }

        // Reload all sources with the new mixer.
        for (Core::EntityID entity : m_entities) {
            UpdateSource(entity);
        }
    }

    void AudioSystem::OnUpdate() {
        if (!m_mixer) {
            return;
        }

        // Update all sources to reflect any changes in their components.
        for (Core::EntityID entity : m_entities) {
            UpdateSource(entity);
        }

        if (g_app.GetAppStateManager().IsState(ApplicationState::Paused)) {
            for (auto &[entity, source] : m_sources) {
                if (source.track) {
                    MIX_PauseTrack(source.track);
                }
            }
        }
        else if (g_app.GetAppStateManager().IsState(ApplicationState::Playing) &&
                 g_app.GetAppStateManager().GetPreviousState() == ApplicationState::Paused) {
            for (auto &[entity, source] : m_sources) {
                if (source.track) {
                    MIX_ResumeTrack(source.track);
                }
            }
        }
    }

    void AudioSystem::OnEntityAdded(Core::EntityID entity) {
        if (m_mixer) {
            UpdateSource(entity);
        }
    }

    void AudioSystem::OnEntityRemoved(Core::EntityID entity) { DestroySource(entity); }

    void AudioSystem::DestroySource(Core::EntityID entity) {
        auto it = m_sources.find(entity);
        if (it == m_sources.end()) {
            return;
        }
        if (it->second.track) {
            MIX_DestroyTrack(it->second.track);
        }
        MIX_DestroyAudio(it->second.audio);
        m_sources.erase(it);
    }

    void AudioSystem::UpdateSource(Core::EntityID entity) {
        const auto &component = g_ecs.GetComponent<Components::AudioSource>(entity);
        auto it = m_sources.find(entity);
        if (it == m_sources.end() || it->second.path != component.m_path) {
            DestroySource(entity);
            Source &source = m_sources.emplace(entity, Source{component.m_path, component.m_volume}).first->second;
            if (source.path.empty()) {
                return;
            }
            source.audio = MIX_LoadAudio(m_mixer, source.path.string().c_str(), false);
            if (!source.audio) {
                LOG(LoggingType::Error,
                    std::string("Failed to load audio '") + source.path.string() + "': " + SDL_GetError());
                return;
            }
            source.track = MIX_CreateTrack(m_mixer);
            if (!source.track || !MIX_SetTrackAudio(source.track, source.audio) ||
                !MIX_SetTrackGain(source.track, component.m_volume)) {
                LOG(LoggingType::Error, std::string("Failed to configure audio track: ") + SDL_GetError());
                if (source.track) {
                    MIX_DestroyTrack(source.track);
                }
                MIX_DestroyAudio(source.audio);
                source.track = nullptr;
                source.audio = nullptr;
            }
        }
        else if (it->second.track && it->second.volume != component.m_volume) {
            it->second.volume = component.m_volume;
            if (!MIX_SetTrackGain(it->second.track, component.m_volume)) {
                LOG(LoggingType::Error, std::string("Failed to set audio gain: ") + SDL_GetError());
            }
        }
    }

    bool AudioSystem::Play(Core::EntityID entity, int loops) {
        if (m_mixer && m_entities.contains(entity)) {
            UpdateSource(entity);
        }
        auto it = m_sources.find(entity);
        if (it == m_sources.end() || !it->second.track) {
            LOG(LoggingType::Error, "No audio track available for entity " + std::to_string(entity));
            return false;
        }
        if (loops < -1) {
            LOG(LoggingType::Error, "Invalid audio loop count: " + std::to_string(loops));
            return false;
        }
        if (MIX_TrackPlaying(it->second.track)) {
            return true;
        }
        SDL_PropertiesID options = SDL_CreateProperties();
        if (!options) {
            LOG(LoggingType::Error, std::string("Failed to create audio playback options: ") + SDL_GetError());
            return false;
        }
        bool success = SDL_SetNumberProperty(options, MIX_PROP_PLAY_LOOPS_NUMBER, loops);
        if (success) {
            success = MIX_PlayTrack(it->second.track, options);
        }
        if (!success) {
            LOG(LoggingType::Error, std::string("Failed to play audio track: ") + SDL_GetError());
        }
        SDL_DestroyProperties(options);
        return success;
    }
} // namespace AE::Systems