# lunacpp-packages

Официальный GitHub-реестр пакетов, библиотек, пакетов правил линтера (`lint-pack`) и расширений компилятора для **LunaC++26/29 (NPABI)**, встроенный напрямую в `lpm.exe`.

`lpm` взаимодействует с этим репозиторием напрямую через **GitHub REST API (WinHTTP)** — установка `git` или `gh` не требуется.

## Структура репозитория

```text
lunacpp-packages/
├── index.json                       # Индекс всех пакетов (обновляется автоматически `lpm publish --remote`)
├── .github/workflows/validate.yml   # Автоматическая проверка манифестов и NPABI (0 #include)
└── packages/
    └── <имя>/
        └── <версия>/
            ├── lpm.json             # Манифест пакета (lib | app | lint-pack | extension)
            └── ...                  # Исходные модули .ixx / DLL-паки / файлы расширения
```

## Установка пакетов (без настройки и без git)

```powershell
lpm update
lpm search
lpm info <пакет>

# Библиотека локально в проект (.lpm/packages/<имя>)
lpm add <пакет>
lpm add <пакет>@1.0.0

# Расширение компилятора / пакет правил lunalint / CLI-утилита глобально
lpm add -g <пакет>
```

## Публикация пакетов

```powershell
# Авторизация токеном GitHub (сохраняется в %LOCALAPPDATA%\Programs\LunaCPP\lpm.token)
lpm login <GITHUB_TOKEN>

# Публикация в локальный кэш + прямо в tozhievr/lunacpp-packages через GitHub API
lpm publish --remote
```
