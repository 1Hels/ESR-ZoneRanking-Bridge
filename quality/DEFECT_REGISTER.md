# Журнал дефектов ESR - ZoneRanking Integration Bridge

Формат статусов: REPORTED → REPRODUCED → FIXED-IN-SOURCE → HOST-TESTED → GAME-TESTED → VERIFIED.

## ESRZR-001 — Неверное определение базового адреса языкового блока (найдено до игровых тестов)

- **Статус:** FIXED-IN-SOURCE, HOST-TESTED, GAME-TESTED, VERIFIED (GOG UE4SS/ASI, Steam UE4SS/ASI).
- **Затронутая версия:** ранняя внутренняя сборка 0.5.0-dev (не выдавалась пользователям, в релиз не попадала).
- **Окружение:** Windows x64, `tests/hook_tests.cpp`, синтетический образ модуля; затем изолированные GOG/Steam копии.
- **Симптом:** `summary_uses_esr_title_and_tier` и `row_*` падали: обёртка откатывалась к оригинальным аргументам.
- **Причина:** `DeriveLanguageBase` вычитала смещение таблицы из указателя на строку титула вместо указателя на слот таблицы.
- **Исправление:** поиск активного языкового блока по таблице 18 блоков (`RVA 0xfff40`, шаг `0x140`) с проверкой пары `(fmt, title)` и кода языка ESR; кэширование блока.
- **Регрессия:** `tests/hook_tests.cpp` (`summary_*`, `row_*`, `hint_ru_patched`, negative control); `hook_tests.exe` 33/33 PASS (после ESRZR-004), `bridge_tests.exe` 40/40 PASS.
- **Игровое подтверждение:** GOG UE4SS/ASI (RU) и Steam UE4SS/ASI (RU), GOG EN; HOOK row/summary/points применены, на экране ESR-очки/титулы.
- **Критерий закрытия:** выполнен.

## ESRZR-002 — Невыровненный стек в тестовой обвязке call-site (только тест)

- **Статус:** FIXED-IN-SOURCE, HOST-TESTED.
- **Затронутая версия:** только `tests/hook_tests.cpp`, не runtime-код.
- **Симптом:** `hook_tests.exe` падал с 0xC0000005 при вызове summary-обёртки.
- **Причина:** тест вызывал call-site с RSP%16=8 перед вложенным `call` (реальная функция вызывает с RSP%16=0), `vsnprintf` в `Logf` использовал выровненные SSE-инструкции; лишний `add rsp,8` в trampoline.
- **Исправление:** trampoline выставляет RSP%16=0 и корректный адрес возврата; исправлен эпилог.
- **Регрессия:** 33/33 PASS; продовый код не менялся; подтверждено в реальных GOG/Steam call-site.
- **Критерий закрытия:** выполнен.

## ESRZR-003 — Переполнение строки фракции и подрезанная верхняя строка списка (не дефект моста)

- **Статус:** OBSERVED / OUT OF BRIDGE SCOPE (воспроизведено на исходном ZoneRanking 1.4.5 без моста, RU и EN).
- **Симптом:** строка «Свобода • Ранг в группировке: Легенда Свободы (8/8)» / «Freedom • Faction rank: Legend of Freedom (8/8)» выходит из левой панели; первая строка списка частично скрыта при прокрутке к строке игрока.
- **Доказательство:** контрольный прогон без файлов моста (`gog-asi-baseline`, SHA256 `2a51122e…`) и английский прогон `gog-lang-en-final` показывают те же артефакты; `bridge.log` в контроле отсутствует.
- **Причина:** вёрстка ZoneRanking 1.4.5; исходников ZoneRanking нет, изменение его UI вне области моста не выполнялось.
- **Критерий закрытия:** не дефект моста; зафиксировано для прозрачности.

## ESRZR-004 — При отсутствии/невалидности state ESR игрок показывал `? Очки` и «Новичок (1/8)» вместо нативного fallback

- **Статус:** FIXED-IN-SOURCE, HOST-TESTED, GAME-TESTED, VERIFIED (GOG UE4SS/ASI, Steam UE4SS/ASI; dev `547d2e0` и release `740cc53`).
- **Дата обнаружения:** 2026-12-23, Stage C-прогон «отсутствие state-файла» на GOG UE4SS.
- **Затронутая версия:** 0.5.0-dev core `65be20f3a251d2913db67bd953561f5b6a4325040f5138863e01de7aaf122d51` (CI run 51306377281); исправлено в `547d2e0000cdf9c9b31dabf5062353c0b1e0bb9e` (CI run 51389004563, core `8b40f05a…`).
- **Окружение:** GOG 2.1.0, изолированная копия `zk_gog_no_state`, реальный save с DLC, `ExpSystemRanks_State.txt` отсутствует; ZoneRanking 1.4.5, ESR 2.6.2.
- **Симптом:** на вкладке «Рейтинг» игрок `#30 ? Очки`, «Ранг в Зоне: Новичок (1/8)», подсказка ESR вместо нативной; в логе ZoneRanking `you 0 points`; при этом до открытия вкладки original save/статистика доступны.
- **Ожидаемое:** при отсутствии валидного state-снимка мост не подменяет очки/титул игрока — работает нативный ZoneRanking (`27 693 Очки`, «Мастер (7/8)»), NPC-титулы по порогам ESR (по умолчанию); после появления валидного state подмена включается.
- **Причина:** `BridgePointsHook` при `!IsValidPlayerTitleSnapshot()` возвращал `false` и писал `0` в `out` вместо вызова оригинальной `ZoneRankingAsi!spielerPunkte` (call-site заменён на stub и оригинал не вызывался); `BridgeSummaryTitleHook` и игровая ветка `BridgeRowTitleHook` использовали `PlayerTierIndex` для невалидного снимка (=0) вместо нативного заголовка.
- **Исправление:** (1) `BridgePointsHook` при невалидном снимке вызывает оригинальную функцию по `base + 0x3dbe0` с теми же аргументами; (2) `BridgeSummaryTitleHook` при невалидном снимке сразу возвращает оригинальный результат; (3) `BridgeRowTitleHook` для строки игрока при невалидном снимке возвращает оригинальный результат, для NPC сохраняет пороги ESR по умолчанию.
- **Регрессия:** `tests/hook_tests.cpp`: `points_hook_invalid_state_fallback_original`, `summary_unknown_native_fallback`, `row_player_invalid_state_native_fallback`, `row_npc_points_6000_tier_professional`; `hook_tests.exe` 33 PASS / 0 FAIL; `bridge_tests.exe` 40 PASS / 0 FAIL.
- **Игровое подтверждение:** до исправления `evidence-stage-c-20261223/gog-no-state-prefix/final.png` показывает `#30 ? Очки` / «Новичок (1/8)»; после исправления `evidence-stage-c-20261223/gog-no-state/final.png` (CI core `8b40f05a…`) показывает `#6 27 693 Очки`, «Мастер (7/8)» в сводке и строке игрока, нативную подсказку «Очки из вашей статистики…»; лог ZoneRanking `you 27693 points`; NPC-титулы по порогам ESR. На release-сборке `740cc53` (core `7182cd16…`) повторный прогон `evidence-release-0.5.0-20261223/gog-no-state/` подтвердил fallback: `#6 27 693 Очки`, «Мастер (7/8)», нативная подсказка, NPC-титулы ESR.
- **Критерий закрытия:** выполнен (fail-before и pass-after в игре, точный SHA CI-артефактов dev и release).

## ESRZR-005 — Vortex не разворачивает `ESRZoneRankingBridgeCore.dll`/`.asi` из runtime ZIP (мост не загружается)

- **Статус:** FIXED-IN-SOURCE, GAME-TESTED, VERIFIED (Vortex 0.5.1: `modType=stalker2heartofchornobyl-ue4sscombo`, установка и развёртывание успешны; мост загрузился).
- **Дата поступления:** 2026-12-23, сообщение владельца (скриншоты вкладок «Рейтинг» и «Статистика», установка через Vortex на GOG).
- **Затронутая версия:** 0.5.0 release-ready runtime ZIP `405808518afbc4ae942683b81d5ea32ffa29c1e5a0f7fb578b9164ac94dd398e` (draft `v0.5.0`, не опубликован); core внутри `7182cd16…`, ASI `d0a1d8bd…`.
- **Окружение:** Windows x64, Vortex (Stalker 2 extension), GOG 2.1.0 (`D:\Program Files (x86)\STALKER 2 Heart of Chornobyl`), ZoneRanking 1.4.5 (UE4SS), ExpSystemRanks 2.6.2.
- **Симптом:** в статистике ESR 27 107 опыта и «Легенда», но «Рейтинг» показывает нативные 24 805 очков и «Мастер (7/8)»; `ESRZoneRankingBridge.log` не обновляется с более раннего запуска (`build=dev` 13:03), в `Stalker2\Binaries\Win64` отсутствуют `ESRZoneRankingBridgeCore.dll` и `ESRZoneRankingBridge.asi`, развернут только `ue4ss\Mods\ESRZoneRankingBridge\Scripts\main.lua`.
- **Ожидаемое:** после установки runtime ZIP через Vortex в `Win64` присутствуют core DLL и ASI, Lua-мод развернут, после запуска игры лог содержит `CORE start version=0.5.0 build=release` и `PATCH installed ... sites=7`, рейтинг показывает ESR-очки/титул (27 107, «Легенда (8/8)»).
- **Причина (высокая уверенность):** Vortex Stalker 2 extension классифицирует архив как `stalker2heartofchornobyl-scripts` (в `vortex.log`: `determined mod type ... "modType":"stalker2heartofchornobyl-scripts"`), т.к. в архиве есть `.lua` + папка `Scripts` и нет `.pak`; установщик `installScripts` копирует только файлы внутри папки с `Scripts` и игнорирует `Stalker2\Binaries\Win64\*.dll/.asi`. Staging Vortex (`D:\Vortex Mods\stalker2heartofchornobyl\ESR-ZoneRanking-Bridge-0.5.0-runtime`) содержит только `ESRZoneRankingBridge\Scripts\main.lua`.
- **Причина в процессе:** при подготовке release не проверялась фактическая установка архива через Vortex; использовались подготовленные вручную изолированные копии. Это пробел приемки.
- **Исправление:** (1) в репозиторий добавлен служебный маркер `packaging/VortexComboMarker.pak` (0 Б); `package.ps1` копирует его в `Stalker2\Binaries\Win64\VortexComboMarker.pak`, из-за чего Vortex Stalker 2 extension выбирает установщик `stalker2heartofchornobyl-ue4sscombo` (приоритет 29, разворачивает всё дерево `Stalker2/`) вместо `stalker2heartofchornobyl-scripts` (приоритет 39); маркер лежит вне `Content\Paks` и игрой не загружается. Обновлены README/инструкция установки. (2) runtime и UE4SS-only архивы перепакованы из точных проверенных бинарников (`7182cd16…` / `d0a1d8bd…`, Lua `1b34927e…`) с маркером: runtime ZIP — 140 801 Б, SHA256 `b9410af5139d8d9f050f903c1a117c7df220fbf9f57cc82cd475a4614ca9b577`; UE4SS ZIP — 88 992 Б, SHA256 `562184c10b684b96fb1322052727fd61624277866b625393adf3cb7caeab1bb4`. (3) Проверка по логике расширения Vortex: для обоих архивов `testUe4ssCombo` = true (есть `.lua`, `.pak`, папки `Stalker2`/`Binaries`), приоритет 29 выше scripts (39).
- **Критерий закрытия:** выполнен: 2026-12-23 Vortex установил `ESR-ZoneRanking-Bridge-0.5.1-runtime.zip` как `stalker2heartofchornobyl-ue4sscombo` (`Vortex log 19:39:08Z`, `determined mod type ... ue4sscombo`, `Installation completed successfully`), в `Stalker2\Binaries\Win64` развернуты `ESRZoneRankingBridgeCore.dll` (167 936 Б, `72e72bb6…`), `ESRZoneRankingBridge.asi` (`6c023602…`) и `VortexComboMarker.pak`; мост загрузился (`CORE start version=0.5.1 build=release`, `PATCH installed sites=7`).
- **Ссылка:** GitHub Issue [#1](https://github.com/1Hels/ESR-ZoneRanking-Bridge/issues/1) (создан 2026-12-23).

## ESRZR-006 — Пользовательские пороги рангов ESR из MCM не применяются к титулам NPC

- **Статус:** REPORTED, REPRODUCED, FIXED-IN-SOURCE, HOST-TESTED, GAME-TESTED, VERIFIED (GOG 2.1.0 UE4SS, 0.5.1, 2026-12-23; подтверждено логами и визуально владельцем).
- **Дата поступления:** 2026-12-23, сообщение владельца (скриншот вкладки «Рейтинг»).
- **Затронутая версия:** 0.5.0 (release runtime, core `7182cd16…`/ASI `d0a1d8bd…`), ESR 2.6.2 UE4SS, ZoneRanking 1.4.5 UE4SS, GOG 2.1.0.
- **Сценарий:** в MCM ESR порог звания «Легенда» (8-й ранг) изменён с 24000 на 30000; в state-файле `settings_source=verified_mcm`, `settings_generation=2`, `gamma_tier=7`, `next_rank_experience=30000`.
- **Симптом:** игрок корректно стал «Мастер (7/8)» (27 107 очков), но NPC с 24 000–29 999 очков (29 493, 29 066, 28 485, 27 857, 27 639 и др.) по-прежнему отображаются как «Легенда (8/8)». В `ESRZoneRankingBridge.log`: `thresholds=default(ESR)`.
- **Ожидаемое:** титулы NPC используют актуальные пороги ESR из MCM: при пороге 8-го ранга 30000 NPC с 24 000–29 999 получают «Мастер (7/8)», «Легенда (8/8)» — с 30000+.
- **Причина (высокая уверенность):** ESR 2.6.2 `export_state` не записывает массив порогов (`threshold_2..threshold_8`/`thresholds=`) в `ExpSystemRanks_State.txt`; мост `EsrParseStateText` умеет читать эти опциональные поля, но при отсутствии использует `kDefaultEsrThresholds = {0,2000,3000,5000,8000,12000,17000,24000}`. Титул игрока берётся из `gamma_tier`/`gamma_title_localized` (меняется), NPC — `EsrTierIndexForPoints(points, snapshot.thresholds)` по дефолтам (не меняется). В ESR 2.6.2 пороги хранятся в MCM (`rates[40..46]`) и применяются внутри ESR, но наружу не экспортируются.
- **Исправление (0.5.1):** (1) в `esr_state.cpp` добавлена `EsrReadThresholdsFromNativeImage`: read-only чтение массива `thresholds[8]` из загруженного `ESRNativeCore.dll` ESR 2.6.2 по RVA `0x470d0` с обязательной проверкой PE x64, timestamp `0xccf761e0`, `SizeOfImage=0x64c000`, magic-строки `format_version=1\r\n` по RVA `0x44a54`, двойным чтением и проверкой инвариантов (0, строго возрастающие, ≤1e8); при любом несовпадении — false/fail-closed. (2) В `UpdateStateFromDisk` при отсутствии `thresholds`/`threshold_N` в state мост применяет live-пороги, лог `thresholds=esr-live(2.6.2)`; при неизвестном билде ESR — лог `ESR live thresholds unavailable...` и откат на дефолты (`thresholds=default(ESR)`). Приоритет: state custom-поля → live ESR 2.6.2 → default. (3) Версия ядра поднята до `0.5.1`.
- **Регрессия:** `bridge_tests`: `native_image_alloc`, `native_image_thresholds_read` (Legend=30000), `native_image_wrong_timestamp_rejected`, `native_image_non_increasing_rejected`, `native_image_magic_mismatch_rejected`, `custom_legend_24000_master_tier6`, `custom_legend_29493_master_tier6`, `custom_legend_29999_master_tier6`, `custom_legend_30000_legend_tier7` — все PASS; `hook_tests` 33/33 PASS, включая `row_npc_custom_thresholds`.
- **Критерий закрытия:** выполнен (GOG 0.5.1): 2026-12-23 22:39:16 `CORE start version=0.5.1 build=release`, `PATCH installed ... sites=7`; 22:43:03 `STATE xp=27107 tier=8 lang=ru title="Легенда" thresholds=esr-live(2.6.2)`; 22:50:26 после порога MCM `thresholds=esr-live(2.6.2)` — `STATE xp=27107 tier=7 lang=ru title="Мастер"`, в `ExpSystemRanks_State.txt` `next_rank_experience=30000`, `gamma_tier=7`; ошибок `unavailable`/отката на дефолты нет; владелец визуально подтвердил корректные титулы NPC (24 000–29 999 — «Мастер (7/8)», 30 000+ — «Легенда (8/8)»). Установленные файлы: `ESRZoneRankingBridgeCore.dll` `72e72bb6…`, `ESRZoneRankingBridge.asi` `6c023602…` (0.5.1, CI run `51420308855`, коммит `b4e94c4`). Fail-before: 0.5.0, 22:22:37, `thresholds=default(ESR)`, NPC 24k–30k оставались «Легенда». В Issue [#2](https://github.com/1Hels/ESR-ZoneRanking-Bridge/issues/2) будет добавлено подтверждение и Issue закрыт.
- **Ссылка:** GitHub Issue [#2](https://github.com/1Hels/ESR-ZoneRanking-Bridge/issues/2) (создан 2026-12-23).

## ESRZR-007 — Сообщение владельца: со старым мостом 0.4.0 (Nexus) открытие КПК/вкладки ощущались лучше, чем с 0.5.1 + ZoneRanking 1.4.5

- **Статус:** WITHDRAWN / RETRACTED (2026-12-24: владелец уточнил, что имел в виду не мост 0.4.0, а сравнение **PDA Ready 1.1 против 1.2**; к мосту претензия не относится, Issue #3 закрыт как not planned. Запись сохранена как история, дефектом моста не является; баллы/статус 0.5.1 не менялись).
- **Дата поступления:** 2026-12-24, сообщение владельца в чате после видимого GOG-теста связки PDA Ready 1.2 Alpha 2 test1 (`cc53fc7`) + ESR-ZoneRanking-Bridge 0.5.1 + ZoneRanking 1.4.5: «были фризы во время открытия ПДА + вкладки не появились заранее, мне начинает казаться что версия 0.4.0 работала лучше»; уточнение владельца: «0.4.0 это мост, первая выложенная на нексусе версия».
- **Затронутая версия:** текущая связка `ESR-ZoneRanking-Bridge 0.5.1` (core `72e72bb6…`, ASI `6c023602…`) + `ZoneRanking 1.4.5` (`ZoneRankingAsi` `2a51122e…`) + `ExpSystemRanks 2.6.2`; сравнение — со старым Lua-патчем `ExpSystemRanks - ZoneRanking Integration Patch v0.4.0` (локально `legacy/ExpSystemRanks_-_ZoneRanking_Integration_Patch_v0.4.0_recovered.zip`: `ZoneRanking/Scripts/main.lua` 875 659 Б, требует ZoneRanking 1.3.3 + ESR 1.0.12). На GitHub версии 0.4.0 нет (репозиторий ведёт линию 0.5.x); точный Nexus-ассет 0.4.0 и его SHA256 не сверялись.
- **Окружение:** Windows, GOG 2.1.0, UE4SS 3.0.1 Beta #0, профиль владельца (~100 модов, включая FMTX, FJStart, ZoneRanking 1.4.5, ESR 2.6.2, мост 0.5.1), видимый рабочий стол, `Diagnostics=0`.
- **Симптомы:** фризы при открытии КПК; вкладки сторонних модов (FMTX/FJStart/ZoneRanking) не выглядят готовыми заранее. В логах текущей сессии: `ESRZoneRankingBridge.log` — `CORE start 0.5.1`, `PATCH installed sites=7`; хуки моста при открытии срабатывают один раз (`HOOK player points` → `HOOK row title` → `HOOK summary title`, ~47 мс суммарно по меткам 19:38:34.496–.543), ошибок нет. При этом ZoneRanking 1.4.5/FMTX/FJStart пересобирают вкладки/страницы при реальном открытии (`own tab missing ... added again`, `ranking page built`, `cells: 196 built`, `page 'My Faction' built`); `ZoneRankingAsi.log` фиксирует hitch ~1.6–2.34 с у открытий и 4.7–7.3 с при загрузке миров. Это совпадает с PDAR-024/PDAR-025 (PDA Ready) и может объясняться сменой ZoneRanking 1.3.3 → 1.4.5, а не мостом 0.5.1; причинная связь не установлена.
- **Ожидаемое поведение:** после A/B на одном сохранении/локации — отсутствие значимой разницы задержки открытия КПК/фризов между текущей связкой 0.5.1 + ZoneRanking 1.4.5 и старой 0.4.0 + ZoneRanking 1.3.3, либо воспроизводимая деградация с локализацией.
- **План проверки:** (1) найти/подтвердить точные ассеты Nexus 0.4.0 и ZoneRanking 1.3.3 + совместимый state ESR; (2) изолированная копия игры, одинаковое сохранение/локация, замер времени открытия КПК/страницы «Рейтинг»/hitch-логов без и с мостом, при необходимости отдельно с ZoneRanking 1.4.5 без моста; (3) проверить, не создаёт ли мост 0.5.1 лишнюю работу при открытии/обновлении UI; (4) решение — исправление либо документированное объяснение/waiver. Без новых доказательств баллы/статус 0.5.1 не меняются.
- **GitHub Issue:** [#3](https://github.com/1Hels/ESR-ZoneRanking-Bridge/issues/3) (закрыт 2026-12-24 как not planned после уточнения владельца)

## Наблюдения тестового окружения (не дефекты продукта)

- В новых GOG-копиях при подготовке Stage C первоначально отсутствовали GOG-метаданные (`goggame-*.info/.hashdb`, `goggame-galaxyFileList.ini`), из-за чего GOG-контроллер не видел DLC и сохранение с DLC не загружалось. Место исправлено копированием 28 метаданных-файлов из оригинальной GOG-установки во все GOG-копии; после этого DLC-контент и сохранение с DLC загрузились (`gog-lang-en-final`, `gog-new-campaign`).
- Строгая проверка через DeskDive MCP: в промежуточной сессии была заблокирована посторонним общим `deskdive.exe mcp` (PID удерживал `runtime.lock`), его не убивали; видимые проверки тогда выполнялись активным окном/`PrintWindow`. В финальном release-слоте проверка выполнена через собственный изолированный `deskdive.exe mcp --headless` (DeskDive 0.4.2, PID 26604) с отдельным `USERPROFILE`/`HOME`; процесс зарегистрирован в `TurnQueue` (роль `deskdive`) и остановлен при завершении слота; чужой MCP не затрагивался. См. `TEST_MATRIX` S08.

## Открытые дефекты

- **Открытые дефекты:** продуктовых дефектов нет. ESRZR-004, ESRZR-005 и ESRZR-006 исправлены и подтверждены в игре (0.5.1); ESRZR-003 — вне области моста (вёрстка ZoneRanking 1.4.5).
