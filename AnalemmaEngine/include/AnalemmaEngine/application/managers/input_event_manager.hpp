/**
 * @file input_event_manager.hpp
 * @author Daniel Parker (DParker13)
 * @brief Manager for handling user input events.
 * @version 0.1
 * @date 2025-03-02
 *
 * @copyright Copyright (c) 2025
 */

#pragma once

#include <SDL3/SDL.h>
#include <functional>
#include <glm/vec2.hpp>
#include <unordered_map>
#include <unordered_set>

namespace AE::Application::Managers {
    using InputEventCallback = std::function<void(SDL_Event &)>;
    enum class InputEvent { KeyDown, KeyUp, MouseButtonDown, MouseButtonUp, MouseMove, MouseWheel };

    /**
     * @brief Manager for handling user input.
     */
    class InputEventManager {
    private:
        std::unordered_set<SDL_Keycode> m_keys_pressed;
        std::unordered_set<Uint8> m_mouse_buttons_pressed;
        glm::vec2 m_mouse_position = {0.0f, 0.0f};
        float m_mouse_wheel_delta = 0.0f;
        std::unordered_map<InputEvent, std::unordered_map<std::string, InputEventCallback>> m_event_callbacks;

        void InvokeEventCallback(InputEvent event, SDL_Event &sdl_event);

    public:
        InputEventManager() = default;
        ~InputEventManager() = default;

        void OnEvent(SDL_Event &event);
        void OnUpdate();

        /// @brief Sets a callback function for a specific input event and key.
        /// @param event The input event type.
        /// @param key The unique key identifying the callback.
        /// @param callback The function to be called when the event occurs.
        void SetEventCallback(InputEvent event, const std::string &key, InputEventCallback callback);

        /// @brief Removes a callback function for a specific input event and key.
        /// @param event The input event type.
        /// @param key The unique key identifying the callback to be removed.
        void RemoveEventCallback(InputEvent event, const std::string &key);

        const std::unordered_set<SDL_Keycode> &GetKeysPressed() const { return m_keys_pressed; }
        const std::unordered_set<Uint8> &GetMouseButtonsPressed() const { return m_mouse_buttons_pressed; }
        const glm::vec2 &GetMousePosition() const { return m_mouse_position; }
        float GetMouseWheelDelta() const { return m_mouse_wheel_delta; }

    protected:
        virtual void OnKeyDown(SDL_Event &event);
        virtual void OnKeyUp(SDL_Event &event);
        virtual void OnMouseButtonDown(SDL_Event &event);
        virtual void OnMouseButtonUp(SDL_Event &event);
        virtual void OnMouseMove(SDL_Event &event);
        virtual void OnMouseWheel(SDL_Event &event);
    };
} // namespace AE::Application::Managers