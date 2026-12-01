#include "SdlGameHost.hpp"
#include <array>

namespace Xna {
    int SdlGameHost::MouseWheelAccumulator = 0;
    // Guarda os handles abertos para fechamento seguro e acesso rápido por PlayerIndex
    static std::array<SDL_Gamepad*, 4> ConnectedGamepads = { nullptr, nullptr, nullptr, nullptr };

    static void OnGamepadAdded(SDL_JoystickID instanceId) {
        SDL_Gamepad* gamepad = SDL_OpenGamepad(instanceId);
        if (!gamepad) {
            SDL_Log("Falha ao abrir gamepad (ID %u): %s", instanceId, SDL_GetError());
            return;
        }

        // O SDL3 atribui automaticamente o menor player_index livre (0, 1, 2, 3...)
        int playerIdx = SDL_GetGamepadPlayerIndex(gamepad);
        if (playerIdx >= 0 && playerIdx < static_cast<int>(ConnectedGamepads.size())) {
            ConnectedGamepads[playerIdx] = gamepad;
        }
        else {
            // Mais de 4 controles conectados: fecha ou trata como excedente
            SDL_CloseGamepad(gamepad);
        }
    }

    static void OnGamepadRemoved(SDL_JoystickID instanceId) {
        // Recupera o ponteiro aberto a partir do ID da instância desconectada
        SDL_Gamepad* gamepad = SDL_GetGamepadFromID(instanceId);
        if (!gamepad) {
            return;
        }

        for (auto& slot : ConnectedGamepads) {
            if (slot == gamepad) {
                slot = nullptr;
                break;
            }
        }

        // Obrigatório chamar SDL_CloseGamepad para liberar o handle e o slot de PlayerIndex
        SDL_CloseGamepad(gamepad);
    }

    void SdlGameHost::Tick() {
        SDL_Event event;
        bool running = true;

        while (running) {
            while (SDL_PollEvent(&event)) {
                switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;

                case SDL_EVENT_WINDOW_FOCUS_GAINED:
                    break;

                case SDL_EVENT_WINDOW_FOCUS_LOST:
                    break;

                case SDL_EVENT_MOUSE_WHEEL:
                    // Multiplica por 120.0f para manter compatibilidade com o WHEEL_DELTA do XNA
                    MouseWheelAccumulator += event.wheel.y * 120.0f;
                    break;

                case SDL_EVENT_GAMEPAD_ADDED:
                    OnGamepadAdded(event.gdevice.which);
                    break;

                case SDL_EVENT_GAMEPAD_REMOVED:
                    OnGamepadRemoved(event.gdevice.which);
                    break;
                }
            }

            if (ExitRequested() || !running) {
                // Fecha todos os gamepads restantes antes de encerrar a janela/SDL
                for (auto& slot : ConnectedGamepads) {
                    if (slot) {
                        SDL_CloseGamepad(slot);
                        slot = nullptr;
                    }
                }
                Window()->Close();
            }
            else {
                RunOneFrame();
            }
        }
    }
}