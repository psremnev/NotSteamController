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

    // Вкладки
    const char* tabGeneral;
    const char* tabTrackpads;
    const char* tabSticks;
    const char* tabTriggers;
    const char* tabGyro;

    // Вкладка: Общие
    const char* soundFeedbackLabel;
    const char* hotkeyHint;
    const char* trayHint;

    // Вкладка: Трекпады
    const char* desktopSection;
    const char* trackpadMouseSens;
    const char* trackpadScrollSens;
    const char* gameSection;
    const char* trackpadStickSens;
    const char* leftPadDpadDeadzone;

    // Вкладка: Стики
    const char* leftStickDeadzone;
    const char* rightStickDeadzone;
    const char* stickSensitivity;

    // Вкладка: Триггеры
    const char* leftTriggerThreshold;
    const char* rightTriggerThreshold;
    const char* hairTriggerMode;

    // Вкладка: Гироскоп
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
        "Все изменения сохраняются автоматически",

        "Общие",
        "Трекпады",
        "Стики",
        "Триггеры",
        "Гироскоп",

        "Звуковой сигнал при смене профиля",
        "Быстрое переключение на геймпаде: кнопка QAM или Start + Back",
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
        "All settings are saved automatically",

        "General",
        "Trackpads",
        "Sticks",
        "Triggers",
        "Gyroscope",

        "Beep sound on profile switch",
        "Quick toggle on gamepad: QAM button or Start + Back",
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

        L"Open Settings",
        L"Exit"
    };

    return (lang == AppLanguage::English) ? en : ru;
}
