/**
 * @file input_event_manager.cpp
 * @author Daniel Parker (DParker13)
 * @brief Implementation of the input event listener that handles SDL events.
 * Processes keyboard, mouse, and input state tracking.
 * @version 0.1
 * @date 2026-01-21
 *
 * @copyright Copyright (c) 2025
 */

#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/application/managers/input_event_manager.hpp>

#include <utility>

namespace AE::Application::Managers {
    /// @brief Invokes the callback function for a specific input event if it exists.
    /// @param event The input event type.
    /// @param sdl_event The SDL event associated with the input event.
    void InputEventManager::InvokeEventCallback(InputEvent event, SDL_Event &sdl_event) {
        const auto callbacks = m_event_callbacks.find(event);
        if (callbacks != m_event_callbacks.end()) {
            for (const auto &[key, callback] : callbacks->second) {
                if (callback) {
                    callback(sdl_event);
                }
            }
        }
    }

    /// @brief Sets a callback function for a specific input event and key.
    /// @param event The input event type.
    /// @param key The unique key identifying the callback.
    /// @param callback The function to be called when the event occurs.
    void InputEventManager::SetEventCallback(InputEvent event, const std::string &key, InputEventCallback callback) {
        auto &event_type = m_event_callbacks[event];

        if (event_type.contains(key)) {
            LOG(LoggingType::Info, "Event callback with key '" + key + "' already exists for event. Overwriting it.");
        }

        event_type.insert_or_assign(key, std::move(callback));
    }

    /// @brief Removes a callback function for a specific input event and key.
    /// @param event The input event type.
    /// @param key The unique key identifying the callback to be removed.
    void InputEventManager::RemoveEventCallback(InputEvent event, const std::string &key) {
        if (const auto callbacks = m_event_callbacks.find(event); callbacks != m_event_callbacks.end()) {
            callbacks->second.erase(key);
        }
    }

    /// @brief Handles the key down event.
    /// @param event The SDL event associated with the key down action.
    void InputEventManager::OnKeyDown(SDL_Event &event) {
        m_keys_pressed.insert(event.key.key);
        InvokeEventCallback(InputEvent::KeyDown, event);
    }

    /// @brief Handles the key up event.
    /// @param event The SDL event associated with the key up action.
    void InputEventManager::OnKeyUp(SDL_Event &event) {
        m_keys_pressed.erase(event.key.key);
        InvokeEventCallback(InputEvent::KeyUp, event);
    }

    /// @brief Handles the mouse button down event.
    /// @param event The SDL event associated with the mouse button down action.
    void InputEventManager::OnMouseButtonDown(SDL_Event &event) {
        m_mouse_buttons_pressed.insert(event.button.button);
        InvokeEventCallback(InputEvent::MouseButtonDown, event);
    }

    /// @brief Handles the mouse button up event.
    /// @param event The SDL event associated with the mouse button up action.
    void InputEventManager::OnMouseButtonUp(SDL_Event &event) {
        m_mouse_buttons_pressed.erase(event.button.button);
        InvokeEventCallback(InputEvent::MouseButtonUp, event);
    }

    /// @brief Handles the mouse move event.
    /// @param event The SDL event associated with the mouse motion action.
    void InputEventManager::OnMouseMove(SDL_Event &event) {
        m_mouse_position = {event.motion.x, event.motion.y};
        InvokeEventCallback(InputEvent::MouseMove, event);
    }

    /// @brief Handles the mouse wheel event.
    /// @param event The SDL event associated with the mouse wheel action.
    void InputEventManager::OnMouseWheel(SDL_Event &event) {
        m_mouse_wheel_delta = event.wheel.y;
        InvokeEventCallback(InputEvent::MouseWheel, event);
    }

    /// @brief Handles a generic SDL event and dispatches it to the appropriate handler.
    /// @param event The SDL event to be processed.
    void InputEventManager::OnEvent(SDL_Event &event) {
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.repeat == 0) {
            OnKeyDown(event);
        }
        else if (event.type == SDL_EVENT_KEY_UP) {
            OnKeyUp(event);
        }
        else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            OnMouseButtonDown(event);
        }
        else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            OnMouseButtonUp(event);
        }
        else if (event.type == SDL_EVENT_MOUSE_MOTION) {
            OnMouseMove(event);
        }
        else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
            OnMouseWheel(event);
        }
    }

    /// @brief Updates the input event manager, typically called once per frame.
    void InputEventManager::OnUpdate() {
        // Reset mouse wheel delta after processing
        m_mouse_wheel_delta = 0.0f;
    }
} // namespace AE::Application::Managers