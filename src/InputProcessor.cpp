#include "InputProcessor.h"
#include "ValveHid.h"
#include <shellapi.h>
#include <cmath>
#include <algorithm>

InputProcessor::InputProcessor() {
    lastActivityTime_ = std::chrono::steady_clock::now();
}

InputProcessor::~InputProcessor() {
    ShutdownViGEm();
}

bool InputProcessor::InitViGEm() {
    if (vigemConnected_) return true;

    vigemClient_ = vigem_alloc();
    if (!vigemClient_) {
        vigemErrorCode_ = 1;
        return false;
    }

    if (!VIGEM_SUCCESS(vigem_connect(vigemClient_))) {
        vigem_free(vigemClient_);
        vigemClient_ = nullptr;
        vigemErrorCode_ = 2;
        return false;
    }

    x360Target_ = vigem_target_x360_alloc();
    if (!VIGEM_SUCCESS(vigem_target_add(vigemClient_, x360Target_))) {
        vigem_target_free(x360Target_);
        vigem_disconnect(vigemClient_);
        vigem_free(vigemClient_);
        x360Target_ = nullptr;
        vigemClient_ = nullptr;
        vigemErrorCode_ = 3;
        return false;
    }

    vigem_target_x360_register_notification(vigemClient_, x360Target_, &ViGEmNotificationCallback, this);
    vigemConnected_ = true;
    vigemErrorCode_ = 0;
    return true;
}

void InputProcessor::ShutdownViGEm() {
    if (vigemClient_) {
        if (x360Target_) {
            vigem_target_x360_unregister_notification(x360Target_);
            vigem_target_remove(vigemClient_, x360Target_);
            vigem_target_free(x360Target_);
            x360Target_ = nullptr;
        }
        vigem_disconnect(vigemClient_);
        vigem_free(vigemClient_);
        vigemClient_ = nullptr;
    }
    vigemConnected_ = false;
}

void InputProcessor::EnableValveFullMode(bool resetConfirmation) {
    if (resetConfirmation) {
        valveFullModeConfirmed_ = false;
        valveRetryTimer_ = 0.0f;
    }
    bool wasConfirmed = valveFullModeConfirmed_;
    if (ValveHid::EnableFullMode(currentGamepad_)) {
        valveFullModeConfirmed_ = true;
        if (currentGamepad_) {
            SDL_SetGamepadSensorEnabled(currentGamepad_, SDL_SENSOR_GYRO, true);
        }
        if (!wasConfirmed) {
            PlayStartupChime();
        }
    }
}

void InputProcessor::PlayStartupChime() {
    chimeQueue_.clear();
    chimeWaitTimer_ = 0.0f;

    switch (config.startupChime) {
        case StartupChimeType::None:
            break;
        case StartupChimeType::SteamClassic:
            chimeQueue_ = {
                { 523, 85, 0.10f }, { 659, 85, 0.10f }, { 784, 85, 0.10f },
                { 1046, 130, 0.15f }, { 784, 85, 0.10f }, { 1046, 220, 0.24f }
            };
            break;
        case StartupChimeType::ValveSoft:
            chimeQueue_ = {
                { 220, 140, 0.16f }, { 262, 110, 0.13f }, { 294, 180, 0.21f },
                { 220, 140, 0.16f }, { 165, 280, 0.30f }
            };
            break;
        case StartupChimeType::MarioCoin:
            chimeQueue_ = {
                { 659, 80, 0.10f }, { 659, 80, 0.16f }, { 659, 80, 0.16f },
                { 523, 80, 0.10f }, { 659, 95, 0.18f }, { 784, 150, 0.28f },
                { 392, 150, 0.26f }, { 523, 120, 0.18f }, { 392, 120, 0.18f },
                { 330, 120, 0.18f }, { 440, 100, 0.13f }, { 494, 100, 0.13f },
                { 466, 80, 0.10f }, { 440, 140, 0.16f }
            };
            break;
        case StartupChimeType::SilentHill1Radio:
            chimeQueue_ = {
                { 165, 70, 0.08f }, { 155, 85, 0.10f }, { 175, 65, 0.08f }, { 147, 110, 0.13f },
                { 165, 70, 0.08f }, { 155, 85, 0.10f }, { 185, 65, 0.08f }, { 139, 120, 0.14f },
                { 165, 70, 0.08f }, { 147, 90, 0.11f }, { 131, 180, 0.20f }
            };
            break;
        case StartupChimeType::HalfLifeHEV:
            chimeQueue_ = {
                { 349, 75, 0.09f }, { 440, 75, 0.09f }, { 523, 75, 0.09f }, { 698, 130, 0.15f },
                { 523, 75, 0.09f }, { 698, 75, 0.09f }, { 880, 140, 0.16f }, { 1046, 200, 0.22f }
            };
            break;
        case StartupChimeType::ZeldaSecret:
            chimeQueue_ = {
                { 784, 75, 0.09f }, { 740, 75, 0.09f }, { 622, 75, 0.09f }, { 440, 75, 0.09f },
                { 415, 75, 0.09f }, { 659, 75, 0.09f }, { 831, 75, 0.09f }, { 1046, 220, 0.24f }
            };
            break;
        case StartupChimeType::PortalChime:
            chimeQueue_ = {
                { 587, 95, 0.11f }, { 659, 95, 0.11f }, { 440, 140, 0.16f },
                { 440, 95, 0.11f }, { 587, 95, 0.11f }, { 659, 95, 0.11f },
                { 740, 95, 0.11f }, { 659, 95, 0.11f }, { 587, 180, 0.20f }
            };
            break;
        case StartupChimeType::DoomE1M1:
            chimeQueue_ = {
                { 330, 65, 0.08f }, { 330, 65, 0.08f }, { 659, 75, 0.09f },
                { 330, 65, 0.08f }, { 330, 65, 0.08f }, { 587, 75, 0.09f },
                { 330, 65, 0.08f }, { 330, 65, 0.08f }, { 523, 75, 0.09f },
                { 330, 65, 0.08f }, { 330, 65, 0.08f }, { 466, 75, 0.09f },
                { 330, 65, 0.08f }, { 330, 65, 0.08f }, { 494, 75, 0.09f }, { 523, 160, 0.18f }
            };
            break;
        case StartupChimeType::SonicRing:
            chimeQueue_ = {
                { 659, 75, 0.09f }, { 784, 75, 0.09f }, { 659, 75, 0.09f }, { 523, 75, 0.09f },
                { 587, 75, 0.09f }, { 784, 110, 0.13f }, { 988, 75, 0.09f }, { 1319, 220, 0.24f }
            };
            break;
        case StartupChimeType::TetrisTheme:
            chimeQueue_ = {
                { 659, 110, 0.13f }, { 494, 65, 0.08f }, { 523, 65, 0.08f }, { 587, 110, 0.13f },
                { 523, 65, 0.08f }, { 494, 65, 0.08f }, { 440, 110, 0.13f }, { 440, 65, 0.08f },
                { 523, 65, 0.08f }, { 659, 110, 0.13f }, { 587, 65, 0.08f }, { 523, 65, 0.08f },
                { 494, 140, 0.16f }, { 523, 65, 0.08f }, { 587, 110, 0.13f }, { 659, 110, 0.13f },
                { 523, 110, 0.13f }, { 440, 110, 0.13f }, { 440, 180, 0.20f }
            };
            break;
        case StartupChimeType::StarWarsMarch:
            chimeQueue_ = {
                { 440, 130, 0.15f }, { 440, 130, 0.15f }, { 440, 130, 0.15f },
                { 349, 95, 0.11f }, { 523, 55, 0.07f }, { 440, 130, 0.15f },
                { 349, 95, 0.11f }, { 523, 55, 0.07f }, { 440, 210, 0.24f },
                { 659, 130, 0.15f }, { 659, 130, 0.15f }, { 659, 130, 0.15f },
                { 698, 95, 0.11f }, { 523, 55, 0.07f }, { 415, 130, 0.15f },
                { 349, 95, 0.11f }, { 523, 55, 0.07f }, { 440, 220, 0.24f }
            };
            break;
        case StartupChimeType::MetalGearAlert:
            chimeQueue_ = {
                { 880, 55, 0.07f }, { 1175, 55, 0.07f }, { 1568, 160, 0.20f },
                { 659, 75, 0.09f }, { 587, 75, 0.09f }, { 659, 75, 0.09f },
                { 784, 75, 0.09f }, { 659, 75, 0.09f }, { 587, 75, 0.09f }, { 494, 180, 0.20f }
            };
            break;
        case StartupChimeType::GearsOfWar:
            chimeQueue_ = {
                { 349, 110, 0.13f }, { 440, 110, 0.13f }, { 392, 110, 0.13f },
                { 330, 130, 0.15f }, { 294, 110, 0.13f }, { 262, 160, 0.19f },
                { 349, 110, 0.13f }, { 440, 110, 0.13f }, { 392, 110, 0.13f },
                { 330, 130, 0.15f }, { 294, 110, 0.13f }, { 330, 110, 0.13f }, { 294, 220, 0.24f }
            };
            break;
        case StartupChimeType::SkyrimDovahkiin:
            chimeQueue_ = {
                { 294, 80, 0.10f }, { 330, 80, 0.10f }, { 349, 150, 0.17f },
                { 349, 80, 0.10f }, { 392, 80, 0.10f }, { 440, 150, 0.17f },
                { 440, 80, 0.10f }, { 523, 80, 0.10f }, { 494, 110, 0.13f },
                { 440, 110, 0.13f }, { 392, 110, 0.13f }, { 349, 110, 0.13f }, { 294, 220, 0.24f }
            };
            break;
        case StartupChimeType::Witcher3Lelele:
            chimeQueue_ = {
                { 440, 75, 0.09f }, { 523, 75, 0.09f }, { 494, 75, 0.09f }, { 440, 75, 0.09f },
                { 392, 75, 0.09f }, { 440, 75, 0.09f }, { 523, 75, 0.09f }, { 659, 130, 0.15f },
                { 587, 75, 0.09f }, { 523, 75, 0.09f }, { 494, 75, 0.09f }, { 440, 75, 0.09f },
                { 392, 75, 0.09f }, { 330, 75, 0.09f }, { 440, 190, 0.21f }
            };
            break;
        case StartupChimeType::UndertaleMegalovania:
            chimeQueue_ = {
                { 294, 65, 0.08f }, { 294, 65, 0.08f }, { 587, 110, 0.13f }, { 440, 140, 0.16f },
                { 415, 110, 0.13f }, { 392, 110, 0.13f }, { 349, 110, 0.13f },
                { 294, 70, 0.09f }, { 349, 70, 0.09f }, { 392, 70, 0.09f },
                { 262, 65, 0.08f }, { 262, 65, 0.08f }, { 587, 110, 0.13f }, { 440, 140, 0.16f },
                { 415, 110, 0.13f }, { 392, 110, 0.13f }, { 349, 110, 0.13f },
                { 294, 70, 0.09f }, { 349, 70, 0.09f }, { 392, 130, 0.15f }
            };
            break;
        case StartupChimeType::HaloTheme:
            chimeQueue_ = {
                { 330, 160, 0.18f }, { 370, 110, 0.13f }, { 392, 160, 0.18f }, { 370, 110, 0.13f },
                { 440, 160, 0.18f }, { 392, 110, 0.13f }, { 330, 200, 0.22f },
                { 494, 160, 0.18f }, { 523, 110, 0.13f }, { 494, 110, 0.13f }, { 440, 110, 0.13f },
                { 392, 160, 0.18f }, { 370, 110, 0.13f }, { 330, 220, 0.24f }
            };
            break;
        case StartupChimeType::Cyberpunk2077:
            chimeQueue_ = {
                { 330, 80, 0.10f }, { 330, 80, 0.10f }, { 392, 80, 0.10f }, { 330, 80, 0.10f },
                { 494, 100, 0.12f }, { 440, 100, 0.12f }, { 330, 140, 0.16f },
                { 330, 80, 0.10f }, { 330, 80, 0.10f }, { 392, 80, 0.10f }, { 330, 80, 0.10f },
                { 587, 100, 0.12f }, { 523, 100, 0.12f }, { 494, 180, 0.20f }
            };
            break;
        case StartupChimeType::PacManStart:
            chimeQueue_ = {
                { 494, 65, 0.08f }, { 988, 65, 0.08f }, { 740, 65, 0.08f }, { 622, 65, 0.08f },
                { 988, 50, 0.06f }, { 740, 85, 0.10f }, { 622, 130, 0.15f },
                { 523, 65, 0.08f }, { 1046, 65, 0.08f }, { 784, 65, 0.08f }, { 659, 65, 0.08f },
                { 1046, 50, 0.06f }, { 784, 85, 0.10f }, { 659, 130, 0.15f },
                { 622, 65, 0.08f }, { 659, 65, 0.08f }, { 698, 65, 0.08f }, { 784, 150, 0.17f }
            };
            break;
        case StartupChimeType::GtaSanAndreas:
            chimeQueue_ = {
                { 392, 95, 0.11f }, { 494, 95, 0.11f }, { 587, 140, 0.16f },
                { 523, 85, 0.10f }, { 494, 85, 0.10f }, { 440, 85, 0.10f }, { 392, 150, 0.17f },
                { 392, 85, 0.10f }, { 440, 85, 0.10f }, { 494, 120, 0.14f },
                { 440, 85, 0.10f }, { 392, 85, 0.10f }, { 330, 85, 0.10f }, { 294, 180, 0.20f }
            };
            break;
        case StartupChimeType::MortalKombat:
            chimeQueue_ = {
                { 440, 70, 0.09f }, { 440, 70, 0.09f }, { 523, 70, 0.09f }, { 440, 70, 0.09f },
                { 587, 70, 0.09f }, { 440, 70, 0.09f }, { 659, 70, 0.09f }, { 587, 70, 0.09f },
                { 523, 70, 0.09f }, { 523, 70, 0.09f }, { 659, 70, 0.09f }, { 523, 70, 0.09f },
                { 784, 70, 0.09f }, { 523, 70, 0.09f }, { 659, 70, 0.09f }, { 523, 140, 0.16f }
            };
            break;
        case StartupChimeType::MorrowindTheme:
            chimeQueue_ = {
                { 262, 130, 0.15f }, { 294, 130, 0.15f }, { 311, 180, 0.20f },
                { 311, 130, 0.15f }, { 349, 130, 0.15f }, { 392, 180, 0.20f },
                { 392, 130, 0.15f }, { 466, 130, 0.15f }, { 415, 130, 0.15f },
                { 392, 130, 0.15f }, { 349, 130, 0.15f }, { 311, 130, 0.15f }, { 294, 210, 0.23f }
            };
            break;
        case StartupChimeType::GodOfWar:
            chimeQueue_ = {
                { 392, 160, 0.18f }, { 466, 100, 0.12f }, { 523, 160, 0.18f },
                { 392, 160, 0.18f }, { 349, 100, 0.12f }, { 294, 180, 0.20f },
                { 392, 160, 0.18f }, { 466, 100, 0.12f }, { 587, 160, 0.18f },
                { 523, 110, 0.13f }, { 466, 110, 0.13f }, { 392, 220, 0.24f }
            };
            break;
        case StartupChimeType::LastOfUs:
            chimeQueue_ = {
                { 330, 105, 0.12f }, { 494, 105, 0.12f }, { 523, 105, 0.12f },
                { 494, 105, 0.12f }, { 392, 105, 0.12f }, { 330, 150, 0.17f },
                { 330, 105, 0.12f }, { 494, 105, 0.12f }, { 587, 105, 0.12f },
                { 523, 105, 0.12f }, { 494, 105, 0.12f }, { 392, 105, 0.12f }, { 494, 210, 0.23f }
            };
            break;
        case StartupChimeType::MinecraftSweden:
            chimeQueue_ = {
                { 392, 150, 0.17f }, { 330, 150, 0.17f }, { 294, 150, 0.17f }, { 262, 170, 0.19f },
                { 330, 150, 0.17f }, { 392, 150, 0.17f }, { 494, 150, 0.17f }, { 440, 170, 0.19f },
                { 392, 150, 0.17f }, { 330, 150, 0.17f }, { 262, 220, 0.24f }
            };
            break;
        case StartupChimeType::CounterStrikeBomb:
            chimeQueue_ = {
                { 740, 55, 0.07f }, { 831, 55, 0.07f }, { 740, 55, 0.07f }, { 880, 55, 0.07f },
                { 740, 55, 0.07f }, { 988, 95, 0.11f },
                { 1046, 50, 0.11f }, { 1046, 50, 0.09f }, { 1046, 50, 0.08f },
                { 1046, 50, 0.07f }, { 1046, 50, 0.06f }, { 1046, 150, 0.17f }
            };
            break;
        case StartupChimeType::StreetFighterGuile:
            chimeQueue_ = {
                { 622, 95, 0.11f }, { 622, 65, 0.08f }, { 587, 95, 0.11f }, { 587, 65, 0.08f },
                { 622, 150, 0.17f }, { 587, 130, 0.15f },
                { 622, 95, 0.11f }, { 622, 65, 0.08f }, { 587, 95, 0.11f }, { 587, 65, 0.08f },
                { 622, 95, 0.11f }, { 698, 95, 0.11f }, { 622, 95, 0.11f }, { 587, 160, 0.18f }
            };
            break;
        case StartupChimeType::CastlevaniaTheme:
            chimeQueue_ = {
                { 440, 80, 0.10f }, { 523, 80, 0.10f }, { 494, 80, 0.10f }, { 440, 80, 0.10f },
                { 659, 120, 0.14f }, { 587, 120, 0.14f }, { 523, 80, 0.10f }, { 494, 80, 0.10f },
                { 440, 80, 0.10f }, { 415, 80, 0.10f }, { 440, 80, 0.10f }, { 494, 80, 0.10f },
                { 523, 80, 0.10f }, { 440, 170, 0.19f }
            };
            break;
        case StartupChimeType::HarryPotter:
            chimeQueue_ = {
                { 494, 95, 0.11f }, { 659, 140, 0.16f }, { 784, 75, 0.09f }, { 740, 95, 0.11f },
                { 659, 160, 0.18f }, { 988, 95, 0.11f }, { 880, 190, 0.21f }, { 740, 190, 0.21f },
                { 659, 140, 0.16f }, { 784, 75, 0.09f }, { 740, 95, 0.11f }, { 622, 160, 0.18f },
                { 698, 95, 0.11f }, { 494, 220, 0.24f }
            };
            break;
        case StartupChimeType::GameOfThrones:
            chimeQueue_ = {
                { 392, 130, 0.15f }, { 262, 130, 0.15f }, { 311, 75, 0.09f }, { 349, 75, 0.09f },
                { 392, 130, 0.15f }, { 262, 130, 0.15f }, { 311, 75, 0.09f }, { 349, 75, 0.09f },
                { 294, 180, 0.21f },
                { 349, 130, 0.15f }, { 233, 130, 0.15f }, { 294, 75, 0.09f }, { 311, 75, 0.09f },
                { 349, 130, 0.15f }, { 233, 130, 0.15f }, { 294, 75, 0.09f }, { 311, 75, 0.09f },
                { 262, 210, 0.23f }
            };
            break;
        case StartupChimeType::XFilesTheme:
            chimeQueue_ = {
                { 440, 110, 0.13f }, { 659, 110, 0.13f }, { 587, 110, 0.13f },
                { 659, 110, 0.13f }, { 784, 110, 0.13f }, { 659, 210, 0.23f },
                { 440, 110, 0.13f }, { 659, 110, 0.13f }, { 587, 110, 0.13f },
                { 659, 110, 0.13f }, { 740, 110, 0.13f }, { 587, 220, 0.24f }
            };
            break;
        case StartupChimeType::PiratesCaribbean:
            chimeQueue_ = {
                { 294, 75, 0.09f }, { 349, 75, 0.09f }, { 440, 110, 0.13f }, { 440, 110, 0.13f },
                { 440, 75, 0.09f }, { 494, 75, 0.09f }, { 523, 110, 0.13f }, { 523, 110, 0.13f },
                { 523, 75, 0.09f }, { 587, 75, 0.09f }, { 494, 110, 0.13f }, { 494, 110, 0.13f },
                { 440, 75, 0.09f }, { 392, 75, 0.09f }, { 392, 75, 0.09f }, { 440, 200, 0.22f }
            };
            break;
        case StartupChimeType::Terminator2:
            chimeQueue_ = {
                { 294, 90, 0.11f }, { 330, 90, 0.11f }, { 349, 150, 0.17f },
                { 330, 110, 0.13f }, { 262, 150, 0.17f }, { 196, 210, 0.23f },
                { 294, 90, 0.11f }, { 330, 90, 0.11f }, { 349, 150, 0.17f },
                { 330, 110, 0.13f }, { 262, 150, 0.17f }, { 392, 230, 0.25f }
            };
            break;
        case StartupChimeType::StrangerThings:
            chimeQueue_ = {
                { 262, 70, 0.08f }, { 330, 70, 0.08f }, { 392, 70, 0.08f }, { 494, 70, 0.08f },
                { 523, 70, 0.08f }, { 494, 70, 0.08f }, { 392, 70, 0.08f }, { 330, 70, 0.08f },
                { 262, 70, 0.08f }, { 330, 70, 0.08f }, { 392, 70, 0.08f }, { 494, 70, 0.08f },
                { 523, 70, 0.08f }, { 494, 70, 0.08f }, { 392, 70, 0.08f }, { 330, 140, 0.16f }
            };
            break;
                case StartupChimeType::MissionImpossible:
            chimeQueue_ = {
                { 587, 95, 0.11f }, { 587, 95, 0.11f }, { 698, 70, 0.08f }, { 784, 70, 0.08f },
                { 587, 95, 0.11f }, { 587, 95, 0.11f }, { 523, 70, 0.08f }, { 554, 70, 0.08f },
                { 587, 95, 0.11f }, { 587, 95, 0.11f }, { 698, 70, 0.08f }, { 784, 70, 0.08f },
                { 880, 140, 0.16f }, { 784, 140, 0.16f }, { 698, 180, 0.20f }
            };
            break;
        case StartupChimeType::Mandalorian:
            chimeQueue_ = {
                { 294, 105, 0.12f }, { 440, 105, 0.12f }, { 523, 105, 0.12f },
                { 494, 105, 0.12f }, { 440, 105, 0.12f }, { 392, 160, 0.18f },
                { 294, 105, 0.12f }, { 440, 105, 0.12f }, { 587, 105, 0.12f },
                { 523, 105, 0.12f }, { 494, 105, 0.12f }, { 440, 210, 0.23f }
            };
            break;
        case StartupChimeType::Interstellar:
            chimeQueue_ = {
                { 440, 130, 0.15f }, { 659, 160, 0.18f }, { 440, 130, 0.15f }, { 659, 160, 0.18f },
                { 494, 130, 0.15f }, { 659, 160, 0.18f }, { 523, 130, 0.15f }, { 659, 160, 0.18f },
                { 587, 130, 0.15f }, { 659, 220, 0.24f }
            };
            break;
        case StartupChimeType::BackToTheFuture:
            chimeQueue_ = {
                { 392, 130, 0.15f }, { 262, 130, 0.15f }, { 392, 160, 0.18f },
                { 494, 75, 0.09f }, { 523, 75, 0.09f }, { 494, 75, 0.09f }, { 440, 150, 0.17f },
                { 392, 110, 0.13f }, { 440, 110, 0.13f }, { 494, 110, 0.13f }, { 523, 210, 0.23f }
            };
            break;
        case StartupChimeType::PinkPanther:
            chimeQueue_ = {
                { 311, 75, 0.09f }, { 330, 140, 0.16f }, { 370, 75, 0.09f }, { 392, 140, 0.16f },
                { 311, 75, 0.09f }, { 330, 110, 0.13f }, { 370, 75, 0.09f }, { 392, 110, 0.13f },
                { 523, 95, 0.11f }, { 494, 140, 0.16f }, { 330, 75, 0.09f }, { 392, 110, 0.13f },
                { 494, 95, 0.11f }, { 466, 200, 0.22f }
            };
            break;
        case StartupChimeType::NokiaRingtone:
            chimeQueue_ = {
                { 659, 80, 0.10f }, { 587, 80, 0.10f }, { 370, 140, 0.16f }, { 415, 140, 0.16f },
                { 554, 80, 0.10f }, { 494, 80, 0.10f }, { 294, 140, 0.16f }, { 330, 140, 0.16f },
                { 494, 80, 0.10f }, { 440, 80, 0.10f }, { 277, 140, 0.16f }, { 330, 140, 0.16f },
                { 440, 220, 0.24f }
            };
            break;
        case StartupChimeType::EvangelionOp:
            chimeQueue_ = {
                { 523, 120, 0.14f }, { 622, 120, 0.14f }, { 698, 90, 0.11f },
                { 622, 90, 0.11f }, { 698, 90, 0.11f }, { 698, 90, 0.11f },
                { 932, 90, 0.11f }, { 831, 90, 0.11f }, { 784, 75, 0.09f },
                { 698, 75, 0.09f }, { 784, 150, 0.17f },
                { 784, 120, 0.14f }, { 932, 120, 0.14f }, { 1046, 90, 0.11f },
                { 698, 90, 0.11f }, { 622, 90, 0.11f }, { 932, 90, 0.11f },
                { 932, 90, 0.11f }, { 784, 90, 0.11f }, { 932, 90, 0.11f }, { 932, 200, 0.22f }
            };
            break;
        case StartupChimeType::NarutoTheme:
            chimeQueue_ = {
                { 587, 120, 0.14f }, { 659, 85, 0.10f }, { 698, 85, 0.10f },
                { 880, 140, 0.16f }, { 784, 110, 0.13f }, { 659, 160, 0.18f },
                { 587, 120, 0.14f }, { 659, 85, 0.10f }, { 698, 85, 0.10f },
                { 784, 140, 0.16f }, { 659, 110, 0.13f }, { 587, 200, 0.22f }
            };
            break;
        case StartupChimeType::AttackOnTitan:
            chimeQueue_ = {
                { 523, 75, 0.09f }, { 587, 75, 0.09f }, { 622, 110, 0.13f },
                { 587, 75, 0.09f }, { 523, 75, 0.09f }, { 466, 110, 0.13f },
                { 523, 85, 0.10f }, { 784, 170, 0.19f },
                { 698, 75, 0.09f }, { 622, 75, 0.09f }, { 587, 75, 0.09f },
                { 622, 110, 0.13f }, { 587, 75, 0.09f }, { 523, 180, 0.20f }
            };
            break;
        case StartupChimeType::JoJoGiorno:
            chimeQueue_ = {
                { 740, 120, 0.14f }, { 587, 120, 0.14f }, { 587, 70, 0.09f },
                { 659, 70, 0.09f }, { 698, 100, 0.12f }, { 659, 100, 0.12f },
                { 587, 100, 0.12f }, { 554, 100, 0.12f }, { 587, 85, 0.10f },
                { 659, 110, 0.13f }, { 740, 120, 0.14f }, { 1175, 160, 0.18f }
            };
            break;
        case StartupChimeType::DeathNoteL:
            chimeQueue_ = {
                { 659, 80, 0.10f }, { 784, 80, 0.10f }, { 659, 80, 0.10f },
                { 740, 80, 0.10f }, { 587, 80, 0.10f }, { 659, 80, 0.10f },
                { 494, 80, 0.10f }, { 523, 130, 0.15f },
                { 659, 80, 0.10f }, { 784, 80, 0.10f }, { 659, 80, 0.10f },
                { 740, 80, 0.10f }, { 587, 80, 0.10f }, { 659, 80, 0.10f },
                { 494, 80, 0.10f }, { 440, 170, 0.19f }
            };
            break;
        case StartupChimeType::CowboyBebopTank:
            chimeQueue_ = {
                { 294, 70, 0.09f }, { 349, 70, 0.09f }, { 392, 70, 0.09f },
                { 415, 70, 0.09f }, { 392, 70, 0.09f }, { 349, 70, 0.09f }, { 294, 140, 0.16f },
                { 294, 70, 0.09f }, { 349, 70, 0.09f }, { 392, 70, 0.09f },
                { 415, 70, 0.09f }, { 466, 70, 0.09f }, { 523, 70, 0.09f }, { 587, 180, 0.20f }
            };
            break;
        case StartupChimeType::PokemonTheme:
            chimeQueue_ = {
                { 440, 95, 0.11f }, { 440, 95, 0.11f }, { 440, 130, 0.15f },
                { 392, 85, 0.10f }, { 330, 150, 0.17f }, { 262, 110, 0.13f },
                { 440, 130, 0.15f }, { 440, 95, 0.11f }, { 392, 95, 0.11f },
                { 349, 95, 0.11f }, { 392, 200, 0.22f }
            };
            break;
        case StartupChimeType::DemonSlayerGurenge:
            chimeQueue_ = {
                { 659, 85, 0.10f }, { 740, 85, 0.10f }, { 784, 120, 0.14f },
                { 740, 85, 0.10f }, { 659, 85, 0.10f }, { 587, 120, 0.14f },
                { 659, 130, 0.15f }, { 740, 85, 0.10f }, { 784, 85, 0.10f },
                { 988, 120, 0.14f }, { 880, 85, 0.10f }, { 784, 180, 0.20f }
            };
            break;
        case StartupChimeType::TokyoGhoulUnravel:
            chimeQueue_ = {
                { 932, 95, 0.11f }, { 1046, 110, 0.13f }, { 932, 95, 0.11f },
                { 831, 95, 0.11f }, { 784, 110, 0.13f }, { 831, 95, 0.11f },
                { 698, 150, 0.17f }, { 698, 95, 0.11f }, { 784, 95, 0.11f },
                { 831, 95, 0.11f }, { 932, 95, 0.11f }, { 784, 200, 0.22f }
            };
            break;
        case StartupChimeType::ResidentEvilSave:
            chimeQueue_ = {
                { 330, 95, 0.11f }, { 392, 95, 0.11f }, { 494, 95, 0.11f }, { 659, 130, 0.15f },
                { 587, 95, 0.11f }, { 494, 95, 0.11f }, { 392, 140, 0.16f },
                { 523, 95, 0.11f }, { 659, 95, 0.11f }, { 784, 95, 0.11f }, { 988, 130, 0.15f },
                { 880, 95, 0.11f }, { 784, 95, 0.11f }, { 659, 220, 0.24f }
            };
            break;
        case StartupChimeType::ResidentEvil2RPD:
            chimeQueue_ = {
                { 440, 120, 0.14f }, { 523, 120, 0.14f }, { 494, 120, 0.14f }, { 392, 140, 0.16f },
                { 440, 180, 0.21f },
                { 440, 120, 0.14f }, { 523, 120, 0.14f }, { 494, 120, 0.14f }, { 659, 140, 0.16f },
                { 587, 120, 0.14f }, { 523, 120, 0.14f }, { 494, 220, 0.24f }
            };
            break;
        case StartupChimeType::ResidentEvil4Serenity:
            chimeQueue_ = {
                { 294, 100, 0.12f }, { 440, 100, 0.12f }, { 523, 100, 0.12f },
                { 494, 100, 0.12f }, { 392, 100, 0.12f }, { 440, 160, 0.19f },
                { 294, 100, 0.12f }, { 440, 100, 0.12f }, { 587, 110, 0.13f },
                { 523, 100, 0.12f }, { 494, 100, 0.12f }, { 440, 100, 0.12f },
                { 392, 100, 0.12f }, { 440, 220, 0.24f }
            };
            break;
    }
}

void InputProcessor::PowerOffController() {
    ValveHid::PowerOffController(currentGamepad_);
}

void InputProcessor::SetMode(AppMode mode, bool silent) {
    if (config.currentMode == mode) return;
    config.currentMode = mode;
    mouseAccumX_ = mouseAccumY_ = scrollAccumY_ = 0.0f;
    config.Save();

    if (currentGamepad_ && mode == AppMode::Game) {
        ValveHid::EnableFullMode(currentGamepad_);
    }

    if (!silent) {
        showModeOsdRequested = true;
        ValveHid::TriggerHaptic(currentGamepad_, 0, 260, 2);
        ValveHid::TriggerHaptic(currentGamepad_, 1, 260, 2);
    }

    if (config.currentMode == AppMode::Desktop && vigemConnected_) {
        XUSB_REPORT emptyReport{};
        vigem_target_x360_update(vigemClient_, x360Target_, emptyReport);
    }
}

void InputProcessor::ToggleMode() {
    SetMode(config.currentMode == AppMode::Desktop ? AppMode::Game : AppMode::Desktop, false);
}

void CALLBACK InputProcessor::ViGEmNotificationCallback(
    PVIGEM_CLIENT, PVIGEM_TARGET,
    UCHAR LargeMotor, UCHAR SmallMotor, UCHAR, LPVOID UserData) {
    auto* self = static_cast<InputProcessor*>(UserData);
    if (!self || !self->currentGamepad_ || !self->config.enableRumble) return;

    float scale = std::clamp(self->config.rumbleStrength, 0.0f, 1.0f);
    Uint16 lowFreq  = static_cast<Uint16>((LargeMotor / 255.0f) * 65535.0f * scale);
    Uint16 highFreq = static_cast<Uint16>((SmallMotor / 255.0f) * 65535.0f * scale);
    SDL_RumbleGamepad(self->currentGamepad_, lowFreq, highFreq, 150);
}

void InputProcessor::ExecuteChordAction(ChordAction action) {
    switch (action) {
        case ChordAction::None:
            break;
        case ChordAction::PowerOffController:
            PowerOffController();
            break;
        case ChordAction::ToggleProfile:
            ToggleMode();
            break;
        case ChordAction::OnScreenKeyboard:
            OpenOnScreenKeyboard();
            break;
        case ChordAction::Screenshot:
            TakeSystemScreenshot();
            break;
        case ChordAction::AltTab:
            SendKeyCombo(VK_MENU, 0, VK_TAB);
            break;
        case ChordAction::TaskManager:
            SendKeyCombo(VK_CONTROL, VK_SHIFT, VK_ESCAPE);
            break;
        case ChordAction::RestartUsbDongle:
            ValveHid::RestartValveUsbTree();
            break;
    }
}

void InputProcessor::HandleSteamChords(SDL_Gamepad* gamepad, float dt) {
    (void)dt;
    bool guidePressed = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_GUIDE);
    SDL_Joystick* joy = SDL_GetGamepadJoystick(gamepad);
    bool qamPressed = joy ? SDL_GetJoystickButton(joy, 11) : false;

    if (qamPressed && !prevQamBtn_) {
        ToggleMode();
    }
    prevQamBtn_ = qamPressed;

    if (guidePressed) {
        if (!prevGuideBtn_) {
            chordExecuted_ = false;
            for (bool& m : prevChordMask_) m = false;
        }

        if (config.enableSteamChords) {
            bool btnY  = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH);
            bool btnB  = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST);
            bool btnX  = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST);
            bool btnRB = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
            bool btnLB = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);

            struct ChordItem { bool pressed; ChordAction act; };
            ChordItem items[5] = {
                { btnY,  config.chordSteamY  },
                { btnB,  config.chordSteamB  },
                { btnX,  config.chordSteamX  },
                { btnRB, config.chordSteamRB },
                { btnLB, config.chordSteamLB }
            };

            for (int i = 0; i < 5; ++i) {
                if (items[i].pressed && !prevChordMask_[i]) {
                    chordExecuted_ = true;
                    ExecuteChordAction(items[i].act);
                }
                prevChordMask_[i] = items[i].pressed;
            }
        }
    } else if (prevGuideBtn_) {
        if (!chordExecuted_) {
            toggleOverlayRequested = true;
        }
    }

    prevGuideBtn_ = guidePressed;
}

void InputProcessor::ProcessFrame(SDL_Gamepad* gamepad, float dt) {
    currentGamepad_ = gamepad;

    if (!chimeQueue_.empty()) {
        if (chimeWaitTimer_ > 0.0f) {
            chimeWaitTimer_ -= dt;
        } else {
            ChimeNote note = chimeQueue_.front();
            chimeQueue_.erase(chimeQueue_.begin());
            ValveHid::PlayControllerTone(gamepad, note.freqHz, note.durationMs);
            chimeWaitTimer_ = note.pauseAfterSec;
        }
    }

    valveRetryTimer_ += dt;
    if (!valveFullModeConfirmed_ && valveRetryTimer_ >= 0.4f) {
        valveRetryTimer_ = 0.0f;
        EnableValveFullMode(false);
    } else if (valveFullModeConfirmed_ && valveRetryTimer_ >= 2.5f) {
        // Раз в 2.5 секунды тихо обновляем настройки трекпадов без звука, чтобы прошивка не возвращала Lizard Mode
        valveRetryTimer_ = 0.0f;
        ValveHid::EnableFullMode(gamepad);
    }

    telemetry.leftStickX   = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;
    telemetry.leftStickY   = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
    telemetry.rightStickX  = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.0f;
    telemetry.rightStickY  = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.0f;
    telemetry.leftTrigger  = std::max(0.0f, SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f);
    telemetry.rightTrigger = std::max(0.0f, SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f);

    const auto& activeProf = config.ActiveProfile();
    bool leftActuated  = (telemetry.leftTrigger >= activeProf.leftTriggerThreshold);
    bool rightActuated = (telemetry.rightTrigger >= activeProf.rightTriggerThreshold);

    if (activeProf.triggerHaptics && config.enableTrackpadHaptics) {
        if (leftActuated && !prevLeftTrigActuated_) {
            ValveHid::TriggerHaptic(gamepad, 1, 240, 1);
        }
        if (rightActuated && !prevRightTrigActuated_) {
            ValveHid::TriggerHaptic(gamepad, 0, 240, 1);
        }
    }
    prevLeftTrigActuated_  = leftActuated;
    prevRightTrigActuated_ = rightActuated;

    float lp = 0.0f, rp = 0.0f;
    SDL_GetGamepadTouchpadFinger(gamepad, 0, 0, &telemetry.leftPadTouch, &telemetry.leftPadX, &telemetry.leftPadY, &lp);
    SDL_GetGamepadTouchpadFinger(gamepad, 1, 0, &telemetry.rightPadTouch, &telemetry.rightPadX, &telemetry.rightPadY, &rp);

    telemetry.leftStickTouch = false;
    telemetry.rightStickTouch = false;
    ValveHid::PollStickCapacitiveTouch(telemetry.leftStickTouch, telemetry.rightStickTouch);

    float gyro[3] = { 0.0f, 0.0f, 0.0f };
    if (SDL_GetGamepadSensorData(gamepad, SDL_SENSOR_GYRO, gyro, 3)) {
        telemetry.gyroPitch = gyro[0];
        telemetry.gyroYaw   = gyro[1];
        telemetry.gyroRoll  = gyro[2];
    }

    bool anyUserActivity = telemetry.leftPadTouch || telemetry.rightPadTouch ||
                           telemetry.leftStickTouch || telemetry.rightStickTouch ||
                           telemetry.leftTrigger > 0.1f || telemetry.rightTrigger > 0.1f ||
                           std::hypot(telemetry.leftStickX, telemetry.leftStickY) > 0.15f ||
                           std::hypot(telemetry.rightStickX, telemetry.rightStickY) > 0.15f;

    for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b) {
        if (SDL_GetGamepadButton(gamepad, static_cast<SDL_GamepadButton>(b))) {
            anyUserActivity = true;
            break;
        }
    }

    auto now = std::chrono::steady_clock::now();
    if (anyUserActivity) {
        lastActivityTime_ = now;
    } else if (config.autoSleepMinutes > 0) {
        auto idleSec = std::chrono::duration_cast<std::chrono::seconds>(now - lastActivityTime_).count();
        if (idleSec >= config.autoSleepMinutes * 60) {
            lastActivityTime_ = now;
            PowerOffController();
            return;
        }
    }

    HandleSteamChords(gamepad, dt);

    switch (activeProf.gyroActivation) {
        case GyroActivationMode::RightStickTouch:
            telemetry.gyroActive = telemetry.rightStickTouch;
            break;
        case GyroActivationMode::RightTrackpadTouch:
            telemetry.gyroActive = telemetry.rightPadTouch;
            break;
        case GyroActivationMode::LeftBumperHold:
            telemetry.gyroActive = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
            break;
        case GyroActivationMode::LeftTriggerHold:
            telemetry.gyroActive = (telemetry.leftTrigger >= activeProf.leftTriggerThreshold);
            break;
        case GyroActivationMode::AlwaysOn:
            telemetry.gyroActive = true;
            break;
    }

    if (config.currentMode == AppMode::Desktop) {
        UpdateDesktopMode(gamepad, dt);
    } else {
        UpdateGameMode(gamepad, dt);
    }

    UpdateBackPaddles(gamepad, activeProf);
}

void InputProcessor::UpdateDesktopMode(SDL_Gamepad* gamepad, float dt) {
    const auto& prof = config.desktop;

    if (telemetry.rightPadTouch) {
        if (prevRightTouch_) {
            smoothRightX_ = smoothRightX_ * 0.45f + telemetry.rightPadX * 0.55f;
            smoothRightY_ = smoothRightY_ * 0.45f + telemetry.rightPadY * 0.55f;

            float dx = (smoothRightX_ - prevRightX_) * prof.rightPadSens;
            float dy = (smoothRightY_ - prevRightY_) * prof.rightPadSens;
            float dist = std::hypot(smoothRightX_ - prevRightX_, smoothRightY_ - prevRightY_);

            if (dist > 0.0012f) {
                SendMouseMove(dx, dy);
                hapticAccumRight_ += dist;
                if (config.enableTrackpadHaptics && hapticAccumRight_ >= 0.032f) {
                    hapticAccumRight_ = 0.0f;
                    ValveHid::TriggerHaptic(gamepad, 0, 180, 1);
                }
            }
            prevRightX_ = smoothRightX_;
            prevRightY_ = smoothRightY_;
        } else {
            smoothRightX_ = prevRightX_ = telemetry.rightPadX;
            smoothRightY_ = prevRightY_ = telemetry.rightPadY;
            hapticAccumRight_ = 0.0f;
        }
        prevRightTouch_ = true;
    } else {
        prevRightTouch_ = false;
    }

    if (telemetry.leftPadTouch) {
        if (prevLeftTouch_) {
            float dy = (telemetry.leftPadY - prevLeftY_) * prof.leftPadSens;
            scrollAccumY_ -= dy;
            if (std::abs(scrollAccumY_) >= 15.0f) {
                int steps = static_cast<int>(scrollAccumY_ / 15.0f);
                SendMouseWheel(steps * 40);
                scrollAccumY_ -= steps * 15.0f;
                if (config.enableTrackpadHaptics) {
                    ValveHid::TriggerHaptic(gamepad, 1, 200, 1);
                }
            }
        }
        prevLeftY_ = telemetry.leftPadY;
        prevLeftTouch_ = true;
    } else {
        prevLeftTouch_ = false;
        scrollAccumY_ = 0.0f;
    }

    float lx = (std::abs(telemetry.leftStickX) > prof.leftStickDeadzone) ? telemetry.leftStickX : 0.0f;
    float ly = (std::abs(telemetry.leftStickY) > prof.leftStickDeadzone) ? telemetry.leftStickY : 0.0f;
    if (lx != 0.0f || ly != 0.0f) {
        SendMouseMove(lx * 950.0f * prof.stickSensitivity * dt, ly * 950.0f * prof.stickSensitivity * dt);
    }

    if (telemetry.gyroActive) {
        float dx = -telemetry.gyroYaw * prof.gyroSens;
        float dy = -telemetry.gyroPitch * prof.gyroSens * (prof.invertGyroY ? -1.0f : 1.0f);
        SendMouseMove(dx, dy);
    }

    static bool prevRB = false, prevLB = false, prevRT = false, prevLT = false, prevA = false, prevB = false;
    bool rb = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    bool lb = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    bool rt = (telemetry.rightTrigger >= prof.rightTriggerThreshold);
    bool lt = (telemetry.leftTrigger  >= prof.leftTriggerThreshold);
    bool btnA = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH);
    bool btnB = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST);

    bool lClick = rb || rt || btnA;
    bool prevLClick = prevRB || prevRT || prevA;
    if (lClick && !prevLClick) SendMouseClick(MOUSEEVENTF_LEFTDOWN, 0);
    if (!lClick && prevLClick) SendMouseClick(0, MOUSEEVENTF_LEFTUP);

    bool rClick = lb || lt || btnB;
    bool prevRClick = prevLB || prevLT || prevB;
    if (rClick && !prevRClick) SendMouseClick(MOUSEEVENTF_RIGHTDOWN, 0);
    if (!rClick && prevRClick) SendMouseClick(0, MOUSEEVENTF_RIGHTUP);

    prevRB = rb; prevLB = lb; prevRT = rt; prevLT = lt; prevA = btnA; prevB = btnB;
}

void InputProcessor::UpdateGameMode(SDL_Gamepad* gamepad, float dt) {
    if (!vigemConnected_) return;

    const auto& prof = config.game;
    XUSB_REPORT report{};

    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH))          report.wButtons |= XUSB_GAMEPAD_A;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST))           report.wButtons |= XUSB_GAMEPAD_B;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST))           report.wButtons |= XUSB_GAMEPAD_X;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH))          report.wButtons |= XUSB_GAMEPAD_Y;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))  report.wButtons |= XUSB_GAMEPAD_LEFT_SHOULDER;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) report.wButtons |= XUSB_GAMEPAD_RIGHT_SHOULDER;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_BACK))           report.wButtons |= XUSB_GAMEPAD_BACK;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_START))          report.wButtons |= XUSB_GAMEPAD_START;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_STICK))     report.wButtons |= XUSB_GAMEPAD_LEFT_THUMB;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_STICK))    report.wButtons |= XUSB_GAMEPAD_RIGHT_THUMB;

        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP))        report.wButtons |= XUSB_GAMEPAD_DPAD_UP;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN))      report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT))      report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT))     report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT;

    if (dpadRepeatCooldown_ > 0.0f) {
        dpadRepeatCooldown_ -= dt;
    }

    uint8_t curDpadMask = 0;
    if (!prof.disableLeftPadInGame && telemetry.leftPadTouch) {
        float nx = (telemetry.leftPadX - 0.5f) * 2.0f;
        float ny = (telemetry.leftPadY - 0.5f) * 2.0f;
        float dzEnter = prof.leftPadDeadzone;
        float dzExit  = prof.leftPadDeadzone * 0.72f;

        float thUp    = (prevLeftDpadMask_ & 0x01) ? dzExit : dzEnter;
        float thDown  = (prevLeftDpadMask_ & 0x02) ? dzExit : dzEnter;
        float thLeft  = (prevLeftDpadMask_ & 0x04) ? dzExit : dzEnter;
        float thRight = (prevLeftDpadMask_ & 0x08) ? dzExit : dzEnter;

        if (ny < -thUp)    { report.wButtons |= XUSB_GAMEPAD_DPAD_UP;    curDpadMask |= 0x01; }
        if (ny >  thDown)  { report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;  curDpadMask |= 0x02; }
        if (nx < -thLeft)  { report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;  curDpadMask |= 0x04; }
        if (nx >  thRight) { report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT; curDpadMask |= 0x08; }
    }

    uint8_t newlyPressedDpad = curDpadMask & ~prevLeftDpadMask_;
    if (newlyPressedDpad != 0) {
        if (newlyPressedDpad == lastDpadDir_ && dpadRepeatCooldown_ > 0.0f) {
            curDpadMask = prevLeftDpadMask_;
            report.wButtons &= ~(XUSB_GAMEPAD_DPAD_UP | XUSB_GAMEPAD_DPAD_DOWN | XUSB_GAMEPAD_DPAD_LEFT | XUSB_GAMEPAD_DPAD_RIGHT);
            if (curDpadMask & 0x01) report.wButtons |= XUSB_GAMEPAD_DPAD_UP;
            if (curDpadMask & 0x02) report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;
            if (curDpadMask & 0x04) report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;
            if (curDpadMask & 0x08) report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT;
        } else {
            lastDpadDir_ = newlyPressedDpad;
            dpadRepeatCooldown_ = 0.075f;
            if (config.enableTrackpadHaptics) {
                ValveHid::TriggerHaptic(gamepad, 1, 1350, 1);
            }
        }
    }
    prevLeftDpadMask_ = curDpadMask;

    auto mapTrigger = [&](float val, float thresh) -> BYTE {
        if (val < thresh) return 0;
        if (prof.hairTriggerMode) return 255;
        float norm = (val - thresh) / std::max(0.01f, 1.0f - thresh);
        return static_cast<BYTE>(std::clamp(norm * 255.0f, 0.0f, 255.0f));
    };
    report.bLeftTrigger  = mapTrigger(telemetry.leftTrigger, prof.leftTriggerThreshold);
    report.bRightTrigger = mapTrigger(telemetry.rightTrigger, prof.rightTriggerThreshold);

    auto applyStickDz = [&](float x, float y, float dz, float sens, float& outX, float& outY) {
        float mag = std::hypot(x, y);
        if (mag <= dz) {
            outX = 0.0f;
            outY = 0.0f;
            return;
        }
        float norm = std::clamp(((mag - dz) / (1.0f - dz)) * sens, 0.0f, 1.0f);
        outX = (x / mag) * norm * 32767.0f;
        outY = -(y / mag) * norm * 32767.0f;
    };

    float lxOut = 0.0f, lyOut = 0.0f;
    applyStickDz(telemetry.leftStickX, telemetry.leftStickY, prof.leftStickDeadzone, prof.stickSensitivity, lxOut, lyOut);
    report.sThumbLX = static_cast<SHORT>(std::clamp(lxOut, -32767.0f, 32767.0f));
    report.sThumbLY = static_cast<SHORT>(std::clamp(lyOut, -32767.0f, 32767.0f));

    float rxOut = 0.0f, ryOut = 0.0f;
    applyStickDz(telemetry.rightStickX, telemetry.rightStickY, prof.rightStickDeadzone, prof.stickSensitivity, rxOut, ryOut);

    if (prof.rightPadGameMode != GameAimOutputMode::Disabled && telemetry.rightPadTouch) {
        if (prevRightTouch_ && dt > 0.0001f) {
            smoothRightX_ = smoothRightX_ * 0.45f + telemetry.rightPadX * 0.55f;
            smoothRightY_ = smoothRightY_ * 0.45f + telemetry.rightPadY * 0.55f;

            float rawDx = smoothRightX_ - prevRightX_;
            float rawDy = prevRightY_ - smoothRightY_;
            float dist = std::hypot(rawDx, rawDy);

            if (dist > 0.0012f) {
                if (prof.rightPadGameMode == GameAimOutputMode::Mouse) {
                    float mdx = (smoothRightX_ - prevRightX_) * prof.rightPadSens;
                    float mdy = (smoothRightY_ - prevRightY_) * prof.rightPadSens;
                    SendMouseMove(mdx, mdy);
                } else {
                    float vx = rawDx / dt;
                    float vy = rawDy / dt;
                    float padStickX = vx * (prof.rightPadSens * 14.0f);
                    float padStickY = vy * (prof.rightPadSens * 14.0f);
                    float padMag = std::hypot(padStickX, padStickY);
                    if (padMag > 50.0f) {
                        float antiDeadzone = prof.gameStickDeadzone * 32767.0f;
                        float scale = (padMag + antiDeadzone) / padMag;
                        rxOut += padStickX * scale;
                        ryOut += padStickY * scale;
                    }
                }

                hapticAccumRight_ += dist;
                if (config.enableTrackpadHaptics && hapticAccumRight_ >= 0.032f) {
                    hapticAccumRight_ = 0.0f;
                    ValveHid::TriggerHaptic(gamepad, 0, 180, 1);
                }
            }
            prevRightX_ = smoothRightX_;
            prevRightY_ = smoothRightY_;
        } else {
            smoothRightX_ = prevRightX_ = telemetry.rightPadX;
            smoothRightY_ = prevRightY_ = telemetry.rightPadY;
            hapticAccumRight_ = 0.0f;
        }
        prevRightTouch_ = true;
    } else {
        prevRightTouch_ = false;
    }

    if (prof.gyroGameMode != GameAimOutputMode::Disabled && telemetry.gyroActive) {
        if (prof.gyroGameMode == GameAimOutputMode::Mouse) {
            float dx = -telemetry.gyroYaw * prof.gyroSens;
            float dy = -telemetry.gyroPitch * prof.gyroSens * (prof.invertGyroY ? -1.0f : 1.0f);
            SendMouseMove(dx, dy);
        } else {
            float gx = -telemetry.gyroYaw * (prof.gyroSens * 1200.0f);
            float gy =  telemetry.gyroPitch * (prof.gyroSens * 1200.0f) * (prof.invertGyroY ? -1.0f : 1.0f);
            float mag = std::hypot(gx, gy);
            if (mag > 45.0f) {
                float antiDeadzone = prof.gameStickDeadzone * 32767.0f;
                float scale = (mag + antiDeadzone) / mag;
                rxOut += gx * scale;
                ryOut += gy * scale;
            }
        }
    }

    report.sThumbRX = static_cast<SHORT>(std::clamp(rxOut, -32767.0f, 32767.0f));
    report.sThumbRY = static_cast<SHORT>(std::clamp(ryOut, -32767.0f, 32767.0f));

    vigem_target_x360_update(vigemClient_, x360Target_, report);
}

void InputProcessor::SendMouseMove(float dx, float dy) {
    mouseAccumX_ += dx;
    mouseAccumY_ += dy;
    int ix = static_cast<int>(mouseAccumX_);
    int iy = static_cast<int>(mouseAccumY_);
    if (ix == 0 && iy == 0) return;

    mouseAccumX_ -= ix;
    mouseAccumY_ -= iy;

    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dx = ix;
    in.mi.dy = iy;
    in.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &in, sizeof(INPUT));
}

void InputProcessor::SendMouseClick(DWORD downFlag, DWORD upFlag) {
    INPUT in[2]{};
    int count = 0;
    if (downFlag) {
        in[count].type = INPUT_MOUSE;
        in[count].mi.dwFlags = downFlag;
        count++;
    }
    if (upFlag) {
        in[count].type = INPUT_MOUSE;
        in[count].mi.dwFlags = upFlag;
        count++;
    }
    if (count > 0) SendInput(count, in, sizeof(INPUT));
}

void InputProcessor::SendMouseWheel(int delta) {
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.mouseData = static_cast<DWORD>(delta);
    in.mi.dwFlags = MOUSEEVENTF_WHEEL;
    SendInput(1, &in, sizeof(INPUT));
}

void InputProcessor::SendKeyCombo(WORD mod1, WORD mod2, WORD key) {
    INPUT in[6]{};
    int n = 0;
    auto pushKey = [&](WORD vk, DWORD flags) {
        in[n].type = INPUT_KEYBOARD;
        in[n].ki.wVk = vk;
        in[n].ki.dwFlags = flags;
        n++;
    };
    if (mod1) pushKey(mod1, 0);
    if (mod2) pushKey(mod2, 0);
    if (key)  pushKey(key, 0);
    if (key)  pushKey(key, KEYEVENTF_KEYUP);
    if (mod2) pushKey(mod2, KEYEVENTF_KEYUP);
    if (mod1) pushKey(mod1, KEYEVENTF_KEYUP);
    if (n > 0) SendInput(n, in, sizeof(INPUT));
}

void InputProcessor::OpenOnScreenKeyboard() {
    ShellExecuteW(nullptr, L"open", L"osk.exe", nullptr, nullptr, SW_SHOWNORMAL);
}

void InputProcessor::TakeSystemScreenshot() {
    SendKeyCombo(VK_LWIN, 0, VK_SNAPSHOT);
}

static WORD MapPaddleKeyToVk(PaddleKeyAction act) {
    switch (act) {
        case PaddleKeyAction::Space:  return VK_SPACE;
        case PaddleKeyAction::LShift: return VK_LSHIFT;
        case PaddleKeyAction::LCtrl:  return VK_LCONTROL;
        case PaddleKeyAction::LAlt:   return VK_LMENU;
        case PaddleKeyAction::KeyE:   return 'E';
        case PaddleKeyAction::KeyF:   return 'F';
        case PaddleKeyAction::KeyR:   return 'R';
        case PaddleKeyAction::KeyQ:   return 'Q';
        case PaddleKeyAction::KeyC:   return 'C';
        case PaddleKeyAction::KeyV:   return 'V';
        case PaddleKeyAction::KeyG:   return 'G';
        case PaddleKeyAction::Tab:    return VK_TAB;
        case PaddleKeyAction::Escape: return VK_ESCAPE;
        case PaddleKeyAction::Key1:   return '1';
        case PaddleKeyAction::Key2:   return '2';
        case PaddleKeyAction::Key3:   return '3';
        case PaddleKeyAction::Key4:   return '4';
        default: return 0;
    }
}

void InputProcessor::UpdateBackPaddles(SDL_Gamepad* gamepad, const ProfileSettings& prof) {
    SDL_Joystick* joy = SDL_GetGamepadJoystick(gamepad);
    if (!joy) return;

    int numButtons = SDL_GetNumJoystickButtons(joy);
    const int joyBtns[4] = { 13, 12, 15, 14 }; // L4, R4, L5, R5
    const PaddleKeyAction actions[4] = { prof.paddleL4, prof.paddleR4, prof.paddleL5, prof.paddleR5 };

    for (int i = 0; i < 4; ++i) {
        bool pressed = (numButtons > joyBtns[i]) && SDL_GetJoystickButton(joy, joyBtns[i]);
        PaddleKeyAction act = actions[i];

        if (act == PaddleKeyAction::MouseLeft || act == PaddleKeyAction::MouseRight) {
            if (pressed && !prevPaddleState_[i]) {
                SendMouseClick(act == PaddleKeyAction::MouseLeft ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_RIGHTDOWN, 0);
            } else if (!pressed && prevPaddleState_[i]) {
                SendMouseClick(0, act == PaddleKeyAction::MouseLeft ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_RIGHTUP);
            }
        } else {
            WORD vk = MapPaddleKeyToVk(act);
            if (vk != 0) {
                if (pressed && !prevPaddleState_[i]) {
                    INPUT in{};
                    in.type = INPUT_KEYBOARD;
                    in.ki.wVk = vk;
                    in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
                    SendInput(1, &in, sizeof(INPUT));
                } else if (!pressed && prevPaddleState_[i]) {
                    INPUT in{};
                    in.type = INPUT_KEYBOARD;
                    in.ki.wVk = vk;
                    in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
                    in.ki.dwFlags = KEYEVENTF_KEYUP;
                    SendInput(1, &in, sizeof(INPUT));
                }
            }
        }
        prevPaddleState_[i] = pressed;
    }
}

