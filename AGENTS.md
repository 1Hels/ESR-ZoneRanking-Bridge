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

## Координация запусков Stalker 2 (владелец, 2026-12-23)

- Одновременный запуск Stalker 2 любой сборки/профиля/способа и DeskDive запрещён. Общий протокол и очередь:
  `C:\Users\РусланПК\Documents\Stalker2-TestTurn\` (`README.md`, `TurnQueue.ps1`, `turn.lock`, `status.json`).
- Перед любым запуском игры или DeskDive взять эксклюзивный `turn.lock` (`FileMode.OpenOrCreate`,
  `FileAccess.ReadWrite`, `FileShare.None`) и держать поток до конца теста, включая восстановление окружения.
  Если lock занят — ждать; чужие процессы не убивать.
- После захвата lock проверить отсутствие чужих `Stalker2*`; если чужой процесс уже идёт — отпустить lock и ждать.
  Запускать только свои тестовые копии/профили; не изменять чужие установки, UserDir, сохранения и логи.
- Для длительных тестов (>2ч) указывать в `status.json` `agent`, `task`, `pid`, `started`, `expected_end`,
  обновлять `heartbeat`. В `finally` остановить свою игру, восстановить окружение, закрыть `turn.lock`,
  обновить `status.json`. Если во время слота появился чужой `Stalker2*` — замеры не считать чистыми.
- DeskDive использовать только внутри своего turn-слота; перед освобождением очереди закрыть свой DeskDive
  (`session_stop`), чужой MCP-процесс не трогать. Видимые UI-проверки выполнять через DeskDive, отделяя их
  в отчёте от host/hidden PASS.

## Сборка и проверки

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1     # сборка + unit-тесты
powershell -ExecutionPolicy Bypass -File .\package.ps1   # runtime ZIP + source ZIP
python tests\verify_zoneranking_patterns.py <ZoneRankingAsi.asi-or-.dll>
```

Текущая цель совместимости: `ZoneRankingAsi` 1.4.5, SHA256
`2a51122ed4cd61060b459629a9cbb204ac4b5b35470e6f4068d99f3f62cd34d2`,
и ESR state format 1 (`ExpSystemRanks_State.txt`, ESR 2.6.x).
