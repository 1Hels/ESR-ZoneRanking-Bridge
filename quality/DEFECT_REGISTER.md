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

## Наблюдения тестового окружения (не дефекты продукта)

- В новых GOG-копиях при подготовке Stage C первоначально отсутствовали GOG-метаданные (`goggame-*.info/.hashdb`, `goggame-galaxyFileList.ini`), из-за чего GOG-контроллер не видел DLC и сохранение с DLC не загружалось. Место исправлено копированием 28 метаданных-файлов из оригинальной GOG-установки во все GOG-копии; после этого DLC-контент и сохранение с DLC загрузились (`gog-lang-en-final`, `gog-new-campaign`).
- Строгая проверка через DeskDive MCP: в промежуточной сессии была заблокирована посторонним общим `deskdive.exe mcp` (PID удерживал `runtime.lock`), его не убивали; видимые проверки тогда выполнялись активным окном/`PrintWindow`. В финальном release-слоте проверка выполнена через собственный изолированный `deskdive.exe mcp --headless` (DeskDive 0.4.2, PID 26604) с отдельным `USERPROFILE`/`HOME`; процесс зарегистрирован в `TurnQueue` (роль `deskdive`) и остановлен при завершении слота; чужой MCP не затрагивался. См. `TEST_MATRIX` S08.

## Открытые дефекты

Открытых продуктовых дефектов моста нет. ESRZR-004 исправлен и подтверждён в игре; ESRZR-003 — вне области моста (вёрстка ZoneRanking 1.4.5).
