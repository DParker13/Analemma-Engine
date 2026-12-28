/**
 * @file audio_source.cpp
 * @author Daniel Parker (DParker13)
 * @brief Audio Source component. Used to play audio files.
 * @version 0.1
 * @date 2026-03-15
 *
 * @copyright Copyright (c) 2026
 */

#include <AnalemmaEngine/components/audio/audio_source.hpp>
#include <SDL3_mixer/SDL_mixer.h>

namespace AE::Components {
    void AudioSource::AudioDeleter::operator()(MIX_Audio *audio) const noexcept { MIX_DestroyAudio(audio); }

    void AudioSource::TrackDeleter::operator()(MIX_Track *track) const noexcept { MIX_DestroyTrack(track); }

    AudioSource::AudioSource(const AudioSource &other) : m_path(other.m_path), m_volume(other.m_volume) {}

    AudioSource &AudioSource::operator=(const AudioSource &other) {
        if (this != &other) {
            auto path = other.m_path;
            m_track = TrackPtr{};
            m_audio.reset();
            m_loaded_path.reset();
            m_path = std::move(path);
            m_volume = other.m_volume;
            m_applied_volume = 1.0f;
        }
        return *this;
    }

    void AudioSource::Serialize(Core::ISerializationWriter &out) const {
        out.BeginSection("AudioSource");
        out.Write("path", m_path);
        out.Write("volume", m_volume);
        out.EndSection();
    }

    void AudioSource::Deserialize(Core::ISerializationReader &in) {
        in.BeginSection("AudioSource");
        in.Read("path", m_path);
        in.Read("volume", m_volume);
        in.EndSection();
    }
} // namespace AE::Components