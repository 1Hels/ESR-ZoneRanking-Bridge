# Рабочие элементы ESR - ZoneRanking Integration Bridge

| ID | Операция | Вес | Баллы | Статус | Доказательства | Остаток / ответственный |
|---|---|---:|---:|---|---|---|
| ZR-W01 | Реверс-анализ ядра ZoneRankingAsi 1.4.5 | 15 | 15 | DONE (offline+game) | `docs/TECHNICAL.md`, `verify_zoneranking_patterns.py` PASS на SHA `2a51122e…` | — |
| ZR-W02 | Реализация ядра и офлайн-тесты | 25 | 25 | DONE (compile+host+game) | `bridge_tests` 40/40, `hook_tests` 33/33; fallback ESRZR-004 исправлен (`547d2e0`), VERIFIED на release; HOOK в GOG/Steam | — |
| ZR-W03 | Обёртки загрузки ASI + UE4SS Lua | 15 | 15 | DONE (game) | `src/asi_entry.cpp`, `mod/Scripts/main.lua`; GOG/Steam UE4SS и ASI, `PATCH installed sites=7` | — |
| ZR-W04 | Vortex-упаковка и GitHub CI | 5 | 3 | PARTIAL | run `51306377281` (Stage A), `51389004563` (`547d2e0`), `51396763111` (release `740cc53`) SUCCESS; release runtime `40580851…`, core `7182cd16…`, ASI `d0a1d8bd…`; **ESRZR-005:** Vortex классифицировал runtime как scripts и не развернул core/ASI; исправление — маркер `VortexComboMarker.pak` + перепаковка (`b9410af5…` / `562184c1…`, те же бинарники) | 2 балла: фактическая установка исправленного runtime ZIP через Vortex на GOG и подтверждение владельцем (Issue #1) |
| ZR-W05 | GOG UE4SS: реальный запуск + видимая проверка | 15 | 15 | DONE (GAME-TESTED) | RU/EN UI, HOOK, портреты, подсказки, missing state fallback (dev+release), clean new campaign, release EN и reload | — |
| ZR-W06 | GOG ASI: реальный запуск + видимая проверка | 15 | 15 | DONE (GAME-TESTED) | dev core `8b40f05a…` и release core `7182cd16…`: HOOK, «Легенда (8/8)», NPC-пороги ESR; baseline и negative | — |
| ZR-W08 | GOG ASI in-game fail-closed negative | 2 | 2 | DONE (GAME-TESTED) | `gog-asi-negative-fail-closed`: `mask=0x2000000`, нет `PATCH installed`/HOOK; нативная вкладка работает | — |
| ZR-W07 | Steam / дополнительные сценарии Stage C | 8 | 8 | DONE (GAME-TESTED) | Steam 2.1.5 UE4SS/ASI dev и release; live state `27107→534`; EN; missing state fail-before/pass-after; new campaign; in-session reload через LOAD (dev+release); strict DeskDive MCP observe через зарегистрированный приватный `deskdive.exe` PID 26604; release-билд `build=release` | Публикация draft release `v0.5.0` — решение/действие владельца |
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
- 2026-12-23: **ESRZR-005** (Issue #1): Vortex определил runtime ZIP как `stalker2heartofchornobyl-scripts` и развернул только `main.lua`, без core/ASI; на GOG видимый рейтинг остался нативным (24 805 / «Мастер (7/8)»). Причина: в архиве есть `.lua`+`Scripts`, нет `.pak`; `installScripts` игнорирует `Stalker2\Binaries\Win64`. Исправление: маркер `packaging/VortexComboMarker.pak` (0 Б, копируется в Win64) заставляет Vortex выбрать `ue4sscombo` (приоритет 29, полное дерево `Stalker2/`); runtime ZIP перепакован из точных бинарников `7182cd16…`/`d0a1d8bd…` → `b9410af5…` 140 801 Б; UE4SS ZIP → `562184c1…` 88 992 Б. Статус FIXED-IN-SOURCE; нужна фактическая переустановка через Vortex на GOG; оценка снижена до 98/100.
