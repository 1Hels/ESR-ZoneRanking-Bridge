# Рабочие элементы ESR - ZoneRanking Integration Bridge

| ID | Операция | Вес | Баллы | Статус | Доказательства | Остаток / ответственный |
|---|---|---:|---:|---|---|---|
| ZR-W01 | Реверс-анализ ядра ZoneRankingAsi 1.4.5 | 15 | 15 | DONE (offline+game) | `docs/TECHNICAL.md`, `verify_zoneranking_patterns.py` PASS на SHA `2a51122e…` | — |
| ZR-W02 | Реализация ядра и офлайн-тесты | 25 | 25 | DONE (compile+host+game) | `bridge_tests` 40/40, `hook_tests` 33/33; fallback ESRZR-004 исправлен (`547d2e0`), VERIFIED на release; HOOK в GOG/Steam | — |
| ZR-W03 | Обёртки загрузки ASI + UE4SS Lua | 15 | 15 | DONE (game) | `src/asi_entry.cpp`, `mod/Scripts/main.lua`; GOG/Steam UE4SS и ASI, `PATCH installed sites=7` | — |
| ZR-W04 | Vortex-упаковка и GitHub CI | 5 | 5 | DONE (Vortex verified) | run `51306377281`, `51389004563`, `51396763111`, `51420308855` (0.5.1 `b4e94c4`) SUCCESS; ESRZR-005 VERIFIED: Vortex установил 0.5.1 как `ue4sscombo`, core/ASI развернуты (72e72bb6…/6c023602…), маркер `VortexComboMarker.pak` | — |
| ZR-W05 | GOG UE4SS: реальный запуск + видимая проверка | 15 | 15 | DONE (GAME-TESTED) | RU/EN UI, HOOK, портреты, подсказки, missing state fallback (dev+release), clean new campaign, release EN и reload | — |
| ZR-W06 | GOG ASI: реальный запуск + видимая проверка | 15 | 15 | DONE (GAME-TESTED) | dev core `8b40f05a…` и release core `7182cd16…`: HOOK, «Легенда (8/8)», NPC-пороги ESR; baseline и negative | — |
| ZR-W08 | GOG ASI in-game fail-closed negative | 2 | 2 | DONE (GAME-TESTED) | `gog-asi-negative-fail-closed`: `mask=0x2000000`, нет `PATCH installed`/HOOK; нативная вкладка работает | — |
| ZR-W07 | Steam / дополнительные сценарии Stage C | 8 | 6 | PARTIAL | 0.5.0: Steam 2.1.5 UE4SS/ASI, live state `27107→534`, EN, missing state, new campaign, reload через LOAD, strict DeskDive MCP (PID 26604); 0.5.1: GOG UE4SS live-пороги ESR подтверждены (ESRZR-006 VERIFIED) | 2 балла: повторный прогон 0.5.1 на GOG ASI + Steam UE4SS/ASI (0.5.0-матрица PASS) либо waiver владельца; публикация draft `v0.5.1` — решение владельца |
| **Итого** | | **100** | **98** | | | |

## Журнал

- 2026-12-23: Stage A, GOG UE4SS/ASI, baseline и fail-closed; 92/100 (`quality/results/2026-12-23-bridge-0.5.0-gog-game-tests.md`).
- 2026-12-23: Stage C: Steam UE4SS/ASI на изолированных копиях (Steam 2.1.5; direct shipping exe + `SteamAppId`, без запуска оригинальной установки), GOG EN UI, missing state, clean new campaign, reload через перезапуск/F5.
- 2026-12-23: обнаружен и исправлен ESRZR-004 (отсутствие state → `? Очки`/«Новичок»); коммит `547d2e0`, CI run `51389004563`, core `8b40f05a…`, ASI `c90b70b9…`, source `622b6ceb…`; fail-before `gog-no-state-prefix`, pass-after `gog-no-state`.
- 2026-12-23: DLC-метаданные GOG-копий восстановлены в тестовом окружении (28 файлов); сохранение с DLC загрузилось; new campaign показала DLC-экран.
- 2026-12-23: финальное ядро перепроверено в Steam UE4SS/ASI, GOG UE4SS EN/valid/missing/new и GOG ASI valid; 98/100.
- 2026-12-23: Stage B — опубликован GitHub prerelease `v0.5.0-dev.1` (release id `494962838`, тег на `88f6e74`): runtime ZIP `3b8f0b73…`, UE4SS ZIP `16add259…`, source ZIP `22d02e19…`, ASI `c90b70b9…`, core `8b40f05a…`, отчёт `f7cdd38a…`; все 6 публичных asset-ов проверены без авторизации (HTTP 200, размер, SHA256 MATCH).
- 2026-12-23: release `0.5.0` — коммит `740cc53` (`build=release`), CI run `51396763111`: runtime `40580851…` 143 931 Б, core `7182cd16…`, ASI `d0a1d8bd…`, source `5cbeb96f…`.
- 2026-12-23: release-матрица PASS: GOG UE4SS EN, GOG ASI RU, GOG без state (ESRZR-004 VERIFIED), Steam UE4SS RU, Steam ASI RU (`#929 534 Очки`, «Новичок (1/8)»); in-session reload через LOAD подтверждён на release (`new world` 21:12:29); выяснено, что F9 Quick load в игре не назначен (в меню только F5 Quick save).
- 2026-12-23: строгая DeskDive MCP-проверка PASS в слоте `OpenCode-ESR-Bridge`: приватный изолированный `deskdive.exe mcp --headless` (PID 26604) зарегистрирован в `TurnQueue`; `desktop_observe` снял видимую вкладку рейтинга GOG UE4SS EN release (`mcp_observe.jpg`, 287 758 Б); чужой MCP PID 36464 не затронут; приватный MCP остановлен при освобождении слота. +2 балла → 100/100.
- 2026-12-23: подготовлен draft release `v0.5.0` (id `495028387`, `draft=true`, `prerelease=false`, target `d10c8b7`); все 6 asset'ов скачаны через API и сверены по SHA256; тег `v0.5.0` не создан, `v0.5.0-dev.1` не изменён.
- 2026-12-23: **0.5.1 (ESRZR-006)**: мост читает live-пороги ESR 2.6.2 из `ESRNativeCore.dll` (read-only RVA 0x470d0 с fingerprint-проверкой); offline-тесты `bridge_tests` 49/49, `hook_tests` 33/33; CI run `51420308855` (`b4e94c4`), runtime `83004d4a…` 145 163 Б, core `72e72bb6…`, ASI `6c023602…`. Владелец установил 0.5.1 через Vortex (`ue4sscombo`, ESRZR-005 VERIFIED) и проверил GOG: `CORE start version=0.5.1 build=release`, `thresholds=esr-live(2.6.2)`, после MCM Legend=30000 `state tier=7`, `next_rank_experience=30000`, титулы NPC визуально корректны (ESRZR-006 VERIFIED). Итог 98/100: остались 2 балла за повторный прогон 0.5.1 на GOG ASI/Steam UE4SS+ASI либо waiver; draft v0.5.1 подготовлен для публикации владельцем.
