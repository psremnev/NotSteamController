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
    const char* statusActiveBadge;
    const char* statusInactiveBadge;
    const char* btnResetDefaults;

    // Общие
    const char* enableRumbleLabel;
    const char* rumbleStrengthLabel;
    const char* enableHapticsLabel;
    const char* enableChordsLabel;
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
    const char* startupChimeOptions[53];
    const char* restartUsbStartupLabel;
    const char* restartUsbTooltip;
    const char* restartUsbNowBtn;

    // Лепестки
    const char* paddlesHeader;
    const char* paddleLabels[4];
    const char* paddleKeyNames[20];
};

inline const LangStrings& GetStrings(AppLanguage lang) {
    static const LangStrings ru = {
        "Язык:", "Контроллер:", "Не подключен", "Драйвер:",
        "Инициализация...", "Ошибка памяти ViGEmClient", "Драйвер ViGEmBus не найден!",
        "Ошибка создания Xbox 360", "ViGEmBus активен (Xbox 360)",

        "ВЫБОР И НАСТРОЙКА ПРОФИЛЯ", "РАБОЧИЙ СТОЛ", "Левый: Скролл | Правый: Мышь | Гиро: Мышь",
        "ИГРОВОЙ РЕЖИМ", "Левый: D-Pad | Правый: Стик | Гиро: Стик", "Настройки сохраняются автоматически при изменении",

        "Общие", "Трекпады", "Стики", "Триггеры", "Гироскоп", "Горячие клавиши", "Лепестки",
        "АКТИВЕН", "НЕ АКТИВЕН", "Сбросить по умолчанию",

        "Виброотдача в играх (Rumble)", "Сила виброотдачи",
        "Тактильный отклик трекпадов (щёлканье при движении)",
        "Аккорды кнопки Steam (системные комбинации)",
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
         "Portal (Турель)",
         "DOOM (E1M1 Рифф)",
         "Sonic (Звон кольца)",
         "Tetris (Коробейники)",
         "Star Wars (Имперский марш)",
         "Metal Gear Solid (Тревога !)",
         "Gears of War (Mad World / Тема)",
         "Skyrim (Dovahkiin)",
         "Ведьмак 3 (Lelele / Боевая)",
         "Undertale (Megalovania)",
         "Halo (Главная тема)",
         "Cyberpunk 2077 (The Rebel Path)",
         "Pac-Man (Начало уровня)",
         "GTA: San Andreas (Главная тема)",
         "Mortal Kombat (Techno Syndrome)",
         "Morrowind (Nerevar Rising)",
         "God of War (Главная тема)",
         "The Last of Us (Главная тема)",
         "Minecraft (Sweden)",
         "Counter-Strike (Бомба установлена)",
         "Street Fighter (Тема Guile)",
         "Castlevania (Vampire Killer)",
         "Гарри Поттер (Тема Хедвиг)",
         "Игра престолов (Главная тема)",
         "Секретные материалы (X-Files)",
         "Пираты Карибского моря",
         "Терминатор 2 (Главная тема)",
         "Очень странные дела (Stranger Things)",
         "Миссия невыполнима",
         "Мандалорец (The Mandalorian)",
         "Интерстеллар (Главная тема)",
         "Назад в будущее (Главная тема)",
         "Розовая пантера (Pink Panther)",
         "Nokia (Классический рингтон)",
         "Евангелион (Cruel Angel's Thesis)",
         "Наруто (Главная тема)",
         "Атака титанов (Guren no Yumiya)",
         "ДжоДжо (Giorno's Theme)",
         "Тетрадь смерти (L's Theme)",
         "Ковбой Бибоп (Tank!)",
         "Покемон (Главная тема)",
         "Клинок, рассекающий демонов (Gurenge)",
         "Токийский гуль (Unravel)",
         "Resident Evil (Комната сохранения)",
         "Resident Evil 2 (Участок RPD)",
         "Resident Evil 4 (Serenity / Торговец)"
     },

        "Переподключать USB-донгл при запуске",
        "Программно перезапускает USB-донгл Valve при старте утилиты (+5 сек).\nЭто позволяет виртуальному геймпаду Xbox 360 занять первый слот (Player 1),\nчто необходимо для работы в старых играх.",
        "Переподключить USB-донгл сейчас",
        "Назначение клавиш клавиатуры на задние лепестки (для текущего профиля):",
        { "L4 (Верхний левый):", "R4 (Верхний правый):", "L5 (Нижний левый):", "R5 (Нижний правый):" },
        {
            "Не назначено (Откл.)", "Space (Пробел)", "Left Shift", "Left Ctrl", "Left Alt",
            "Клавиша E", "Клавиша F", "Клавиша R", "Клавиша Q", "Клавиша C",
            "Клавиша V", "Клавиша G", "Tab", "Esc", "Цифра 1", "Цифра 2", "Цифра 3", "Цифра 4",
            "ЛКМ (Левая кнопка мыши)", "ПКМ (Правая кнопка мыши)"
        }
    };
        static const LangStrings en = {
        "Language:", "Controller:", "Disconnected", "Driver:",
        "Initializing...", "ViGEmClient memory error", "ViGEmBus driver not found!",
        "Failed to attach Xbox 360", "ViGEmBus active (Xbox 360)",

        "SELECT & CONFIGURE PROFILE", "DESKTOP MODE", "Left: Scroll | Right: Mouse | Gyro: Mouse",
        "GAME MODE", "Left: D-Pad | Right: Stick | Gyro: Stick", "Settings are saved automatically when changed",

        "General", "Trackpads", "Sticks", "Triggers", "Gyroscope", "Hotkeys", "Paddles",
        "ACTIVE", "INACTIVE", "Reset to Defaults",

        "In-Game Rumble Feedback", "Rumble Intensity",
        "Trackpad Haptic Feedback (clicks on touch)",
        "Steam Button Chords (System shortcuts)",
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
             "Portal (Turret)",
             "DOOM (E1M1 Riff)",
             "Sonic (Ring Chime)",
             "Tetris (Korobeiniki)",
             "Star Wars (Imperial March)",
             "Metal Gear Solid (Alert !)",
             "Gears of War (Mad World / Theme)",
             "Skyrim (Dovahkiin)",
             "The Witcher 3 (Lelele / Combat)",
             "Undertale (Megalovania)",
             "Halo (Main Theme)",
             "Cyberpunk 2077 (The Rebel Path)",
             "Pac-Man (Start Jingle)",
             "GTA: San Andreas (Main Theme)",
             "Mortal Kombat (Techno Syndrome)",
             "Morrowind (Nerevar Rising)",
             "God of War (Main Theme)",
             "The Last of Us (Main Theme)",
             "Minecraft (Sweden)",
             "Counter-Strike (Bomb Planted)",
             "Street Fighter (Guile's Theme)",
             "Castlevania (Vampire Killer)",
             "Harry Potter (Hedwig's Theme)",
             "Game of Thrones (Main Theme)",
             "The X-Files (Main Theme)",
             "Pirates of the Caribbean",
             "Terminator 2 (Main Theme)",
             "Stranger Things (Main Theme)",
             "Mission: Impossible",
             "The Mandalorian (Main Theme)",
             "Interstellar (Main Theme)",
             "Back to the Future (Main Theme)",
             "The Pink Panther",
             "Nokia (Classic Ringtone)",
             "Neon Genesis Evangelion (OP)",
             "Naruto (Main Theme)",
             "Attack on Titan (Guren no Yumiya)",
             "JoJo (Giorno's Theme)",
             "Death Note (L's Theme)",
             "Cowboy Bebop (Tank!)",
             "Pokemon (Main Theme)",
             "Demon Slayer (Gurenge)",
             "Tokyo Ghoul (Unravel)",
             "Resident Evil (Save Room)",
             "Resident Evil 2 (RPD Theme)",
             "Resident Evil 4 (Serenity)"
         },
        "Reconnect USB dongle on startup",
        "Programmatically restarts the Valve USB dongle on app startup (+5s).\nThis ensures the virtual Xbox 360 controller takes Player 1 slot,\nwhich is required for legacy games.",
        "Reconnect USB Dongle Now",
        "Assign keyboard keys to back paddles (for current profile):",
        { "L4 (Upper Left):", "R4 (Upper Right):", "L5 (Lower Left):", "R5 (Lower Right):" },
        {
            "Unassigned (Off)", "Space", "Left Shift", "Left Ctrl", "Left Alt",
            "Key E", "Key F", "Key R", "Key Q", "Key C",
            "Key V", "Key G", "Tab", "Esc", "Key 1", "Key 2", "Key 3", "Key 4",
            "Left Mouse Click (LMB)", "Right Mouse Click (RMB)"
        }
    };

    return (lang == AppLanguage::English) ? en : ru;
}
