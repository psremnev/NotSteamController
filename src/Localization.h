#pragma once

enum class AppLanguage : int {
    Russian = 0,
    English = 1
};

struct LangStrings {
    const char* languageLabel;
    const char* controllerLabel;
    const char* controllerDisconnected;
    const char* driverLabel;
    const char* driverWaiting;
    const char* driverErrorAlloc;
    const char* driverNotFound;
    const char* driverErrorXbox;
    const char* driverReady;

    const char* profileHeader;
    const char* profileDesktopTitle;
    const char* profileDesktopDesc;
    const char* profileGameTitle;
    const char* profileGameDesc;
    const char* autoSaveNote;

    // 6 вкладок
    const char* tabGeneral;
    const char* tabTrackpads;
    const char* tabSticks;
    const char* tabTriggers;
    const char* tabGyro;
    const char* tabHotkeys;

    // Футер
    const char* btnResetDefaults;

    // 1. Общие
    const char* soundFeedbackLabel;
    const char* enableRumbleLabel;
    const char* rumbleStrengthLabel;
    const char* enableChordsLabel;
    const char* autoSleepLabel;
    const char* powerOffBtnLabel;
    const char* trayHint;

    // 2. Трекпады
    const char* desktopSection;
    const char* trackpadMouseSens;
    const char* trackpadScrollSens;
    const char* gameSection;
    const char* trackpadStickSens;
    const char* leftPadDpadDeadzone;

    // 3. Стики
    const char* leftStickDeadzone;
    const char* rightStickDeadzone;
    const char* stickSensitivity;

    // 4. Триггеры
    const char* leftTriggerThreshold;
    const char* rightTriggerThreshold;
    const char* hairTriggerMode;

    // 5. Гироскоп
    const char* gyroActivationLabel;
    const char* gyroActOptions[5];
    const char* gyroStatusLabel;
    const char* gyroStatusActive;
    const char* gyroStatusIdle;
    const char* gyroInvertY;
    const char* rightStickCapIndex;
    const char* activeRawButtons;
    const char* rememberFirstBtn;
    const char* gyroMouseSens;
    const char* gyroStickSens;
    const char* gameDeadzone;

    // 6. Горячие клавиши
    const char* hotkeysHeader;
    const char* hotkeysFixedHint;
    const char* chordActionNames[9];
    const char* comboSteamY;
    const char* comboSteamX;
    const char* comboSteamRB;
    const char* comboSteamLB;
    const char* comboSteamDUp;
    const char* comboSteamDDown;
    const char* comboSteamDRight;
    const char* comboLongPress;

    // Трей
    const wchar_t* trayOpen;
    const wchar_t* trayExit;
};

inline const LangStrings& GetStrings(AppLanguage lang) {
    static const LangStrings ru = {
        "Язык:",
        "Контроллер:",
        "Не подключен",
        "Драйвер:",
        "Инициализация...",
        "Ошибка памяти ViGEmClient",
        "Драйвер ViGEmBus не найден!",
        "Ошибка создания Xbox 360",
        "ViGEmBus активен (Xbox 360)",

        "АКТИВНЫЙ ПРОФИЛЬ УПРАВЛЕНИЯ",
        "РАБОЧИЙ СТОЛ",
        "Левый трекпад: Скролл | Правый: Мышь | Гиро: Мышь",
        "ИГРОВОЙ РЕЖИМ",
        "Левый трекпад: D-Pad | Правый: Стик | Гиро: Стик",
        "Автосохранение включено",

        "Общие",
        "Трекпады",
        "Стики",
        "Триггеры",
        "Гироскоп",
        "Горячие клавиши",

        "Сбросить по умолчанию",

        "Звуковой сигнал при смене профиля",
        "Виброотдача в играх (Rumble)",
        "Сила виброотдачи",
        "Аккорды кнопки Steam (системные комбинации)",
        "Автовыключение при бездействии (мин, 0 = откл.)",
        "Выключить контроллер сейчас",
        "Закрытие окна сворачивает программу в трей. Полный выход — через значок в трее.",

        "Режим рабочего стола",
        "Скорость курсора (Правый трекпад)",
        "Скорость прокрутки (Левый трекпад)",
        "Игровой режим (Xbox 360)",
        "Чувствительность правого трекпада (Стик)",
        "Мёртвая зона крестовины (Левый трекпад)",

        "Мёртвая зона левого стика",
        "Мёртвая зона правого стика",
        "Множитель чувствительности стиков",

        "Порог срабатывания левого триггера (LT)",
        "Порог срабатывания правого триггера (RT)",
        "Мгновенный триггер (Hair Trigger — 100% при касании)",

        "Способ активации гироскопа:",
        {
            "Касание правого стика (по умолчанию)",
            "Касание правого трекпада",
            "Удержание левого бампера (LB)",
            "Нажатие левого триггера (LT)",
            "Всегда включён"
        },
        "Состояние гироскопа:",
        "АКТИВЕН",
        "Ожидание активации",
        "Инвертировать вертикальную ось (Y)",
        "Индекс датчика правого стика",
        "Нажатые сырые кнопки:",
        "Запомнить",
        "Чувствительность гиро-мыши (Рабочий стол)",
        "Чувствительность гиро-стика (Игровой режим)",
        "Компенсация мёртвой зоны в играх",

        "Настройка комбинаций с зажатой кнопкой Steam (Guide):",
        "Фиксированные жесты: Steam + Правый трекпад = Мышь | Steam + RT/LT = ЛКМ/ПКМ | QAM = Смена режима",
        {
            "Ничего не делать",
            "Выключить контроллер",
            "Переключить профиль (Стол / Игра)",
            "Экранная клавиатура (OSK)",
            "Скриншот (Win + PrintScreen)",
            "Громкость +",
            "Громкость -",
            "Переключить окно (Alt + Tab)",
            "Диспетчер задач (Ctrl+Shift+Esc)"
        },
        "Steam + Y",
        "Steam + X",
        "Steam + RB (R1)",
        "Steam + LB (L1)",
        "Steam + D-Pad Вверх",
        "Steam + D-Pad Вниз",
        "Steam + D-Pad Вправо",
        "Долгое удержание Steam (5 сек)",

        L"Открыть настройки",
        L"Выход"
    };

    static const LangStrings en = {
        "Language:",
        "Controller:",
        "Disconnected",
        "Driver:",
        "Initializing...",
        "ViGEmClient memory error",
        "ViGEmBus driver not found!",
        "Failed to attach Xbox 360",
        "ViGEmBus active (Xbox 360)",

        "ACTIVE CONTROL PROFILE",
        "DESKTOP MODE",
        "Left Pad: Scroll | Right Pad: Mouse | Gyro: Mouse",
        "GAME MODE",
        "Left Pad: D-Pad | Right Pad: Stick | Gyro: Stick",
        "Auto-save enabled",

        "General",
        "Trackpads",
        "Sticks",
        "Triggers",
        "Gyroscope",
        "Hotkeys",

        "Reset to Defaults",

        "Beep sound on profile switch",
        "In-Game Rumble Feedback",
        "Rumble Intensity",
        "Steam Button Chords (System shortcuts)",
        "Auto-Sleep Idle Timeout (min, 0 = off)",
        "Turn Off Controller Now",
        "Closing the window minimizes to system tray. Use tray icon to exit.",

        "Desktop Mode",
        "Cursor Speed (Right Trackpad)",
        "Scroll Speed (Left Trackpad)",
        "Game Mode (Xbox 360)",
        "Right Trackpad Sensitivity (Right Stick)",
        "Left Trackpad D-Pad Deadzone",

        "Left Stick Deadzone",
        "Right Stick Deadzone",
        "Stick Sensitivity Multiplier",

        "Left Trigger Threshold (LT)",
        "Right Trigger Threshold (RT)",
        "Hair Trigger Mode (Instant 100% pull)",

        "Gyroscope Activation:",
        {
            "Right Stick Touch (default)",
            "Right Trackpad Touch",
            "Hold Left Bumper (LB)",
            "Hold Left Trigger (LT)",
            "Always On"
        },
        "Gyroscope Status:",
        "ACTIVE",
        "Idle (waiting for trigger)",
        "Invert Vertical Axis (Y)",
        "Right Stick Capacitive Button Index",
        "Pressed raw buttons:",
        "Bind",
        "Gyro-Mouse Sensitivity (Desktop)",
        "Gyro-Stick Sensitivity (Game Mode)",
        "In-Game Stick Deadzone Compensation",

        "Customize combinations while holding the Steam (Guide) button:",
        "Built-in chords: Steam + Right Pad = Mouse | Steam + RT/LT = LMB/RMB | QAM = Toggle Mode",
        {
            "Do Nothing",
            "Turn Off Controller",
            "Toggle Profile (Desktop / Game)",
            "On-Screen Keyboard (OSK)",
            "Screenshot (Win + PrintScreen)",
            "Volume Up",
            "Volume Down",
            "Switch Window (Alt + Tab)",
            "Task Manager (Ctrl+Shift+Esc)"
        },
        "Steam + Y",
        "Steam + X",
        "Steam + RB (R1)",
        "Steam + LB (L1)",
        "Steam + D-Pad Up",
        "Steam + D-Pad Down",
        "Steam + D-Pad Right",
        "Long Hold Steam (5 sec)",

        L"Open Settings",
        L"Exit"
    };

    return (lang == AppLanguage::English) ? en : ru;
}
