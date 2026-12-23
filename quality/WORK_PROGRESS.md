# Прогресс ESR - ZoneRanking Integration Bridge

Оценка инженерной трудоёмкости (не часы и не вероятность безошибочности). Засчитываются только фактические результаты.

| Блок | Вес | Заработано | Основание |
|---|---:|---:|---|
| Реверс-анализ `ZoneRankingAsi` 1.4.5 и проектирование моста | 15 | 15 | Найдены `spielerPunkte`, 5 call-site, формат титула, 2 call-site, языковые блоки; проверено реальное ядро в GOG/Steam RU/EN |
| Реализация ядра (state reader, hooks, fallback, fail-closed, логирование) | 25 | 25 | `bridge_tests` 40/40, `hook_tests` 33/33; HOOK и fallback подтверждены в GOG UE4SS/ASI, Steam UE4SS/ASI; ESRZR-004 исправлен и VERIFIED |
| Обёртки загрузки ASI и UE4SS | 15 | 15 | `package.loadlib` в UE4SS и ASI через `dsound.dll` в Steam/GOG; `PATCH installed ... sites=7` |
| Упаковка и CI | 5 | 3 | GitHub Actions run `51306377281` (Stage A), `51389004563` (`547d2e0`), `51396763111` (release `740cc53`, `build=release`); runtime/source ZIP скачаны и проверены; release-бинарники играли в GOG/Steam. Минус 2 балла: ESRZR-005 — Vortex неверно классифицировал runtime ZIP и не развернул core/ASI; исправление подготовлено (маркер + перепаковка), но фактическая проверка установки через Vortex на GOG ещё не выполнена |
| GOG UE4SS: запуск + UI | 15 | 15 | RU/EN UI, release EN прогон, HOOK, портреты, подсказки, missing state fallback (dev+release), clean new campaign |
| GOG ASI: запуск + UI | 15 | 15 | RU видимый UI, final dev core `8b40f05a…` и release core `7182cd16…`; HOOK, NPC-титулы по ESR, портреты; baseline и negative |
| Steam / дополнительные сценарии | 10 | 10 | Steam 2.1.5 UE4SS/ASI dev и release бинарниками; live state ESR; EN-язык; missing state (fail-before/pass-after ESRZR-004); clean new campaign; in-session reload через LOAD; строгая DeskDive MCP-проверка выполненным зарегистрированным приватным MCP; draft release v0.5.0 подготовлен |

Текущая оценка подготовки до боевого игрового теста: **98/100** — Stage A, Stage B (prerelease `v0.5.0-dev.1`),
Stage C-проверки на release-бинарниках `7182cd16…` / `d0a1d8bd…` выполнены (GOG/Steam UE4SS+ASI, EN, missing state,
new campaign, reload, strict DeskDive MCP). Минус 2 балла: открыт ESRZR-005 (Vortex неверно классифицировал
runtime ZIP как `UE4SS Scripts` и не развернул core/ASI); исправление упаковки подготовлено (маркер
`VortexComboMarker.pak`, перепакованные архивы `b9410af5…` / `562184c1…`), требуется фактическая
переустановка через Vortex на GOG и подтверждение владельца. После неё — публикация draft `v0.5.0`.

## История

- 2026-12-23, offline: 50/100 (`quality/results/2026-12-23-bridge-0.5.0-dev-offline.md`).
- 2026-12-23, GOG UE4SS/ASI Stage A: 90/100 (`quality/results/2026-12-23-bridge-0.5.0-gog-game-tests.md`).
- 2026-12-23, G06 fail-closed: 92/100.
- 2026-12-23, Stage C (Steam UE4SS/ASI, EN, missing state, new campaign, reload; ESRZR-004 fixed in `547d2e0`): **98/100** (+6 из блока Steam/доп. сценарии; 2 балла остаются за DeskDive MCP).
- 2026-12-23, Stage B: опубликован prerelease `v0.5.0-dev.1`, все 6 публичных asset'ов проверены без авторизации (HTTP 200, размер, SHA256); оценка остаётся 98/100 (публикация не закрывает DeskDive MCP-проверку и не заменяет одобрение владельца для стабильного релиза).
- 2026-12-23, release 0.5.0: коммит `740cc53` (CI run `51396763111`) — `build=release`, core `7182cd16…`, ASI `d0a1d8bd…`; PASS в GOG UE4SS EN / GOG ASI RU / GOG no-state / Steam UE4SS RU / Steam ASI RU, in-session reload через LOAD, строгая DeskDive MCP-проверка (зарегистрированный приватный `deskdive.exe` PID 26604, `desktop_observe`). Было 100/100; draft `v0.5.0` подготовлен, публично не публиковался.
- 2026-12-23, ESRZR-005: владелец установил runtime ZIP через Vortex на GOG — Vortex определил тип `stalker2heartofchornobyl-scripts` и развернул только `main.lua`, без core/ASI; мост не загрузился, рейтинг нативный (24 805 / «Мастер (7/8)»). Дефект зарегистрирован (Issue #1). Подготовлено исправление: маркер `packaging/VortexComboMarker.pak` + `package.ps1`, архивы перепакованы из тех же проверенных бинарников (runtime `b9410af5…` 140 801 Б, UE4SS `562184c1…` 88 992 Б); проверка логики Vortex: выбран `ue4sscombo` (приоритет 29). **98/100** (−2 за упаковку до фактической Vortex-проверки установки на GOG).
