# Рабочие элементы ESR - ZoneRanking Integration Bridge

| ID | Операция | Вес | Баллы | Статус | Доказательства | Остаток / ответственный |
|---|---|---:|---:|---|---|---|
| ZR-W01 | Реверс-анализ ядра ZoneRankingAsi 1.4.5 | 15 | 15 | DONE (offline+game) | `docs/TECHNICAL.md`, `tests/verify_zoneranking_patterns.py` PASS на SHA `2a51122e…` | — |
| ZR-W02 | Реализация ядра и офлайн-тесты | 25 | 25 | DONE (compile+host+game) | `src/bridge_core.cpp`, `src/esr_state.cpp`; CI core `65be20f3…`; `bridge_tests.exe` 40/40, `hook_tests.exe` 32/32; оба HOOK и fail-closed в GOG | — |
| ZR-W03 | Обёртки загрузки ASI + UE4SS Lua | 15 | 15 | DONE (game) | `src/asi_entry.cpp`, `mod/Scripts/main.lua`; реальный GOG UE4SS `package.loadlib` и ASI через `dsound.dll`: `PATCH installed ... sites=7` в обеих редакциях | — |
| ZR-W04 | Vortex-упаковка и GitHub CI | 5 | 5 | DONE (CI+artifact verified) | run `51306377281` SUCCESS на `dba78c7…`; runtime ZIP `9cc543e5…` с `Stalker2/` в корне, source ZIP `f8e8492d…`; CI-артефакт использован в игре; docs-коммит `7caa4ee` — run `51335992939` SUCCESS | — |
| ZR-W05 | GOG UE4SS: реальный запуск + видимая проверка | 15 | 15 | DONE (GAME-TESTED) | `evidence-0.5.0-20261223/gog-ue4ss-bridge/`: `PATCH installed sites=7`, `HOOK player points/row title/summary title`, `#6 Скиф 27 107 Очки`, «Легенда (8/8)», подсказка RU, `ranking_ui.png`/`final.png` | Строгая DeskDive MCP-проверка вынесена в ZR-W07 (MCP был недоступен) |
| ZR-W06 | GOG ASI: реальный запуск + видимая проверка | 15 | 15 | DONE (GAME-TESTED) | `evidence-0.5.0-20261223/gog-asi-bridge/`: UE4SS отключён, `dsound.dll`+`ZoneRankingAsi.asi`+`ESRZoneRankingBridge.asi`; все HOOK, `#6 Скиф 27 107 Очки`, «Легенда (8/8)», NPC-титулы по ESR-порогам, подсказка RU, портреты; baseline без моста и negative fail-closed | — |
| ZR-W08 | GOG ASI in-game fail-closed negative | 2 | 2 | DONE (GAME-TESTED) | `evidence-0.5.0-20261223/gog-asi-negative-fail-closed/`: `PATCH validation failed ... mask=0x2000000`, нет `PATCH installed`/`HOOK`; игра/КПК/вкладка «Рейтинг» работают, нативные 27 693 очка и «Мастер (7/8)» | Выделено 2 балла из блока ZR-W07 (10→8), общий вес сохранён 100 |
| ZR-W07 | Steam и дополнительные сценарии Stage C | 8 | 0 | NOT RUN | — | Steam UE4SS/ASI, смена языка игры, новая кампания/reload, DeskDive MCP-проверка; ответственный — владелец/агент |
| **Итого** | | **100** | **92** | | | |

## Журнал

- 2026-12-23: создан проект, восстановлен исторический архив v0.4.0 в `C:\Users\РусланПК\Downloads\ExpSystemRanks_-_ZoneRanking_Integration_Patch_v0.4.0_recovered.zip` (SHA256 `7fe2b21d6c7fa585170dbb779b40274e4635432422fff3fc74a0510d4b9aa154`).
- 2026-12-23: подтверждено совпадение ядра UE4SS и ASI редакций ZoneRanking 1.4.5 (SHA256 `2a51122e…`).
- 2026-12-23: собран offline-кандидат 0.5.0-dev; локальные core `8c66615b…`, ASI `c0af2219…`; тесты 40/40 и 32/32.
- 2026-12-23: GitHub CI run `51306377281` SUCCESS на `dba78c7…`; скачаны runtime ZIP `9cc543e5…` (core `65be20f3…`, ASI `1d8ff55d…`) и source ZIP `f8e8492d…`; проверены корень `Stalker2/` и PE x64.
- 2026-12-23: скрытый GOG UE4SS smoke подтвердил загрузку Lua-обёртки, `PATCH installed sites=7`, чтение state; затем видимые GOG-прогоны внутри `turn.lock`:
  - UE4SS: все 3 HOOK, `#6 Скиф 27 107 Очки`, «Легенда (8/8)», подсказка RU, портреты; PASS.
  - ASI (UE4SS отключён, `dsound.dll`): все 3 HOOK, `#6 Скиф 27 107 Очки`, «Легенда (8/8)», NPC-титулы по ESR-порогам (20 059 → Мастер 7/8 и т.д.), подсказка RU, портреты; PASS.
  - контроль без моста: 27 693 Очки, «Мастер (7/8)», нативные NPC-титулы; подтверждена особенность вёрстки ZoneRanking 1.4.5 (переполнение строки фракции/подрезанная верхняя строка) без моста.
- 2026-12-23: зафиксированы `quality/results/2026-12-23-bridge-0.5.0-gog-game-tests.md`, `TEST_MATRIX.md`, `DEFECT_REGISTER.md` (ESRZR-001 GAME-TESTED, ESRZR-003 — наблюдение вне моста); коммит `7caa4eec2588303358b11411f4eff1a6bf15ca6c`, CI run `51335992939` SUCCESS; артефакты `1ce38809…` (runtime 143 668 Б, core `93cab9bb…`, ASI `6b785811…`) и `f799c7b9…` (source).
- 2026-12-23: очки 50→90 (ZR-W03 +7, ZR-W04 +3, ZR-W05 +15, ZR-W06 +15).
- 2026-12-23: ZR-W08 GOG ASI in-game fail-closed PASS (испорчен указатель языка `ar` tier 8, `mask=0x2000000`; игра и нативная вкладка «Рейтинг» работают; `final.png ff93fef1…`); вес ZR-W07 10→8 с выделением ZR-W08 (2) и обоснованием — проверка проведена и закрывает отдельный негативный сценарий; очки 90→92.
