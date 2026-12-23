# Матрица проверок ESR - ZoneRanking Integration Bridge

Проверенный игровой кандидат: CI-артефакт коммита
`dba78c747037845549e038f313b5dd93cd31a503` (GitHub Actions run `51306377281`).
Core `ESRZoneRankingBridgeCore.dll`: 166 400 Б, SHA256
`65be20f3a251d2913db67bd953561f5b6a4325040f5138863e01de7aaf122d51`;
ASI `ESRZoneRankingBridge.asi`: 103 936 Б, SHA256
`1d8ff55db03317d1e043e80e7156af1e5b7aee30ddd515be113bc63805ee171b`;
runtime ZIP `9cc543e5953688776b2a0f6f460fde76a5944c20a502069ca616ef834d44d325`.
Локальная сборка того же коммита имеет иные хеши (`8c66615b…`/`c0af2219…`) из-за
недетерминированной линковки MSVC; в игре проверялся CI-артефакт.
Цель: `ZoneRankingAsi` 1.4.5 SHA256
`2a51122ed4cd61060b459629a9cbb204ac4b5b35470e6f4068d99f3f62cd34d2`.

| ID | Проверка | Статус | Доказательство |
|---|---|---|---|
| B01 | Локальная сборка x64 (`build.ps1`) | PASS | MSVC BuildTools, `build\out\ESRZoneRankingBridgeCore.dll`, `.asi` |
| B02 | Unit-тесты парсинга ESR state и порогов | PASS (40/40) | `build\out\bridge_tests.exe`, `RESULT failures=0` |
| B03 | Синтетические hook-тесты (7 call-site, очки, титулы строк/сводки, пороги NPC, подсказки, restore, negative control) | PASS (32/32) | `build\out\hook_tests.exe`, `RESULT failures=0` |
| B04 | Проверка реального `ZoneRankingAsi` 1.4.5 (ASI-архив и UE4SS-архив, один SHA256) | PASS | `tests/verify_zoneranking_patterns.py` → `RESULT PASS` для обоих файлов |
| B05 | Загрузка core как обычной DLL, экспорт `luaopen_esrbridge`, чтение state | PASS (loader smoke на dev-машине) | ctypes: `rc=0`, `CORE start`, `STATE xp=27107 tier=8 lang=ru title="Легенда"`, `CORE stopped` |
| B06 | GitHub Actions CI: сборка, тесты, артефакты | PASS | run `51306377281` (job `158493982819`) SUCCESS на `dba78c7…`; runtime ZIP 143 666 Б `9cc543e5…` с `Stalker2/` в корне; source ZIP 44 573 Б `f8e8492d…`; исходники/логи/PDB в runtime отсутствуют |
| G01 | GOG, ZoneRanking UE4SS + ESR UE4SS + Lua-мост: реальный запуск, `PATCH installed`, `HOOK ...` | PASS | `evidence-0.5.0-20261223/gog-ue4ss-bridge/`: `bridge.log` 801 Б `7aba5dcf…` — `PATCH installed ... sites=7`, `HOOK player points`, `HOOK row title`, `HOOK summary title`; `ZoneRankingAsi.log` `ranking page attached: true` |
| G02 | GOG, видимая вкладка «Рейтинг» (UE4SS): очки/титул игрока из ESR, портреты, подсказка RU | PASS (видимый desktop-ввод, не DeskDive MCP) | `gog-ue4ss-bridge/ranking_ui.png` и `final.png`: `#6 Скиф — 27 107 Очки`, «Легенда (8/8)» в сводке и строке, подсказка «Откройте вкладку «Статистика»…», портреты отрисованы |
| G03 | GOG, ZoneRanking ASI + ESR ASI + `ESRZoneRankingBridge.asi` через `dsound.dll` (UE4SS отключён): запуск, `PATCH installed`, `HOOK ...` | PASS | `gog-asi-bridge/bridge.log` 896 Б `735a4439…` — `PATCH installed ... sites=7`, все 3 `HOOK`; `ZoneRankingAsi.log` `ranking page attached: true`, `real statistics read from the PDA (910 stalker kills, 433 mutant kills, 53.5 h)` |
| G04 | GOG, видимая вкладка «Рейтинг» (ASI): очки/титул игрока из ESR, титулы NPC по порогам ESR, портреты, подсказка RU | PASS (видимый desktop-ввод) | `gog-asi-bridge/final.png`: `#6 Скиф — 27 107 Очки`, «Легенда (8/8)», подсказка «Опыт и ранг берутся из ExpSystemRanks.»; NPC: 20 059 → Мастер (7/8), 12 217 → Эксперт (6/8), 7 773 → Профи (4/8), 5 889 → Профи (4/8), 4 277 → Опытный (3/8); портреты `portraits set: 4, without picture: 0` |
| G05 | Контроль без моста (та же копия, оригинальный `ZoneRankingAsi.asi`): нативное поведение и сравнение UI | PASS (baseline) | `gog-asi-baseline/`: 27 693 Очки, «Мастер (7/8)», NPC 20 059 → Эксперт (6/8), 12 217 → Ветеран (5/8), 7 773 → Ветеран (5/8), 4 277 → Профи (4/8); подтверждено, что переполнение строки фракции и подрезанная верхняя строка списка есть и без моста (особенность вёрстки ZoneRanking 1.4.5) |
| G06 | Негативный сценарий в игре (fail-closed): несовместимое ядро ZoneRanking → патч не ставится, игра работает | PASS | `gog-asi-negative-fail-closed/`: `bridge.log` 530 Б `345af46d…` — `PATCH validation failed ... mask=0x2000000`, нет `PATCH installed`/`HOOK`; мир/КПК/вкладка «Рейтинг» работают (`ranking page attached: true`, 27 693 очка, «Мастер (7/8)», нативные титулы NPC); `final.png` `ff93fef1…` |
| G07 | Steam, обе редакции ZoneRanking | NOT RUN | Вторичная платформа; после GOG/перед релизом |
| G08 | Изменение порогов ESR в MCM (нестандартные) | BLOCKED | ESR 2.6.2 state не содержит порогов; мост поддерживает опциональные `threshold_*`, но их источник пока не публикуется |
| G09 | Видимая проверка именно через DeskDive MCP | NOT RUN (MCP недоступен в сессии) | В сессии отсутствовали инструменты `deskdive.*`; видимые проверки выполнены активным окном/`keybd_event` внутри своего turn-слота; ограничение зафиксировано |
| G10 | Смена языка игры, новая кампания, полный набор сценариев Stage C | NOT RUN | Следующая стадия; offline-тесты RU/EN подсказок и UTF-8 PASS |

## Замечания

- Все PASS B01–B06 относятся к compile/host/offline-проверкам или загрузке DLL вне игры;
  они не заменяют GAME-PASS.
- G01–G05 — реальные игровые проверки GOG в изолированной копии с захватом `turn.lock`;
  видимый ввод выполнялся в активное окно игры, скриншоты сняты `PrintWindow`.
- В минимальной изолированной копии ESR 2.6.2 оставляет state `pending` из-за
  `ANALYTICS_LAYOUT_AMBIGUOUS` (`XP_SOURCE_FAILURE_MASK=512`); после выхода в мир
  подкладывался реальный готовый `ExpSystemRanks_State.txt` ESR 2.6.2. Это ограничение
  тестового окружения ESR, а не дефект моста; мост корректно сохранил последний
  валидный снимок при последующей перезаписи state в `pending`.
- Подробный отчёт: `quality/results/2026-12-23-bridge-0.5.0-gog-game-tests.md`.
