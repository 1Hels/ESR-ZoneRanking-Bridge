# Критерии допуска ESR - ZoneRanking Integration Bridge

## Стадия A — предыгровой кандидат

- [x] Исходники ядра, ASI-обёртки и UE4SS-обёртки в отдельном репозитории/проекте.
- [x] Сборка x64 без ошибок; версия `0.5.0` в бинарнике и логе; стабильный лог `ESRZoneRankingBridge.log`.
- [x] Unit-тесты парсинга ESR state, порогов, UTF-8 (40/40).
- [x] Синтетические hook-тесты: 7 call-site, очки, титулы, пороги NPC, подсказки, restore, negative control, fallback при невалидном state (33/33).
- [x] Проверка точных сигнатур реального ядра `ZoneRankingAsi` 1.4.5 (UE4SS и ASI архивы).
- [x] CI GitHub Actions зелёный (build + тесты + артефакты), runtime ZIP с `Stalker2/` в корне, source ZIP отдельно.
- [x] GOG UE4SS/ASI реальные запуски, HOOK, видимая вкладка «Рейтинг», контроль без моста, in-game fail-closed negative.

## Стадия B — публикация тестового кандидата (prerelease)

- [x] Выполнена стадия A; известные ограничения и риски записаны явно.
- [x] Приложены runtime ZIP, source ZIP, отчёт с точным SHA и хешами (а также UE4SS ZIP, ASI, core).
- [x] Публичная проверка asset'ов без авторизации (HTTP 200, размер, SHA256) — все 6 asset'ов совпали.
- [x] Явная пометка «test candidate, not final release».

**Опубликовано:** GitHub prerelease `v0.5.0-dev.1`
<https://github.com/1Hels/ESR-ZoneRanking-Bridge/releases/tag/v0.5.0-dev.1>
(тег на коммите `88f6e74ed9d188a79b4d6ee8563d3bcf40c0daa2`, release id `494962838`,
`prerelease=true`, `draft=false`). Runtime-бинарники соответствуют проверенному
коммиту `547d2e0` / CI run `51389004563`; source ZIP — коммиту `88f6e74` /
CI run `51393240145` (тот же runtime-код + итоговые quality-документы).

## Стадия C — стабильный релиз

- [x] Release-бинарники 0.5.0 (`build=release`, коммит `740cc5313edcd0217b588c0382f36e89c8b1795c`,
  CI run `51396763111` SUCCESS; core `7182cd1668cbe741b8bec0c66b7d8c3ce17b29f54bf88bc40320ea44ff20c72d`,
  ASI `d0a1d8bd5c2c6fccc955e98ee27e3b49a65daba6c21d276929bb61f772cdb72d`) проверены в игре:
  GOG 2.1.0 UE4SS (EN) и ASI (RU), Steam 2.1.5 UE4SS (RU) и ASI (RU), GOG без state (fallback ESRZR-004).
- [x] Загрузка существующих сохранений (GOG/Steam), in-session reload через меню `LOAD`
  (подтверждён на dev-ядре `8b40f05a…` и release-ядре `7182cd16…`), новая кампания на чистом профиле,
  смена языка RU→EN, отсутствие state-файла (fail-before/pass-after ESRZR-004 на dev и release).
  Примечание: `F9` в игре по умолчанию не назначен как Quick load (в pause-меню только `F5 Quick save`);
  reload проверялся через меню `LOAD`, F5-сохранение — на dev-ядре `8b40f05a…`.
- [x] Нет открытых P0/P1; ESRZR-004 исправлен и подтверждён в игре (VERIFIED), ESRZR-003 — вне моста
  (нативная вёрстка ZoneRanking 1.4.5, воспроизведена без моста в RU и EN).
- [x] Строгая видимая проверка через DeskDive MCP: PASS — приватный изолированный
  `deskdive.exe mcp --headless` (DeskDive 0.4.2, PID 26604) зарегистрирован в слоте `TurnQueue`
  и выполнил `desktop_observe` видимой вкладки рейтинга (GOG UE4SS EN release);
  общий/чужой MCP не затрагивался.
- [ ] Установка исправленного runtime ZIP через Vortex на GOG (ESRZR-005, Issue #1):
  причина найдена (Vortex классифицировал архив как `stalker2heartofchornobyl-scripts` и не развернул
  core DLL/ASI); исправление упаковки подготовлено (маркер `VortexComboMarker.pak` + перепакованные
  архивы из точных проверенных бинарников), логика классификации Vortex проверена статически;
  требуется фактическая переустановка через Vortex и подтверждение видимого UI владельцем.
  До подтверждения дефект остаётся FIXED-IN-SOURCE, не VERIFIED.
- [ ] Явное одобрение владельца и публикация stable release:
  draft release `v0.5.0` (id `495028387`) обновлён исправленными архивами;
  все asset'ы сверяются через API; тег `v0.5.0` не создан, публичный prerelease
  `v0.5.0-dev.1` не изменён; публикация — только после успешного GOG-теста владельца.
