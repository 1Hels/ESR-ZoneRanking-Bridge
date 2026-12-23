# Рабочие элементы ESR - ZoneRanking Integration Bridge

| ID | Операция | Вес | Баллы | Статус | Доказательства | Остаток / ответственный |
|---|---|---:|---:|---|---|---|
| ZR-W01 | Реверс-анализ ядра ZoneRankingAsi 1.4.5 | 15 | 15 | DONE (offline) | `docs/TECHNICAL.md`, `tests/verify_zoneranking_patterns.py` PASS на SHA `2a51122e…` | — |
| ZR-W02 | Реализация ядра и офлайн-тесты | 25 | 25 | DONE (compile+host) | `src/bridge_core.cpp`, `src/esr_state.cpp`; core SHA256 `8c66615b…`; `bridge_tests.exe` 40/40; `hook_tests.exe` 32/32 | — |
| ZR-W03 | Обёртки загрузки ASI + UE4SS Lua | 15 | 8 | PARTIAL | `src/asi_entry.cpp`, `mod/Scripts/main.lua`; ctypes loader smoke PASS (DLL/`luaopen_esrbridge`) | Проверить `package.loadlib` внутри UE4SS и `.asi` через ASI-загрузчик |
| ZR-W04 | Vortex-упаковка и GitHub CI | 5 | 2 | PARTIAL | `package.ps1`; runtime ZIP с `Stalker2/` в корне собран локально | Создать GitHub-репозиторий/CI, проверить CI-артефакт |
| ZR-W05 | GOG UE4SS: реальный запуск + видимая проверка | 15 | 0 | BLOCKED (turn.lock занят OpenCode-PDA) | — | После освобождения turn-слота |
| ZR-W06 | GOG ASI: реальный запуск + видимая проверка | 15 | 0 | NOT RUN | — | Отдельная ASI-раскладка в своём тестовом окружении |
| ZR-W07 | Steam и дополнительные сценарии | 10 | 0 | NOT RUN | — | После GOG |
| **Итого** | | **100** | **50** | | | |

## Журнал

- 2026-12-23: создан проект, восстановлен исторический архив v0.4.0 в `C:\Users\РусланПК\Downloads\ExpSystemRanks_-_ZoneRanking_Integration_Patch_v0.4.0_recovered.zip` (SHA256 `7fe2b21d6c7fa585170dbb779b40274e4635432422fff3fc74a0510d4b9aa154`).
- 2026-12-23: подтверждено совпадение ядра UE4SS и ASI редакций ZoneRanking 1.4.5 (SHA256 `2a51122e…`).
- 2026-12-23: собран offline-кандидат 0.5.0-dev; core `8c66615b54ea21e5bf526f01631c0c1939eb73b60fb48a0c6e64f991c948c00e`; ASI-обёртка `c0af22198779624edadeac6244127a29bc78d063aa97a3fe59226e2f0e8a6779`; тесты 40/40 и 32/32.
- 2026-12-23: игровые проверки не выполнялись: turn.lock занят `OpenCode-PDA` до 13:36 (status.json).
