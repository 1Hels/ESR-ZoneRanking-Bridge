# Прогресс ESR - ZoneRanking Integration Bridge

Оценка инженерной трудоёмкости (не часы и не вероятность безошибочности). Засчитываются только фактические результаты.

| Блок | Вес | Заработано | Основание |
|---|---:|---:|---|
| Реверс-анализ `ZoneRankingAsi` 1.4.5 и проектирование моста | 15 | 15 | Найдены `spielerPunkte`, 5 call-site, формат титула, 2 call-site, языковые блоки; проверено реальное ядро в GOG/Steam RU/EN |
| Реализация ядра (state reader, hooks, fallback, fail-closed, логирование) | 25 | 25 | `bridge_tests` 40/40, `hook_tests` 33/33; HOOK и fallback подтверждены в GOG UE4SS/ASI, Steam UE4SS/ASI; ESRZR-004 исправлен и VERIFIED |
| Обёртки загрузки ASI и UE4SS | 15 | 15 | `package.loadlib` в UE4SS и ASI через `dsound.dll` в Steam/GOG; `PATCH installed ... sites=7` |
| Упаковка и CI | 5 | 5 | GitHub Actions run `51306377281` (Stage A), `51389004563` (`547d2e0`), `51396763111` (release `740cc53`), `51420308855` (0.5.1, `b4e94c4`); runtime/source ZIP скачаны и проверены; runtime 0.5.1 установлен через Vortex (`ue4sscombo`) — ESRZR-005 VERIFIED |
| GOG UE4SS: запуск + UI | 15 | 15 | RU/EN UI, release 0.5.0 и 0.5.1 (live-пороги ESR), HOOK, портреты, подсказки, missing state fallback, clean new campaign |
| GOG ASI: запуск + UI | 15 | 15 | RU видимый UI, final dev core `8b40f05a…` и release core `7182cd16…`; HOOK, NPC-титулы по ESR, портреты; baseline и negative |
| Steam / дополнительные сценарии | 10 | 8 | 0.5.0: Steam 2.1.5 UE4SS/ASI, live state ESR, EN, missing state, new campaign, reload через LOAD, strict DeskDive MCP; 0.5.1: GOG UE4SS live-пороги подтверждены (ESRZR-005/006 VERIFIED). Остались 2 балла: повторный прогон 0.5.1 на GOG ASI + Steam UE4SS/ASI либо waiver владельца |

Текущая оценка подготовки до боевого игрового теста: **98/100** — Stage A, Stage B, release 0.5.0
(GOG/Steam UE4SS+ASI) и 0.5.1 GOG UE4SS (live-пороги ESR, Vortex-установка) проверены;
ESRZR-004/005/006 VERIFIED. Остались 2 балла: повторный прогон 0.5.1 на GOG ASI и Steam UE4SS/ASI
(0.5.0-матрица PASS) либо waiver; публикация draft `v0.5.1` — только явным одобрением владельца.

## История

- 2026-12-23, offline: 50/100 (`quality/results/2026-12-23-bridge-0.5.0-dev-offline.md`).
- 2026-12-23, GOG UE4SS/ASI Stage A: 90/100 (`quality/results/2026-12-23-bridge-0.5.0-gog-game-tests.md`).
- 2026-12-23, G06 fail-closed: 92/100.
- 2026-12-23, Stage C (Steam UE4SS/ASI, EN, missing state, new campaign, reload; ESRZR-004 fixed in `547d2e0`): **98/100** (+6 из блока Steam/доп. сценарии; 2 балла остаются за DeskDive MCP).
- 2026-12-23, Stage B: опубликован prerelease `v0.5.0-dev.1`, все 6 публичных asset'ов проверены без авторизации (HTTP 200, размер, SHA256); оценка остаётся 98/100 (публикация не закрывает DeskDive MCP-проверку и не заменяет одобрение владельца для стабильного релиза).
- 2026-12-23, release 0.5.0: коммит `740cc53` (CI run `51396763111`) — `build=release`, core `7182cd16…`, ASI `d0a1d8bd…`; PASS в GOG UE4SS EN / GOG ASI RU / GOG no-state / Steam UE4SS RU / Steam ASI RU, in-session reload через LOAD, строгая DeskDive MCP-проверка (зарегистрированный приватный `deskdive.exe` PID 26604, `desktop_observe`). Было 100/100; draft `v0.5.0` подготовлен, публично не публиковался.
- 2026-12-23, ESRZR-005: владелец установил runtime ZIP через Vortex на GOG — Vortex определил тип `stalker2heartofchornobyl-scripts` и развернул только `main.lua`, без core/ASI; мост не загрузился, рейтинг нативный (24 805 / «Мастер (7/8)»). Дефект зарегистрирован (Issue #1). Подготовлено исправление: маркер `packaging/VortexComboMarker.pak` + `package.ps1`, архивы перепакованы из тех же проверенных бинарников (runtime `b9410af5…` 140 801 Б, UE4SS `562184c1…` 88 992 Б); проверка логики Vortex: выбран `ue4sscombo` (приоритет 29). **98/100** (−2 за упаковку до фактической Vortex-проверки установки на GOG).
- 2026-12-24, ESRZR-007 REPORTED→WITHDRAWN: владелец сообщил, что со старым мостом 0.4.0 открытие КПК/вкладки ощущались лучше; в текущей сессии логи показывают пересборку вкладок/страниц сторонними модами и hitch ~1.6–2.34 с, хуки моста 0.5.1 срабатывают один раз без ошибок. Затем владелец уточнил, что перепутал: речь о PDA Ready 1.1 vs 1.2, к мосту это не относится. Наблюдение снято (Issue #3 закрыт как not planned), запись сохранена как история; статус/баллы не меняются (98/100).
