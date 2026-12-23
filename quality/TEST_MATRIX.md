# Матрица проверок ESR - ZoneRanking Integration Bridge

Финальный проверенный кандидат: коммит
`547d2e0000cdf9c9b31dabf5062353c0b1e0bb9e`, GitHub Actions run
`51389004563` (SUCCESS).
- runtime ZIP `dist/ci-51389004563-runtime.zip`: 143 870 Б, SHA256
  `3b8f0b730dd0a990887fe2e0344d22b994d3d4661608089c4be1161f1e5fefeb`;
- core внутри runtime: 166 912 Б, SHA256
  `8b40f05a11c19ece65a8f68688c86260e7bd3416c01a71ebb2bfe118a6a4c868`;
- ASI внутри runtime: 103 936 Б, SHA256
  `c90b70b978e0ad3c79e3c10e04ae43f4e616c07830d79a62a299070e3879450e`;
- source ZIP `dist/ci-51389004563-source.zip`: 57 997 Б, SHA256
  `622b6ceb908b4a46bc13472ff59871575908d24364aacef1796096b154f25a08`;
- цель: `ZoneRankingAsi` 1.4.5 SHA256
  `2a51122ed4cd61060b459629a9cbb204ac4b5b35470e6f4068d99f3f62cd34d2`.
Ранее проверенный кандидат `dba78c747037845549e038f313b5dd93cd31a503`
(run `51306377281`; core `65be20f3…`, ASI `1d8ff55d…`) сохранён в истории
как Stage A; результаты ниже для финального `547d2e0`, если не указано иное.

| ID | Проверка | Статус | Доказательство |
|---|---|---|---|
| B01 | Локальная сборка x64 (`build.ps1`) | PASS | MSVC BuildTools, `build\out\ESRZoneRankingBridgeCore.dll`, `.asi` |
| B02 | Unit-тесты парсинга ESR state и порогов | PASS (40/40) | `bridge_tests.exe`, `RESULT failures=0` |
| B03 | Синтетические hook-тесты (7 call-site, очки, титулы, пороги NPC, подсказки, restore, negative control, fallback при невалидном state) | PASS (33/33) | `hook_tests.exe`, `RESULT failures=0`; добавлены `*_invalid_state*`/`summary_unknown_native_fallback` |
| B04 | Проверка реального `ZoneRankingAsi` 1.4.5 (ASI и UE4SS файлы) | PASS | `verify_zoneranking_patterns.py` → `RESULT PASS` для обоих файлов |
| B05 | GitHub CI build + tests + artifacts | PASS | run `51389004563` SUCCESS на `547d2e0`; runtime ZIP `3b8f0b73…` содержит `Stalker2/` в корне и README; source ZIP `622b6ceb…` с `ESR-ZoneRanking-Bridge-0.5.0-dev/`; PDB/логов/промежуточных файлов нет |
| B06 | Публикация test-candidate prerelease `v0.5.0-dev.1` и проверка публичных asset'ов без авторизации | PASS | GitHub prerelease <https://github.com/1Hels/ESR-ZoneRanking-Bridge/releases/tag/v0.5.0-dev.1> (release id `494962838`, tag на `88f6e74`, `prerelease=true`, `draft=false`); все 6 asset'ов: HTTP 200, размеры и SHA256 совпали с локальными (`runtime.zip` `3b8f0b73…` 143 870 Б; `UE4SS.zip` `16add259…` 88 922 Б; `source.zip` `22d02e19…` 63 179 Б; `.asi` `c90b70b9…` 103 936 Б; core `8b40f05a…` 166 912 Б; отчёт `f7cdd38a…` 10 454 Б) |
| G01 | GOG UE4SS (2.1.0): загрузка, `PATCH installed`, все HOOK, видимый UI RU | PASS | `evidence-0.5.0-20261223/gog-ue4ss-bridge/` (core `65be20f3…`): `PATCH ... sites=7`, HOOK, `#6 27 107 Очки`, «Легенда (8/8)», подсказка RU, портреты |
| G02 | GOG ASI (2.1.0): загрузка через `dsound.dll` без UE4SS, все HOOK, видимый UI RU, пороги NPC | PASS | `evidence-0.5.0-20261223/gog-asi-bridge/` (core `65be20f3…`): `#6 27 107 Очки`, «Легенда (8/8)», NPC 20 059→Мастер 7/8, 12 217→Эксперт 6/8, 7 773→Профи 4/8, 4 277→Опытный 3/8 |
| G03 | GOG контроль без моста: нативное поведение и вёрстка | PASS | `gog-asi-baseline`: 27 693 Очки, «Мастер (7/8)», нативные пороги NPC; переполнение строки фракции/подрезанная строка есть без моста (ESRZR-003) |
| G04 | GOG in-game fail-closed (повреждённый указатель `ar` tier 8) | PASS | `gog-asi-negative-fail-closed`: `PATCH validation failed ... mask=0x2000000`, нет `PATCH installed`/HOOK; нативная вкладка работает (27 693, «Мастер (7/8)») |
| G05 | GOG ASI финальным ядром `8b40f05a…` (RU, valid state 27107) | PASS | `evidence-stage-c-20261223/gog-asi-final/`: `PATCH ... sites=7`, HOOK points/row/summary, `place 6 of 30: you 27107 points`, `final.png` SHA256 `1b7aa257…`, реальная статистика 910/433/53.5h |
| S01 | Steam 2.1.5, UE4SS, финальное ядро: запуск изолированной копии, `PATCH installed`, HOOK, видимый UI | PASS | `evidence-stage-c-20261223/steam-ue4ss-final/`: `STATE xp=27107 tier=8 lang=ru title="Легенда"`, `PATCH ... sites=7`, все HOOK; `final.png` SHA256 `2f4b4176…`: `#24 27 107 Очки`, «Легенда (8/8)», подсказка RU, портреты; мир загружен из Steam save |
| S02 | Steam 2.1.5, ASI, финальное ядро: запуск изолированной копии, live-обновление state ESR, HOOK, видимый UI | PASS | `evidence-stage-c-20261223/steam-asi-final/`: ESR ASI пересчитал state `27107→534 tier=1`, мост применил `STATE XP changed 27107 -> 534`; HOOK points/row/summary; `ranking.png`/`final.png`: `#921 534 Очки`, «Новичок (1/8)», NPC-титулы по ESR; SHA256 final `2809a82e…` |
| S03 | Steam: загрузка существующего сохранения / reload | PASS | Steam UE4SS 19:28 и 20:12 загрузили сохранение в мир (`real stalkers`, `ranking page attached`); в Steam UE4SS F5-сохранение отмечено ZoneRanking (`save game noticed - statistics stored`), повторный запуск загрузил сохранение; F9 в том же процессе не подтверждён визуально (ограничение метода ввода) |
| S04 | GOG EN-локализация, финальное ядро: английский UI, титул Legend, подсказка EN, NPC-титулы EN | PASS | `gog-lang-en-final/`: `ranking: language: en, names: en`; скриншот: `Ranking of the Zone`, `Zone rank: Legend (8/8)`, `27,107 Points`, подсказка `Open the Statistics tab to refresh ExpSystemRanks XP.`, NPC `Expert (6/8)`/`Veteran (5/8)`/`Professional (4/8)`/`Experienced (3/8)` |
| S05 | GOG отсутствие `ExpSystemRanks_State.txt` (fail-before / pass-after ESRZR-004) | PASS после исправления | до: `gog-no-state-prefix/final.png` — `#30 ? Очки`, «Новичок (1/8)»; после core `8b40f05a…`: `gog-no-state/final.png` — `#6 27 693 Очки`, «Мастер (7/8)», нативная подсказка, NPC-титулы по ESR; `hook_tests` 33/33 |
| S06 | GOG чистая копия профиля + новая кампания + DLC-контент | PASS | `gog-new-campaign/`: профиль без сохранений и state; DLC-экран (`Дополнительный контент`) присутствует; выбор «Играть с начала» → сложность «Новичок» → подтверждение; мир загружен (`real stalkers: 898`, `0 s played`), мост `PATCH installed`, `STATE waiting`; без крашей |
| S07 | DLC-метаданные в изолированной GOG-копии | PASS (тестовое окружение) | после копирования 28 GOG-файлов (`goggame-*.info/.hashdb`, `goggame-galaxyFileList.ini`, …) DLC определяется, сохранение с DLC загружается (S04/S05/S06, `gog-new-campaign` показывает DLC-экран) |
| S08 | Видимая проверка через DeskDive MCP (строгая) | BLOCKED | приватный `deskdive.exe mcp --headless` не стартует: `runtime.lock` удерживает посторонний общий `deskdive.exe mcp`; его не убивали. Видимые проверки выполнены активным окном/`PrintWindow` внутри своего `turn.lock` |
| S09 | Негативный/несовместимый билд ZoneRanking (G06) | PASS | см. G04; host negative control также PASS |
| S10 | Steam и GOG: полный Stage C релиз | PASS (тесты) / ожидает Stage B и одобрения владельца | GOG UE4SS/ASI и Steam UE4SS/ASI проверены финальным ядром (G05, S01, S02, S04-S06); публикация prerelease/Release не выполнялась |

## Замечания

- Все PASS получены в изолированных копиях `D:\ESR-ZBR-Test\`; оригинальные установки Steam/GOG не изменялись.
- Очередь `TurnQueue` v2 использовалась для всех прогонов; `status.json`/`turn.lock` велись helper’ом; процессы регистрировались (`Start/Register-Stalker2TurnProcess`), heartbeat обновлялся.
- В минимальной изолированной копии ESR 2.6.2 оставляет state `pending`/не пишет state; для проверки моста использовался реальный готовый state ESR 2.6.2, а также отдельный сценарий без state.
- Строгая DeskDive MCP-проверка (S08) остаётся внешним ограничением сессии; она не заменяет и не отменяет видимые проверки, но должна быть выполнена в слоте со свободным `runtime.lock`, если владелец требует именно MCP-протокол.
