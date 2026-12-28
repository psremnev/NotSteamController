#pragma once

enum class AppLanguage : int { Russian = 0, English = 1 };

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

    const char* tabGeneral;
    const char* tabTrackpads;
    const char* tabSticks;
    const char* tabTriggers;
    const char* tabGyro;
    const char* tabHotkeys;
    const char* tabPaddles;
    const char* tabDiagnostics;
    const char* statusActiveBadge;
    const char* statusInactiveBadge;
    const char* btnResetDefaults;

    // Общие
    const char* soundFeedbackLabel;
    const char* enableRumbleLabel;
    const char* rumbleStrengthLabel;
    const char* enableHapticsLabel;
    const char* enableChordsLabel;
    const char* showDiagLabel;
    const char* runAtStartupLabel;
    const char* autoSleepLabel;

    // Трекпады
    const char* rightPadDesktopSens;
    const char* leftPadDesktopScroll;
    const char* rightPadGameSens;
    const char* leftPadGameDpadDz;
    const char* disableLeftPadGameLabel;

    // Стики
    const char* leftStickDeadzone;
    const char* rightStickDeadzone;
    const char* stickSensitivity;

    // Триггеры
    const char* leftTriggerThreshold;
    const char* rightTriggerThreshold;
    const char* hairTriggerMode;

    // Гироскоп
    const char* gyroActivationLabel;
    const char* gyroActOptions[5];
    const char* gyroStatusLabel;
    const char* gyroStatusActive;
    const char* gyroStatusIdle;
    const char* gyroInvertY;
    const char* gyroSensLabel;
    const char* gameDeadzone;

    // Горячие клавиши
    const char* hotkeysHeader;
    const char* hintSteamButton;
    const char* hintDotsButton;
    const char* screenshotTooltip;
    const char* chordActionNames[8];
    const char* comboSteamY;
    const char* comboSteamB;
    const char* comboSteamX;
    const char* comboSteamRB;
    const char* comboSteamLB;

    // Панель визуализации
    const char* liveTestTitle;
    const char* liveTriggers;
    const char* livePadsAndSticks;
    const char* liveGyroAndCap;
    const char* capLeftStick;
    const char* capRightStick;
    const char* capLeftPad;
    const char* capRightPad;

    // Трей
    const wchar_t* trayOpen;
    const wchar_t* trayExit;

    // Режимы вывода, тактильный отклик триггеров, мелодии и USB
    const char* gameOutputModeLabel;
    const char* gameOutputStick;
    const char* gameOutputMouse;
    const char* gameOutputDisabled;
    const char* triggerHapticsLabel;
    const char* startupChimeLabel;
    const char* startupChimeOptions[8];

    const char* restartUsbStartupLabel;
    const char* restartUsbNowBtn;

    const char* paddlesHeader;
    const char* paddleLabels[4];
    const char* paddleKeyNames[17];
};

inline const LangStrings& GetStrings(AppLanguage lang) {
    static const LangStrings ru = {
        "Язык:", "Контроллер:", "Не подключен", "Драйвер:",
        "Инициализация...", "Ошибка памяти ViGEmClient", "Драйвер ViGEmBus не найден!",
        "Ошибка создания Xbox 360", "ViGEmBus активен (Xbox 360)",

        "ВЫБОР И НАСТРОЙКА ПРОФИЛЯ", "РАБОЧИЙ СТОЛ", "Левый: Скролл | Правый: Мышь | Гиро: Мышь",
        "ИГРОВОЙ РЕЖИМ", "Левый: D-Pad | Правый: Стик | Гиро: Стик", "Настройки сохраняются автоматически при изменении",

        "Общие", "Трекпады", "Стики", "Триггеры", "Гироскоп", "Горячие клавиши", "Лепестки", "Диагностика",
        "АКТИВЕН", "НЕ АКТИВЕН", "Сбросить по умолчанию",

        "Звуковой сигнал геймпада при смене профиля", "Виброотдача в играх (Rumble)", "Сила виброотдачи",
        "Тактильный отклик трекпадов (щёлканье при движении)",
        "Аккорды кнопки Steam (системные комбинации)", "Показывать вкладку «Диагностика»",
        "Запускать вместе с Windows", "Автовыключение при бездействии (мин, 0 = откл.)",

        "Правый трекпад: скорость курсора мыши", "Левый трекпад: скорость колеса прокрутки",
        "Правый трекпад: чувствительность правого стика", "Левый трекпад: мёртвая зона крестовины (D-Pad)",
        "Отключить левый трекпад (D-Pad) в игровом режиме",

        "Мёртвая зона левого стика", "Мёртвая зона правого стика", "Множитель чувствительности стиков",

        "Порог срабатывания левого триггера (LT)", "Порог срабатывания правого триггера (RT)",
        "Мгновенный триггер (Hair Trigger — 100% при касании)",

        "Способ активации гироскопа:",
        { "Касание правого стика", "Касание правого трекпада", "Удержание левого бампера (LB)", "Нажатие левого триггера (LT)", "Всегда включён" },
        "Состояние гироскопа:", "АКТИВЕН", "Ожидание активации", "Инвертировать вертикальную ось (Y)",
        "Чувствительность гироскопа", "Компенсация мёртвой зоны в играх",

        "Комбинации при удержании кнопки Steam (Guide):", "- открывает настройки (повторное нажатие закрывает их)",
        "- переключает режимы (Рабочий стол / Игровой)",
        "Скриншоты автоматически сохраняются в стандартную папку Windows:\nИзображения -> Снимки экрана (Pictures\\Screenshots)",
        {
            "Ничего не делать", "Выключить контроллер", "Переключить профиль (Стол / Игра)",
            "Экранная клавиатура (OSK)", "Скриншот (Изображения -> Снимки экрана)",
            "Переключить окно (Alt + Tab)", "Диспетчер задач (Ctrl+Shift+Esc)",
            "Переподключить USB-донгл (для старых игр)"
        },
        "Steam + Y", "Steam + B", "Steam + X", "Steam + RB (R1)", "Steam + LB (L1)",

        "ПРОВЕРКА ВВОДА", "Триггеры (LT / RT)", "Трекпады и стики", "Гироскоп и ёмкостные датчики",
        "Левый стик (Касание)", "Правый стик (Касание)", "Левый трекпад", "Правый трекпад",

        L"Открыть настройки", L"Выход",

        "Режим работы:",
        "Правый стик",
        "Мышь",
        "Отключено",
        "Тактильный отклик при срабатывании триггеров",
        "Мелодия при включении геймпада:",
        {
            "Без звука (Откл.)",
            "Классическая Steam (Мягкая)",
            "Valve (Мягкий бас)",
            "Super Mario",
            "Silent Hill 1 (Радио)",
            "Half-Life (Костюм HEV)",
            "Zelda (Секрет)",
            "Portal (Турель)"
        },
        "Переподключать USB-донгл при запуске (исправляет слот в старых играх, +5 сек)",
        "Переподключить USB-донгл сейчас",
        "Назначение клавиш клавиатуры на задние лепестки (для текущего профиля):",
       { "L4 (Верхний левый):", "R4 (Верхний правый):", "L5 (Нижний левый):", "R5 (Нижний правый):" },
       {
           "Не назначено (Откл.)",
           "Space (Пробел)",
           "Left Shift",
           "Left Ctrl",
           "Left Alt",
           "Клавиша E",
           "Клавиша F",
           "Клавиша R",
           "Клавиша Q",
           "Клавиша C",
           "Клавиша V",
           "Клавиша G",
           "Tab",
           "Esc",
           "Цифра 1",
           "Цифра 2",
           "Цифра 3"
       }

    };

    static const LangStrings en = {
        "Language:", "Controller:", "Disconnected", "Driver:",
        "Initializing...", "ViGEmClient memory error", "ViGEmBus driver not found!",
        "Failed to attach Xbox 360", "ViGEmBus active (Xbox 360)",

        "SELECT & CONFIGURE PROFILE", "DESKTOP MODE", "Left: Scroll | Right: Mouse | Gyro: Mouse",
        "GAME MODE", "Left: D-Pad | Right: Stick | Gyro: Stick", "Settings are saved automatically when changed",

        "General", "Trackpads", "Sticks", "Triggers", "Gyroscope", "Hotkeys", "Paddles", "Diagnostics",
        "ACTIVE", "INACTIVE", "Reset to Defaults",

        "Controller audio chime on profile switch", "In-Game Rumble Feedback", "Rumble Intensity",
        "Trackpad Haptic Feedback (clicks on touch)",
        "Steam Button Chords (System shortcuts)", "Show Diagnostics Tab",
        "Start with Windows", "Auto-Sleep Idle Timeout (min, 0 = off)",

        "Right Trackpad: Mouse Cursor Speed", "Left Trackpad: Scroll Wheel Speed",
        "Right Trackpad: Right Stick Sensitivity", "Left Trackpad: D-Pad Deadzone",
        "Disable Left Trackpad (D-Pad) in Game Mode",

        "Left Stick Deadzone", "Right Stick Deadzone", "Stick Sensitivity Multiplier",

        "Left Trigger Threshold (LT)", "Right Trigger Threshold (RT)",
        "Hair Trigger Mode (Instant 100% pull)",

        "Gyroscope Activation:",
        { "Right Stick Touch", "Right Trackpad Touch", "Hold Left Bumper (LB)", "Hold Left Trigger (LT)", "Always On" },
        "Gyroscope Status:", "ACTIVE", "Idle (waiting)", "Invert Vertical Axis (Y)",
        "Gyroscope Sensitivity", "In-Game Stick Deadzone Compensation",

        "Combinations while holding Steam (Guide) button:", "- opens settings (press again to close)",
        "- toggles modes (Desktop / Game)",
        "Screenshots are automatically saved to the default Windows folder:\nPictures -> Screenshots",
        {
            "Do Nothing", "Turn Off Controller", "Toggle Profile (Desktop / Game)",
            "On-Screen Keyboard (OSK)", "Screenshot (Pictures -> Screenshots)",
            "Switch Window (Alt + Tab)", "Task Manager (Ctrl+Shift+Esc)",
            "Reconnect USB Dongle (for legacy games)"
        },
        "Steam + Y", "Steam + B", "Steam + X", "Steam + RB (R1)", "Steam + LB (L1)",

        "INPUT VISUALIZER", "Triggers (LT / RT)", "Trackpads & Sticks", "Gyroscope & Capacitive Sensors",
        "Left Stick (Touch)", "Right Stick (Touch)", "Left Trackpad", "Right Trackpad",

        L"Open Settings", L"Exit",

        "Output Mode:",
        "Right Stick",
        "Mouse",
        "Disabled",
        "Haptic click on trigger actuation",
        "Controller Connect Melody:",
        {
            "None (Silent)",
            "Steam Classic (Soft)",
            "Valve (Soft Bass)",
            "Super Mario",
            "Silent Hill 1 (Radio)",
            "Half-Life (HEV Suit)",
            "Zelda (Secret)",
            "Portal (Turret)"
        },
        "Reconnect USB dongle on startup (fixes slot in legacy games, +5s)",
        "Reconnect USB Dongle Now",
        "Assign keyboard keys to back paddles (for current profile):",
       { "L4 (Upper Left):", "R4 (Upper Right):", "L5 (Lower Left):", "R5 (Lower Right):" },
       {
           "Unassigned (Off)",
           "Space",
           "Left Shift",
           "Left Ctrl",
           "Left Alt",
           "Key E",
           "Key F",
           "Key R",
           "Key Q",
           "Key C",
           "Key V",
           "Key G",
           "Tab",
           "Esc",
           "Key 1",
           "Key 2",
           "Key 3"
       }

    };

    return (lang == AppLanguage::English) ? en : ru;
}
