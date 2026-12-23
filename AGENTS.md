# AGENTS.md — ESR - ZoneRanking Integration Bridge

Перед любой работой, сборкой или выдачей результата прочитать этот файл и документы `quality/`.

## Назначение проекта

Отдельный совместимый мост между `ExpSystemRanks` (ESR) и `ZoneRanking 1.4.x` (ядро `ZoneRankingAsi` 1.4.5).
Одно нативное ядро (`ESRZoneRankingBridgeCore.dll`) и две тонкие обёртки: ASI и UE4SS Lua.
Проект не изменяет исходники ExpSystemRanks или ZoneRanking и не распространяет их бинарники.

## Обязательные правила

- Общение и отчёты — на русском, кратко и по фактам. Не заявлять PASS без выполненной проверки.
  Различать: compile-pass, offline/host-pass, game-pass, blocked/not-run.
- GitHub — канонический источник и CI сборки. Рабочие изменения вести в dev-ветке; не перезаписывать
  существующие релизы, теги и чужие ветки. В каждом отчёте указывать точный SHA, CI run и хеши артефактов.
- Перед сборкой удалять старые бинарники. В собранном ядре и логе должна быть версия (`0.5.0`); лог
  стабильно пишется в `%LOCALAPPDATA%\Stalker2\Saved\ESRZoneRankingBridge.log`.
- Runtime-ZIP обязан содержать `Stalker2/` в корне архива (Vortex-установка без ручной распаковки).
  Source-ZIP хранить отдельно; в runtime не включать исходники, промежуточные файлы и логи.
- Любая интеграция с ZoneRanking должна быть fail-closed: проверять точные сигнатуры/вызовы и при
  несовпадении не патчить игру, а писать причину в лог. При обновлении ZoneRanking паттерны перепроверять.
- Сохранять `quality/DEFECT_REGISTER.md`, `quality/TEST_MATRIX.md`, `quality/ACCEPTANCE.md`,
  `quality/WORK_PROGRESS.md`, `quality/WORK_ITEMS.md`. Новые результаты добавлять с точным SHA/сборкой,
  не удаляя старые записи. Не выдавать незавершённые проверки за пройденные.
- Не публиковать в публичный репозиторий пользовательские сохранения, сырые логи, персональные данные,
  адреса памяти и приватные вложения. Для чувствительных доказательств достаточно обезличенного описания.
- Не менять без разрешения владельца стабильные релизы ESR/ZoneRanking, Vortex-профили и чужие установки.

## Координация тестов Stalker 2 между агентами (алгоритм v2, 2026-12-23)

- На одной машине работает несколько агентов; одновременный запуск Stalker 2 любой сборки/профиля/способа и DeskDive запрещён. Общий протокол: `C:\Users\РусланПК\Documents\Stalker2-TestTurn\`, инструкция `README.md`, helper `TurnQueue.ps1` (v2), тесты `tests\TurnQueue.Tests.ps1`.
- **Только через helper:** любой слот начинается с `Enter-Stalker2TestTurn -Agent ... -Task ... -ExpectedMinutes ...`, который ставит FIFO-талон и сам берёт `turn.lock`. Не использовать самодельный захват `turn.lock`, не писать `status.json` вручную (запись атомарная, с token/heartbeat/processes).
- **Ожидание без lock:** helper никогда не удерживает `turn.lock`, пока ждёт чужой `Stalker2*`. Если чужой процесс есть, голова очереди освобождает lock, пишет `wait-foreign` и ждёт. Остальные ждут свою позицию в FIFO; обгонять очередь нельзя.
- **Регистрация процессов:** сразу после запуска каждого процесса (лончер Steam/`Stalker2.exe`, `Stalker2-Win64-Shipping.exe`, приватный `deskdive.exe mcp`) вызвать `Start-Stalker2TurnProcess` или `Register-Stalker2TurnProcess`. Для Steam-лончера дождаться дочернего shipping-процесса, зарегистрировать оба и не выходить из скрипта до его завершения (не оставлять асинхронный `-applaunch` без наблюдения).
- **Heartbeat:** во время слота вызывать `Update-Stalker2TestTurn -Turn $turn -Note ... -MinIntervalSec 20` не реже раза в 30 с (включая загрузку/ожидание/soak). Слот без heartbeat дольше `StaleSlotSec` (600 с) считается зависшим.
- **Завершение:** в `finally` вызвать `Stop-Stalker2TurnProcesses -Turn $turn -WaitSeconds 15`, восстановить своё окружение/логи/сохранения и только затем `Exit-Stalker2TestTurn -Turn $turn`. Helper сам проверяет зарегистрированные процессы, пишет `idle` до освобождения lock и закрывает handle; после `Exit` никаких действий с очередью не выполнять.
- **Аварийные процессы:** если контроллер слота упал/завис, следующий FIFO-голова автоматически убирает только процессы, зарегистрированные этим слотом (строгая сверка PID + времени создания + пути), и при stale heartbeat завершает сам контроллер слота. Незарегистрированные чужие `Stalker2*` автоматически не убиваются: ждать, писать диагностику в `events.jsonl`, при затяжном простое решает владелец.
- **DeskDive:** использовать только внутри своего слота. Не вызывать `session_stop` у общего MCP-процесса OpenCode (это завершает сессию другим агентам); поднимать собственный `deskdive.exe mcp --headless` на слот (stdio JSON-RPC), при завершении закрыть только свой экземпляр/вызвать `session_stop` только для него и убедиться, что он завершён до `Exit-Stalker2TestTurn`. Чужие MCP-процессы не трогать.
- **Чужие установки:** запускать только свою назначенную копию/установку; не изменять чужие установки, `UserDir`, сохранения и логи. Если во время слота появился чужой `Stalker2*` — зафиксировать загрязнение, не считать замер чистым; при необходимости безопасно завершить свой тест.
- **Закреплённые установки (решение владельца, 2026-12-23):** `OpenCode-PDA` (ранняя инициализация ПДА) работает на штатных Steam/GOG-установках как раньше (staging/бэкап/восстановление и проверка целостности обязательны до `Exit-Stalker2TestTurn`); `Codex-DeepSeek` (Stalker Anomaly / prologue harness) — только на изолированной `D:\Program Files (x86)\STALKER 2 Heart of Chornobyl-vanila for codex`; `OpenCode-ESR-Bridge` — только на собственных изолированных копиях из Steam/GOG в `D:\Mods for stalker\ESR-ZBR-Test\`. Оригинальные Steam/GOG-установки не изменяет только ESR-Bridge; Codex их не трогает; OpenCode-PDA восстанавливает их в своём слоте.
- Полный алгоритм, разбор инцидентов 2026-12-23 и примеры скриптов — в `C:\Users\РусланПК\Documents\Stalker2-TestTurn\README.md`.

## Хранение релизов на диске D (решение владельца, 2026-12-23)

- Корневая папка хранения: `D:\Mods for stalker\`. Готовые версии, архивы и релизные папки
  наших модов лежат в `D:\Mods for stalker\ESR-Mods\`:
  - `D:\Mods for stalker\ESR-Mods\ESR-ZoneRanking-Bridge\releases\<версия>\` (текущий кандидат —
    `releases\ESR-ZoneRanking-Bridge-0.5.0-release-ready\`; история и `legacy\` — рядом);
  - общие моды (`ExpSystemRanks\`, `ESR-EngineDiscovery\`) — в `D:\Mods for stalker\ESR-Mods\`.
- `C:\Users\РусланПК\Downloads` — только временный обмен/выгрузка; после сборки/проверки версии
  переносить/дублировать в `D:\Mods for stalker\ESR-Mods\` и синхронизировать с GitHub draft/release.
- Активный git-репозиторий остаётся в `C:\Users\РусланПК\Documents\ESR-ZoneRanking-Bridge`;
  в `D:\Mods for stalker\ESR-Mods\ESR-ZoneRanking-Bridge\source-snapshot\` хранится снимок
  исходников/документации. Не изменять `D:\Vortex Mods\`, `D:\Mods for stalker\ESR-ZBR-Test\`,
  установки игр и чужие проекты.
- Промт для других агентов: `D:\Mods for stalker\PROMPT_FOR_AGENTS.md`.
