# Прогресс ESR - ZoneRanking Integration Bridge

Оценка инженерной трудоёмкости (не часы и не вероятность безошибочности). Засчитываются только фактические результаты.

| Блок | Вес | Заработано | Основание |
|---|---:|---:|---|
| Реверс-анализ `ZoneRankingAsi` 1.4.5 и проектирование моста | 15 | 15 | Найдены `spielerPunkte`, 5 call-site, формат титула, 2 call-site, языковые блоки; проверено реальное ядро в GOG/Steam RU/EN |
| Реализация ядра (state reader, hooks, fallback, fail-closed, логирование) | 25 | 25 | `bridge_tests` 40/40, `hook_tests` 33/33; HOOK и fallback подтверждены в GOG UE4SS/ASI, Steam UE4SS/ASI; ESRZR-004 исправлен |
| Обёртки загрузки ASI и UE4SS | 15 | 15 | `package.loadlib` в UE4SS и ASI через `dsound.dll` в Steam/GOG; `PATCH installed ... sites=7` |
| Упаковка и CI | 5 | 5 | GitHub Actions run `51306377281` (Stage A) и `51389004563` (финальный `547d2e0`); runtime/source ZIP скачаны и проверены; финальное ядро играло в GOG/Steam |
| GOG UE4SS: запуск + UI | 15 | 15 | RU видимый UI и EN видимый UI, missing state fallback, новая кампания; HOOK/портреты/подсказки |
| GOG ASI: запуск + UI | 15 | 15 | RU видимый UI, финальное ядро `8b40f05a…`; HOOK, NPC-титулы по ESR, портреты; контроль без моста |
| Steam / дополнительные сценарии | 10 | 8 | Steam UE4SS+ASI финальным ядром, live state ESR (27107→534), reload/load save, EN-язык, missing state, clean new campaign. Остались 2 балла: строгая DeskDive MCP-проверка (BLOCKED посторонним `runtime.lock`) и организационные пункты Stage B |

Текущая оценка подготовки до боевого игрового теста: **98/100** — Stage A, основные Stage C-сценарии и Stage B (prerelease `v0.5.0-dev.1`) выполнены; остаются строгая DeskDive MCP-проверка (BLOCKED посторонним `runtime.lock`) и одобрение владельца для стабильного релиза.
Ближайший шаг: передать владельцу prerelease `v0.5.0-dev.1`; для стабильного релиза требуется Stage C-подтверждение (включая DeskDive MCP при необходимости) и явное одобрение владельца.

## История

- 2026-12-23, offline: 50/100 (`quality/results/2026-12-23-bridge-0.5.0-dev-offline.md`).
- 2026-12-23, GOG UE4SS/ASI Stage A: 90/100 (`quality/results/2026-12-23-bridge-0.5.0-gog-game-tests.md`).
- 2026-12-23, G06 fail-closed: 92/100.
- 2026-12-23, Stage C (Steam UE4SS/ASI, EN, missing state, new campaign, reload; ESRZR-004 fixed in `547d2e0`): **98/100** (+6 из блока Steam/доп. сценарии; 2 балла остаются за DeskDive MCP).
- 2026-12-23, Stage B: опубликован prerelease `v0.5.0-dev.1`, все 6 публичных asset'ов проверены без авторизации (HTTP 200, размер, SHA256); оценка остаётся 98/100 (публикация не закрывает DeskDive MCP-проверку и не заменяет одобрение владельца для стабильного релиза).
