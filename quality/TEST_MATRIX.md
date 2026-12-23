# Матрица проверок ESR - ZoneRanking Integration Bridge

Сборка-кандидат: core `0.5.0-dev`, SHA256 ядра `8c66615b54ea21e5bf526f01631c0c1939eb73b60fb48a0c6e64f991c948c00e`,
ASI-обёртка `c0af22198779624edadeac6244127a29bc78d063aa97a3fe59226e2f0e8a6779`.
Цель: `ZoneRankingAsi` 1.4.5 SHA256 `2a51122ed4cd61060b459629a9cbb204ac4b5b35470e6f4068d99f3f62cd34d2`.

| ID | Проверка | Статус | Доказательство |
|---|---|---|---|
| B01 | Локальная сборка x64 (`build.ps1`) | PASS | MSVC BuildTools, `build\out\ESRZoneRankingBridgeCore.dll`, `.asi` |
| B02 | Unit-тесты парсинга ESR state и порогов | PASS (40/40) | `build\out\bridge_tests.exe`, `RESULT failures=0` |
| B03 | Синтетические hook-тесты (7 call-site, очки, титулы строк/сводки, пороги NPC, подсказки, restore, negative control) | PASS (32/32) | `build\out\hook_tests.exe`, `RESULT failures=0` |
| B04 | Проверка реального `ZoneRankingAsi` 1.4.5 (ASI-архив и UE4SS-архив, один SHA256) | PASS | `tests/verify_zoneranking_patterns.py` → `RESULT PASS` для обоих файлов |
| B05 | Загрузка `ESRZoneRankingBridgeCore.dll` как обычной DLL, экспорт `luaopen_esrbridge`, чтение state | PASS (loader smoke на dev-машине) | ctypes: `rc=0`, лог `CORE start`, `STATE xp=27107 tier=8 lang=ru title="Легенда"`, `CORE stopped` |
| G01 | GOG, ZoneRanking UE4SS + ESR UE4SS + мост: запуск игры, `PATCH installed`, `HOOK ...` в логе | NOT RUN | Ожидание turn.lock (слот OpenCode-PDA занят) |
| G02 | GOG, видимая проверка вкладки «Рейтинг»: очки = ESR XP, титул игрока = ESR, титулы NPC по очкам | NOT RUN | Требует DeskDive внутри своего turn-слота |
| G03 | GOG, ZoneRanking ASI + ESR ASI + `ESRZoneRankingBridge.asi`: загрузка через ASI-загрузчик, `PATCH installed` | NOT RUN | Требует отдельной раскладки ASI-редакции |
| G04 | Steam, обе редакции ZoneRanking | NOT RUN | Вторичная платформа; после GOG |
| G05 | Изменение порогов ESR в MCM (нестандартные) | BLOCKED | ESR 2.6.2 state не содержит порогов; мост поддерживает опциональные `threshold_*`, но их источник пока не публикуется |
| G06 | Негативный сценарий: несовместимый/подменённый билд ZoneRanking | NOT RUN IN GAME (host negative control PASS) | `validation_negative_control_bad_pattern` проверяет отказ |

## Замечания

- Все PASS выше относятся к compile/host/offline-проверкам или загрузке DLL вне игры; они не заменяют GAME-PASS.
- Реальные игровые тесты должны выполняться только после захвата `C:\Users\РусланПК\Documents\Stalker2-TestTurn\turn.lock` и проверки отсутствия чужих `Stalker2*`.
