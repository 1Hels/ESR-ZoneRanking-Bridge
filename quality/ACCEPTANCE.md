# Критерии допуска ESR - ZoneRanking Integration Bridge

## Стадия A — предыгровой кандидат

- [x] Исходники ядра, ASI-обёртки и UE4SS-обёртки в отдельном репозитории/проекте.
- [x] Сборка x64 без ошибок; версия `0.5.1` в бинарнике и логе; стабильный лог `ESRZoneRankingBridge.log`.
- [x] Unit-тесты парсинга ESR state, порогов, native-image порогов ESR 2.6.2, UTF-8 (49/49).
- [x] Синтетические hook-тесты: 7 call-site, очки, титулы, пороги NPC, подсказки, restore, negative control, fallback при невалидном state, custom-пороги NPC (33/33).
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
CI run `51393240145`. Не изменялся.

## Стадия C — стабильный релиз

- [x] Release-бинарники 0.5.1 (`build=release`, коммит `b4e94c448673841a263e54e1aea9495e60ab5477`,
  CI run `51420308855` SUCCESS; core `72e72bb6c9fe1babe8a64a3fe9a1bb6af4daf0ec9ae74deaccaa5e605654c0eb`,
  ASI `6c023602fa8f8adfa6dc337eb9176ba23aee9126061c41a285e4f9983981e128`):
  - [x] Vortex-установка runtime ZIP: `modType=stalker2heartofchornobyl-ue4sscombo`, файлы ядра/ASI
    развернуты, мост загрузился (`CORE start version=0.5.1 build=release`, `sites=7`) — **ESRZR-005 VERIFIED**.
  - [x] GOG 2.1.0 UE4SS: `thresholds=esr-live(2.6.2)`, после смены порога Legend=30000
    `state tier=7`, `next_rank_experience=30000`; титулы NPC визуально корректны (владелец) — **ESRZR-006 VERIFIED**.
- [x] Полная матрица 0.5.0 (GOG 2.1.0 UE4SS/ASI, Steam 2.1.5 UE4SS/ASI, EN, отсутствие state,
  новая кампания, in-session reload через `LOAD`) пройдена ранее; 0.5.0-бинарники
  `7182cd16…`/`d0a1d8bd…` сохранены в истории. Дефект 0.5.0 ESRZR-005 (Vortex-упаковка)
  исправлен и подтверждён на 0.5.1; ESRZR-004 VERIFIED.
- [ ] Повторный прогон 0.5.1 на GOG ASI и Steam UE4SS/ASI — **NOT RUN** (изменение 0.5.1 —
  общее ядро `esr_state.cpp`/`bridge_core.cpp`; offline-тесты 49/49 и GOG UE4SS PASS; 0.5.0-матрица PASS).
  Требуется прогон либо явный waiver владельца с фиксацией риска.
- [x] Нет открытых P0/P1; ESRZR-004, ESRZR-005, ESRZR-006 исправлены и подтверждены; ESRZR-003 —
  вне моста (нативная вёрстка ZoneRanking 1.4.5, воспроизведена без моста в RU и EN).
- [x] Строгая видимая проверка через DeskDive MCP: PASS (0.5.0-слот, приватный зарегистрированный
  `deskdive.exe mcp --headless`, `desktop_observe` видимой вкладки рейтинга).
- [ ] Явное одобрение владельца и публикация stable release: draft `v0.5.1` готовится из финального
  docs-коммита (draft `v0.5.0` не публиковался и заменяется); тег `v0.5.1` создаётся только при публикации владельцем;
  существующий prerelease `v0.5.0-dev.1` не изменяется.
