# Рабочие элементы ESR - ZoneRanking Integration Bridge

| ID | Операция | Вес | Баллы | Статус | Доказательства | Остаток / ответственный |
|---|---|---:|---:|---|---|---|
| ZR-W01 | Реверс-анализ ядра ZoneRankingAsi 1.4.5 | 15 | 15 | DONE (offline+game) | `docs/TECHNICAL.md`, `verify_zoneranking_patterns.py` PASS на SHA `2a51122e…` | — |
| ZR-W02 | Реализация ядра и офлайн-тесты | 25 | 25 | DONE (compile+host+game) | `bridge_tests` 40/40, `hook_tests` 33/33; fallback ESRZR-004 исправлен (`547d2e0`); HOOK в GOG/Steam | — |
| ZR-W03 | Обёртки загрузки ASI + UE4SS Lua | 15 | 15 | DONE (game) | `src/asi_entry.cpp`, `mod/Scripts/main.lua`; GOG/Steam UE4SS и ASI, `PATCH installed sites=7` | — |
| ZR-W04 | Vortex-упаковка и GitHub CI | 5 | 5 | DONE (CI+artifact verified) | run `51306377281` (Stage A) и `51389004563` (`547d2e0`) SUCCESS; runtime `3b8f0b73…`, source `622b6ceb…`, `Stalker2/` в корне | — |
| ZR-W05 | GOG UE4SS: реальный запуск + видимая проверка | 15 | 15 | DONE (GAME-TESTED) | RU/EN UI, HOOK, портреты, подсказки, missing state fallback, clean new campaign | — |
| ZR-W06 | GOG ASI: реальный запуск + видимая проверка | 15 | 15 | DONE (GAME-TESTED) | `run_asi_20261223` final core `8b40f05a…`: HOOK, «Легенда (8/8)», NPC-пороги ESR; baseline и negative | — |
| ZR-W08 | GOG ASI in-game fail-closed negative | 2 | 2 | DONE (GAME-TESTED) | `gog-asi-negative-fail-closed`: `mask=0x2000000`, нет `PATCH installed`/HOOK; нативная вкладка работает | — |
| ZR-W07 | Steam / дополнительные сценарии Stage C | 8 | 6 | PARTIAL | Steam 2.1.5 UE4SS/ASI финальным ядром; live state `27107→534`; EN-язык; missing state (fail-before/pass-after ESRZR-004); clean new campaign; reload через перезапуск/F5 | 2 балла: строгая DeskDive MCP-проверка (BLOCKED посторонним `runtime.lock`); стабильный релиз требует одобрения владельца |
| **Итого** | | **100** | **98** | | | |

## Журнал

- 2026-12-23: Stage A, GOG UE4SS/ASI, baseline и fail-closed; 92/100 (`quality/results/2026-12-23-bridge-0.5.0-gog-game-tests.md`).
- 2026-12-23: Stage C: Steam UE4SS/ASI на изолированных копиях (Steam 2.1.5; direct shipping exe + `SteamAppId`, без запуска оригинальной установки), GOG EN UI, missing state, clean new campaign, reload через перезапуск/F5.
- 2026-12-23: обнаружен и исправлен ESRZR-004 (отсутствие state → `? Очки`/«Новичок»); коммит `547d2e0`, CI run `51389004563`, core `8b40f05a…`, ASI `c90b70b9…`, source `622b6ceb…`; fail-before `gog-no-state-prefix`, pass-after `gog-no-state`.
- 2026-12-23: DLC-метаданные GOG-копий восстановлены в тестовом окружении (28 файлов); сохранение с DLC загрузилось; new campaign показала DLC-экран.
- 2026-12-23: финальное ядро перепроверено в Steam UE4SS/ASI, GOG UE4SS EN/valid/missing/new и GOG ASI valid; 98/100. DeskDive MCP строгая проверка остаётся BLOCKED (посторонний `deskdive.exe mcp` держит `runtime.lock`; видимые проверки — активное окно/`PrintWindow`).
- 2026-12-23: Stage B — опубликован GitHub prerelease `v0.5.0-dev.1` (release id `494962838`, тег на `88f6e74`): runtime ZIP `3b8f0b73…`, UE4SS ZIP `16add259…`, source ZIP `22d02e19…`, ASI `c90b70b9…`, core `8b40f05a…`, отчёт `f7cdd38a…`; все 6 публичных asset-ов проверены без авторизации (HTTP 200, размер, SHA256 MATCH). Оценка осталась 98/100; стабильный релиз не публиковался и требует Stage C/одобрения владельца.
