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

- [x] GOG (UE4SS+ASI) и Steam 2.1.5 (UE4SS+ASI) игровые проверки пройдены финальным ядром
  `8b40f05a11c19ece65a8f68688c86260e7bd3416c01a71ebb2bfe118a6a4c868` (коммит `547d2e0`, CI run `51389004563`).
- [x] Загрузка сохранения (GOG/Steam), новая кампания на чистом профиле, смена языка RU→EN,
  отсутствие state-файла (fail-before/pass-after ESRZR-004), reload через повторный запуск и F5-сохранение.
  Примечание: F9 quickload в том же процессе визуально не подтверждён (ограничение метода ввода).
- [x] Нет открытых P0/P1; ESRZR-004 исправлен и подтверждён в игре; ESRZR-003 — вне моста
  (нативная вёрстка ZoneRanking 1.4.5, воспроизведена без моста в RU и EN).
- [ ] Строгая видимая проверка через DeskDive MCP: BLOCKED — `runtime.lock` удерживает посторонний
  общий `deskdive.exe mcp`; видимые проверки выполнены активным окном/`PrintWindow` внутри своего слота.
- [ ] Явное одобрение владельца; релиз/тег не перезаписывают существующие; prerelease/Release не публиковались.
