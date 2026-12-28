/**
 * @file audio_source.hpp
 * @author Daniel Parker (DParker13)
 * @brief Audio Source component. Used to play audio files.
 * @version 0.1
 * @date 2025-04-16
 *
 * @copyright Copyright (c) 2025
 */

#pragma once

#include <AnalemmaEngine/core/all_core.hpp>
#include <memory>
#include <optional>

struct MIX_Audio;
struct MIX_Mixer;
struct MIX_Track;

namespace AE::Components {
    /**
     * @brief Audio source component for sound playback
     *
     * Manages audio clip playback and volume control.
     * Integrates with SDL_mixer for audio output.
     */
    struct AudioSource : public Core::IComponent {
        struct AudioDeleter {
            void operator()(MIX_Audio *audio) const noexcept;
        };
        struct TrackDeleter {
            std::shared_ptr<MIX_Mixer> mixer;
            void operator()(MIX_Track *track) const noexcept;
        };
        using AudioPtr = std::unique_ptr<MIX_Audio, AudioDeleter>;
        using TrackPtr = std::unique_ptr<MIX_Track, TrackDeleter>;

        std::filesystem::path m_path;
        float m_volume = 1.0f;

        // Runtime state is not serialized or copied to another component.
        AudioPtr m_audio;
        TrackPtr m_track;
        std::optional<std::filesystem::path> m_loaded_path;
        float m_applied_volume = 1.0f;

        DEFINE_NAME("AudioSource");
        AudioSource() = default;
        AudioSource(const AudioSource &other);
        AudioSource &operator=(const AudioSource &other);
        AudioSource(AudioSource &&) noexcept = default;
        AudioSource &operator=(AudioSource &&) noexcept = default;
        ~AudioSource() = default;

        void Serialize(Core::ISerializationWriter &out) const override;
        void Deserialize(Core::ISerializationReader &in) override;
    };
} // namespace AE::Components