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

    const char* modeHeader;
    const char* modeDesktop;
    const char* modeGame;

    const char* gyroActivationLabel;
    const char* gyroActOptions[5];
    const char* gyroStatusLabel;
    const char* gyroStatusActive;
    const char* gyroStatusIdle;
    const char* gyroInvertY;

    const char* rightStickCapIndex;
    const char* activeRawButtons;
    const char* rememberFirstBtn;

    const char* desktopSettingsHeader;
    const char* trackpadMouseSens;
    const char* trackpadScrollSens;
    const char* gyroMouseSens;

    const char* gameSettingsHeader;
    const char* trackpadStickSens;
    const char* gyroStickSens;
    const char* gameDeadzone;

    const char* btnSave;
    const char* btnMinimizeTray;
    const char* btnExit;

    const wchar_t* trayOpen;
    const wchar_t* trayExit;
};

inline const LangStrings& GetStrings(AppLanguage lang) {
    static const LangStrings ru = {
        "Язык / Language:",
        "Контроллер:",
        "Не подключен",
        "Драйвер:",
        "Ожидание инициализации...",
        "Ошибка выделения памяти ViGEmClient",
        "Драйвер ViGEmBus не найден! Установите ViGEmBus.",
        "Не удалось подключить виртуальный Xbox 360",
        "ViGEmBus активен (Xbox 360 готов)",

        "Текущий режим (переключение на геймпаде: QAM или Start + Back):",
        "Рабочий стол (Мышь + Скролл + Гиро-мышь)",
        "Игровой режим (Xbox 360 + D-Pad + Гиро-стик)",

        "Активация гироскопа:",
        {
            "Касание правого стика (по умолчанию)",
            "Касание правого трекпада",
            "Удержание левого бампера (LB)",
            "Нажатие левого триггера (LT)",
            "Всегда включён"
        },
        "Статус гироскопа сейчас:",
        "АКТИВЕН",
        "Ожидание триггера",
        "Инвертировать ось Y гироскопа",

        "Индекс датчика правого стика",
        "Сейчас нажаты сырые кнопки:",
        "Запомнить первую",

        "Настройки: Режим рабочего стола",
        "Скорость курсора (Правый трекпад)",
        "Скорость прокрутки (Левый трекпад)",
        "Чувствительность гиро-мыши",

        "Настройки: Игровой режим (Xbox 360)",
        "Чувствительность правого трекпада",
        "Чувствительность гиро-стика",
        "Компенсация мёртвой зоны игры",

        "Сохранить настройки",
        "Свернуть в трей",
        "Выход",

        L"Открыть настройки",
        L"Выход"
    };

    static const LangStrings en = {
        "Language / Язык:",
        "Controller:",
        "Disconnected",
        "Driver:",
        "Waiting for initialization...",
        "ViGEmClient memory allocation error",
        "ViGEmBus driver not found! Please install ViGEmBus.",
        "Failed to attach virtual Xbox 360 controller",
        "ViGEmBus active (Xbox 360 ready)",

        "Current Mode (toggle on gamepad: QAM or Start + Back):",
        "Desktop Mode (Mouse + Scroll + Gyro-Mouse)",
        "Game Mode (Xbox 360 + D-Pad + Gyro-Stick)",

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
        "Waiting for trigger",
        "Invert Gyro Y-Axis",

        "Right Stick Capacitive Button Index",
        "Pressed raw buttons:",
        "Bind First",

        "Settings: Desktop Mode",
        "Cursor Speed (Right Trackpad)",
        "Scroll Speed (Left Trackpad)",
        "Gyro-Mouse Sensitivity",

        "Settings: Game Mode (Xbox 360)",
        "Right Trackpad Sensitivity",
        "Gyro-Stick Sensitivity",
        "Game Stick Deadzone Compensation",

        "Save Settings",
        "Minimize to Tray",
        "Exit",

        L"Open Settings",
        L"Exit"
    };

    return (lang == AppLanguage::English) ? en : ru;
}
