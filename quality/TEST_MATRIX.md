# Матрица проверок ESR - ZoneRanking Integration Bridge

## Кандидат 0.5.1 (исправление live-порогов ESRZR-006)

- Код: коммит `b4e94c448673841a263e54e1aea9495e60ab5477` (ветка `dev/0.5.0-bridge`),
  GitHub Actions run `51420308855` (SUCCESS); `version=0.5.1 build=release`.
- Runtime artifact CI `dist/ci-51420308855-runtime.zip`: 145 163 Б, SHA256
  `83004d4ac11130bb1c226cab1fcaaf4b8aafc966fea4bde17a425f3ed8f8be41`
  (`Stalker2/` в корне, `VortexComboMarker.pak`).
- Core: 167 936 Б, SHA256 `72e72bb6c9fe1babe8a64a3fe9a1bb6af4daf0ec9ae74deaccaa5e605654c0eb`.
- ASI: 103 936 Б, SHA256 `6c023602fa8f8adfa6dc337eb9176ba23aee9126061c41a285e4f9983981e128`.

| ID | Проверка | Статус | Доказательство |
|---|---|---|---|
| B09 | Unit-тесты ESR state + native-image порогов ESR 2.6.2 | PASS (49/49) | `bridge_tests.exe`: `native_image_thresholds_read`, `native_image_wrong_timestamp_rejected`, `native_image_non_increasing_rejected`, `native_image_magic_mismatch_rejected`, `custom_legend_24000/29493/29999 -> tier6`, `custom_legend_30000 -> tier7` |
| B10 | Синтетические hook-тесты (7 call-site, custom-пороги NPC, fallback) | PASS (33/33) | `hook_tests.exe`, включая `row_npc_custom_thresholds` |
| B11 | CI 0.5.1 build + tests + artifacts | PASS | run `51420308855` SUCCESS на `b4e94c4`; runtime ZIP `83004d4a…` 145 163 Б; core `72e72bb6…`; ASI `6c023602…`; маркер в архиве |
| B12 | Реальное чтение порогов из `ESRNativeCore.dll` 2.6.2 (`e71329bf…`) | PASS (host harness) | Загружен реальный DLL, production-функция вернула `0,2000,3000,5000,8000,12000,17000,24000` |
| R08 | Vortex-установка `ESR-ZoneRanking-Bridge-0.5.1-runtime.zip` на GOG (ESRZR-005) | PASS | `vortex.log`: `determined mod type ... "stalker2heartofchornobyl-ue4sscombo"`, install/deploy success; в `Win64` core `72e72bb6…`, ASI `6c023602…`, `VortexComboMarker.pak`; `ESRZR-005 VERIFIED` |
| R09 | GOG 2.1.0 UE4SS 0.5.1: live-пороги MCM для NPC (ESRZR-006) | PASS | `ESRZoneRankingBridge.log`: `22:39:16 CORE start version=0.5.1 build=release`, `PATCH ... sites=7`; `22:43:03 STATE ... thresholds=esr-live(2.6.2)`; `22:50:26 STATE xp=27107 tier=7 lang=ru title="Мастер" thresholds=esr-live(2.6.2)`; state `next_rank_experience=30000`, `gamma_tier=7`; ошибок/отката нет; владелец визуально подтвердил титулы NPC (24 000–29 999 — «Мастер (7/8)», 30 000+ — «Легенда (8/8)»); `ESRZR-006 VERIFIED` |
| R10 | Повторный прогон 0.5.1: GOG ASI, Steam UE4SS/ASI | NOT RUN | 0.5.0-матрица (ниже) PASS; 0.5.1 изменение — общее ядро; требуется прогон либо waiver владельца |
| R11 | Публикация stable release `v0.5.1` | ожидает владельца | Draft release `v0.5.1` готовится; `v0.5.0` draft не публиковался; публичного тега `v0.5.1` нет; `v0.5.0-dev.1` не изменён |

## Финальный release-билд 0.5.0 (история)

- Код: коммит `740cc5313edcd0217b588c0382f36e89c8b1795c` (ветка `dev/0.5.0-bridge`),
  GitHub Actions run `51396763111` (SUCCESS); `build=release`.
- Runtime artifact `dist/ci-51396763111-runtime.zip`: 143 931 Б, SHA256
  `405808518afbc4ae942683b81d5ea32ffa29c1e5a0f7fb578b9164ac94dd398e`
  (`Stalker2/` и `README_ESR_ZoneRanking_Bridge.txt` в корне).
- Core: 166 912 Б, SHA256
  `7182cd1668cbe741b8bec0c66b7d8c3ce17b29f54bf88bc40320ea44ff20c72d`.
- ASI: 103 936 Б, SHA256
  `d0a1d8bd5c2c6fccc955e98ee27e3b49a65daba6c21d276929bb61f772cdb72d`.
- Source artifact `dist/ci-51396763111-source.zip`: 66 503 Б, SHA256
  `5cbeb96fa576697db90024a04c7bb3a6260b797567332576a7be7b66997e6ede`,
  корень `ESR-ZoneRanking-Bridge-0.5.0/`.
- Цель: `ZoneRankingAsi` 1.4.5 SHA256
  `2a51122ed4cd61060b459629a9cbb204ac4b5b35470e6f4068d99f3f62cd34d2`.
- В release-билде относительно проверенного dev-ядра `547d2e0` изменены только
  строка стадии сборки (`build=release`), имена release-архивов в `package.ps1` и README;
  логика ядра не менялась. Ранее проверенные кандидаты (`dba78c7`, `547d2e0`,
  prerelease `v0.5.0-dev.1`) сохранены в истории.

| ID | Проверка | Статус | Доказательство |
|---|---|---|---|
| B01 | Локальная сборка x64 (`build.ps1`) | PASS | MSVC BuildTools, `build\out\ESRZoneRankingBridgeCore.dll`, `.asi` |
| B02 | Unit-тесты парсинга ESR state и порогов | PASS (40/40) | `bridge_tests.exe`, `RESULT failures=0` (в CI run `51396763111`) |
| B03 | Синтетические hook-тесты (7 call-site, очки, титулы, пороги NPC, подсказки, restore, negative control, fallback при невалидном state) | PASS (33/33) | `hook_tests.exe`, `RESULT failures=0`; добавлены `*_invalid_state*`/`summary_unknown_native_fallback` |
| B04 | Проверка реального `ZoneRankingAsi` 1.4.5 (ASI и UE4SS файлы) | PASS | `verify_zoneranking_patterns.py` → `RESULT PASS` для обоих файлов |
| B05 | GitHub CI build + tests + artifacts (dev Stage C) | PASS | run `51389004563` SUCCESS на `547d2e0`; runtime ZIP `3b8f0b73…` содержит `Stalker2/` в корне и README; source ZIP `622b6ceb…` с `ESR-ZoneRanking-Bridge-0.5.0-dev/`; PDB/логов/промежуточных файлов нет |
| B06 | Публикация test-candidate prerelease `v0.5.0-dev.1` и проверка публичных asset'ов без авторизации | PASS | GitHub prerelease <https://github.com/1Hels/ESR-ZoneRanking-Bridge/releases/tag/v0.5.0-dev.1> (release id `494962838`, tag на `88f6e74`, `prerelease=true`, `draft=false`); все 6 asset'ов: HTTP 200, размеры и SHA256 совпали с локальными (`runtime.zip` `3b8f0b73…` 143 870 Б; `UE4SS.zip` `16add259…` 88 922 Б; `source.zip` `22d02e19…` 63 179 Б; `.asi` `c90b70b9…` 103 936 Б; core `8b40f05a…` 166 912 Б; отчёт `f7cdd38a…` 10 454 Б) |
| B07 | GitHub CI release-билда 0.5.0 (`build=release`) | PASS | run `51396763111` SUCCESS на `740cc53`; runtime ZIP `40580851…` 143 931 Б с `Stalker2/` в корне; core `7182cd16…` 166 912 Б; ASI `d0a1d8bd…` 103 936 Б; source ZIP `5cbeb96f…` 66 503 Б с корнем `ESR-ZoneRanking-Bridge-0.5.0/`; PE x64; тесты 40/40 и 33/33 в CI |
| B08 | Исправление Vortex-упаковки (ESRZR-005): маркер `VortexComboMarker.pak`, перепаковка runtime/UE4SS ZIP из точных проверенных бинарников | PARTIAL / ожидает Vortex-проверки | `packaging/VortexComboMarker.pak` + `package.ps1`; runtime ZIP `b9410af5…` 140 801 Б, UE4SS ZIP `562184c1…` 88 992 Б; внутри core/ASI/Lua `7182cd16…`/`d0a1d8bd…`/`1b34927e…`; по коду Vortex extension `testUe4ssCombo=true` (приоритет 29 > scripts 39); фактическая установка через Vortex на GOG ожидает проверки владельцем (Issue #1) |
| G01 | GOG UE4SS (2.1.0): загрузка, `PATCH installed`, все HOOK, видимый UI RU | PASS | `evidence-0.5.0-20261223/gog-ue4ss-bridge/` (core `65be20f3…`): `PATCH ... sites=7`, HOOK, `#6 27 107 Очки`, «Легенда (8/8)», подсказка RU, портреты |
| G02 | GOG ASI (2.1.0): загрузка через `dsound.dll` без UE4SS, все HOOK, видимый UI RU, пороги NPC | PASS | `evidence-0.5.0-20261223/gog-asi-bridge/` (core `65be20f3…`): `#6 27 107 Очки`, «Легенда (8/8)», NPC 20 059→Мастер 7/8, 12 217→Эксперт 6/8, 7 773→Профи 4/8, 4 277→Опытный 3/8 |
| G03 | GOG контроль без моста: нативное поведение и вёрстка | PASS | `gog-asi-baseline`: 27 693 Очки, «Мастер (7/8)», нативные пороги NPC; переполнение строки фракции/подрезанная строка есть без моста (ESRZR-003) |
| G04 | GOG in-game fail-closed (повреждённый указатель `ar` tier 8) | PASS | `gog-asi-negative-fail-closed`: `PATCH validation failed ... mask=0x2000000`, нет `PATCH installed`/HOOK; нативная вкладка работает (27 693, «Мастер (7/8)») |
| G05 | GOG ASI dev-ядром `8b40f05a…` (RU, valid state 27107) | PASS | `evidence-stage-c-20261223/gog-asi-final/`: `PATCH ... sites=7`, HOOK points/row/summary, `place 6 of 30: you 27107 points`, `final.png` SHA256 `1b7aa257…`, реальная статистика 910/433/53.5h |
| S01 | Steam 2.1.5, UE4SS, dev-ядро `8b40f05a…`: запуск, `PATCH installed`, HOOK, видимый UI | PASS | `evidence-stage-c-20261223/steam-ue4ss-final/`: `STATE xp=27107 tier=8 lang=ru title="Легенда"`, `PATCH ... sites=7`, все HOOK; `final.png` SHA256 `2f4b4176…`: `#24 27 107 Очки`, «Легенда (8/8)», подсказка RU, портреты; мир загружен из Steam save |
| S02 | Steam 2.1.5, ASI, dev-ядро `8b40f05a…`: live-обновление state ESR, HOOK, видимый UI | PASS | `evidence-stage-c-20261223/steam-asi-final/`: ESR ASI пересчитал state `27107→534 tier=1`, мост применил `STATE XP changed 27107 -> 534`; HOOK points/row/summary; `ranking.png`/`final.png`: `#921 534 Очки`, «Новичок (1/8)», NPC-титулы по ESR; SHA256 final `2809a82e…` |
| S03 | Steam/GOG: загрузка существующего сохранения; in-session reload | PASS | Steam/GOG загружают сохранения в мир (`real stalkers`, `ranking page attached`); F5-сохранение на dev-ядре отмечено ZoneRanking (`save game noticed - statistics stored`), повторный запуск загрузил сохранение; in-session reload через pause menu `LOAD` подтверждён на dev (`evidence-stage-c-20261223/gog-lang-en-f9`: `new world` 20:42:17, рейтинг после reload `#6 27,107 Points`/`Legend (8/8)`) и на release (`evidence-release-0.5.0-20261223/gog-ue4ss-en-reload`: `new world` 21:12:29, `ranking: new game world - ranking reset`). Выяснено: в игре Quick load на `F9` не назначен (в pause-меню только `F5 Quick save`), поэтому прежние попытки F9 не запускали загрузку |
| S04 | GOG EN-локализация, dev-ядро `8b40f05a…`: английский UI, титул Legend, подсказка EN, NPC-титулы EN | PASS | `gog-lang-en-final/`: `ranking: language: en, names: en`; скриншот: `Ranking of the Zone`, `Zone rank: Legend (8/8)`, `27,107 Points`, подсказка `Open the Statistics tab to refresh ExpSystemRanks XP.`, NPC `Expert (6/8)`/`Veteran (5/8)`/`Professional (4/8)`/`Experienced (3/8)` |
| S05 | GOG отсутствие state (fail-before / pass-after ESRZR-004), dev и release | PASS | до: `gog-no-state-prefix/final.png` — `#30 ? Очки`, «Новичок (1/8)»; после dev core `8b40f05a…`: `gog-no-state/final.png` — `#6 27 693 Очки`, «Мастер (7/8)», нативная подсказка, NPC-титулы ESR; `hook_tests` 33/33; release `evidence-release-0.5.0-20261223/gog-no-state/` подтвердил fallback на core `7182cd16…` |
| S06 | GOG чистая копия профиля + новая кампания + DLC-контент | PASS | `gog-new-campaign/`: профиль без сохранений и state; DLC-экран (`Дополнительный контент`) присутствует; выбор «Играть с начала» → сложность «Новичок» → подтверждение; мир загружен (`real stalkers: 898`, `0 s played`), мост `PATCH installed`, `STATE waiting`; без крашей |
| S07 | DLC-метаданные в изолированной GOG-копии | PASS (тестовое окружение) | после копирования 28 GOG-файлов (`goggame-*.info/.hashdb`, `goggame-galaxyFileList.ini`, …) DLC определяется, сохранение с DLC загружается (S04/S05/S06, `gog-new-campaign` показывает DLC-экран) |
| S08 | Видимая проверка через DeskDive MCP (строгая) | PASS (release-слот) | в слоте `OpenCode-ESR-Bridge` запущен приватный изолированный `deskdive.exe mcp --headless` (DeskDive 0.4.2, PID 26604) с отдельным `USERPROFILE`/`HOME`, зарегистрирован в `TurnQueue` (роль `deskdive`) вместе с `mcp-bridge`; `desktop_observe` вернул `ok=true`, active_window `UnrealWindow`/`S.T.A.L.K.E.R. 2: Heart of Chornobyl`, кадр 2560x1440 JPEG 287 758 Б: `evidence-release-0.5.0-20261223/gog-ue4ss-en/mcp_observe.jpg` (+ `mcp_observe_result.json`, `turn_status_during_mcp.json`), на кадре видимая вкладка рейтинга GOG UE4SS EN release; общий/чужой MCP PID 36464 не затрагивался, приватный MCP остановлен при выходе из слота (`slot/mbridge.log`) |
| S09 | Негативный/несовместимый билд ZoneRanking (G06) | PASS | см. G04; host negative control также PASS |
| S10 | Steam и GOG: полный Stage C релиз | PASS (тесты) / draft у владельца | dev-ядро `8b40f05a…` и release-бинарники `7182cd16…`/`d0a1d8bd…` проверены в GOG/Steam UE4SS/ASI; публично stable release не публиковался, подготовлен draft `v0.5.0` для публикации владельцем |
| R01 | Release GOG UE4SS EN (`build=release`, core `7182cd16…`, ASI `d0a1d8bd…`) | PASS | `evidence-release-0.5.0-20261223/gog-ue4ss-en/`: `CORE start version=0.5.0 build=release`, `STATE xp=27107 tier=8 lang=en title="Legend"`, `PATCH ... sites=7`, HOOK points/row/summary; `place 6 of 30: you 27107 points`, `real statistics ... 910/433/53.5 h`; видимый UI `Ranking of the Zone`, `Legend (8/8)`, `#6 27,107 Points`, EN-подсказка, NPC `Expert/Veteran/Professional/Experienced`; строгий MCP observe в S08 |
| R02 | Release GOG ASI RU (`build=release`) | PASS | `evidence-release-0.5.0-20261223/gog-asi-ru/`: `STATE xp=27107 tier=8 lang=ru title="Легенда"`, `PATCH ... sites=7`, HOOK points/row/summary; `place 6 of 30: you 27107 points`; `final2.png`: «Рейтинг Зоны», «Легенда (8/8)», `#6 27 107 Очки`, RU-подсказка, NPC-титулы ESR |
| R03 | Release GOG без state (ESRZR-004) | PASS | `evidence-release-0.5.0-20261223/gog-no-state/`: `STATE waiting for ExpSystemRanks_State.txt`, `PATCH ... sites=7`, хуки игрока fallback; `place 6 of 30: you 27693 points`; `final.png`: `#6 27 693 Очки`, «Мастер (7/8)», нативная подсказка, NPC-титулы ESR |
| R04 | Release Steam UE4SS RU | PASS | `evidence-release-0.5.0-20261223/steam-ue4ss-ru/`: `build=release`, `STATE xp=27107 tier=8 lang=ru title="Легенда"`, `PATCH ... sites=7`, HOOK points/row/summary; `place 24 of 960: you 27107 points`, `real statistics ... 6/3/0.3 h`; `final.png`: `#24 27 107 Очки`, «Легенда (8/8)», RU-подсказка, NPC-титулы ESR |
| R05 | Release Steam ASI RU | PASS | `evidence-release-0.5.0-20261223/steam-asi-ru/`: `build=release`, `STATE xp=534 tier=1 lang=ru title="Новичок"`, `PATCH ... sites=7`, `HOOK player points -> ESR xp=534 tier=1`, summary `tierIndex=0 rankNumber=1`; `place 929 of 935: you 534 points`; `final.png`: `#929 534 Очки`, «Новичок (1/8)», RU-подсказка, NPC-титулы ESR |
| R06 | Release in-session reload (GOG UE4SS EN, pause menu LOAD) | PASS | `evidence-release-0.5.0-20261223/gog-ue4ss-en-reload/`: `load_menu.png` (Quick Save 23-12-2026 20:40:15), `load_confirm.png`, after F Accept — `ZoneRankingAsi.log`: `21:12:29 new world`, `21:12:29 ranking: new game world - ranking reset`; без краха; `after_f2.png` |
| R07 | Release: загрузка существующих сохранений при старте (5 копий) | PASS | R01–R05: во всех прогонах игра загрузила существующее сохранение (GOG EN/DLC, GOG ASI, Steam UE4SS, Steam ASI); `bridge.log` фиксирует `STATE` и `PATCH installed`, `ZoneRankingAsi.log` — `real stalkers`/`ranking page attached` |

## Замечания

- Все PASS получены в изолированных копиях `D:\Mods for stalker\ESR-ZBR-Test\`; оригинальные установки Steam/GOG не изменялись.
- Очередь `TurnQueue` v2 использовалась для всех прогонов; `status.json`/`turn.lock` велись helper’ом; процессы регистрировались (`Start/Register-Stalker2TurnProcess`), heartbeat обновлялся. В release-слоте зарегистрированы игра, `mcp-bridge` и приватный `deskdive.exe` (PID 26604); после слота очередь `idle`, приватный MCP остановлен.
- В минимальной изолированной копии ESR 2.6.2 оставляет state `pending`/не пишет state; для проверки моста использовался реальный готовый state ESR 2.6.2, а также отдельный сценарий без state.
- Строгая DeskDive MCP-проверка (S08) выполнена в release-слоте через приватный изолированный MCP; общий `runtime.lock`/чужой MCP не затрагивались.
- ESRZR-003 (переполнение строки фракции/подрезанная верхняя строка) — нативная вёрстка ZoneRanking 1.4.5, воспроизводится без моста.
