# ESR - ZoneRanking Integration Bridge

Совместимый мост между **ExpSystemRanks (ESR)** и **ZoneRanking 1.4.x** (ядро `ZoneRankingAsi` 1.4.5).
Работает и с UE4SS-редакцией ZoneRanking, и с ASI-редакцией: ядро интеграции одно и то же.

## Что делает мост

- Очки игрока в таблице «Рейтинг» ZoneRanking = опыт из `ExpSystemRanks`.
- Титул и тир игрока берутся из `ExpSystemRanks` (`gamma_tier`, локализованное название ранга), а не из места в таблице.
- Оригинальная формула очков ZoneRanking для игрока отключена: бонусы за фракцию/статистику/радио не начисляются.
- Титулы NPC определяются по их очкам через пороги ESR `0 / 2000 / 3000 / 5000 / 8000 / 12000 / 17000 / 24000`, а не по месту в списке.
- Портреты, симуляция NPC, интерфейс, фракционный ранг и остальные функции ZoneRanking сохранены.
- Подсказки вкладки обновляются для русского и английского языков.
- При отсутствии или невалидности файла состояния ESR мост не подменяет очки и титул
  игрока — работает штатный рейтинг ZoneRanking; титулы NPC остаются по порогам ESR.

## Требования

- Установленный `ExpSystemRanks` 2.6.x (проверялось на 2.6.2) с файлом состояния
  `%LOCALAPPDATA%\Stalker2\Saved\ExpSystemRanks_State.txt`.
- Установленный `ZoneRanking` 1.4.x (ядро 1.4.5, SHA256 `2a51122e…`; UE4SS или ASI редакция).
- Одна из обёрток загружается автоматически:
  - ASI-редакция ZoneRanking: `ESRZoneRankingBridge.asi` рядом с `ZoneRankingAsi.asi`.
  - UE4SS-редакция ZoneRanking: Lua-мод `ue4ss/Mods/ESRZoneRankingBridge` + `ESRZoneRankingBridgeCore.dll`.
- Если присутствуют обе обёртки, ядро всё равно запускается один раз (защита от двойного патча).

## Установка (Vortex)

Архив содержит папку `Stalker2/` в корне — устанавливается как обычный Vortex-мод без ручной распаковки.
Vortex определяет его как «UE4SS Script-LogicMod Combo» и разворачивает `ESRZoneRankingBridgeCore.dll`,
`ESRZoneRankingBridge.asi` и UE4SS-мод. После установки перезапустите игру.
В `Stalker2\Binaries\Win64` должны появиться `ESRZoneRankingBridgeCore.dll` и `ESRZoneRankingBridge.asi`;
файл `VortexComboMarker.pak` в той же папке — служебный маркер автоопределения Vortex, игра его не загружает.

## Проверка работы

Лог: `%LOCALAPPDATA%\Stalker2\Saved\ESRZoneRankingBridge.log`.

Признаки успешного подключения:

```text
CORE start version=0.5.1 build=...
STATE xp=... tier=... lang=ru title="..."
CORE found ZoneRankingAsi module base=0x...
PATCH installed ... sites=7
```

Если ядро ZoneRanking обновилось и сигнатуры не совпали, мост ничего не патчит и пишет
`PATCH validation failed: unsupported ZoneRankingAsi build?` — игра продолжает работать с оригинальным ZoneRanking.

## Ограничения

- Привязка к точной сборке ядра `ZoneRankingAsi` 1.4.5 (SHA256 `2a51122e…`). При обновлении ZoneRanking паттерны нужно перепроверить.
- Пороги тиров NPC сейчас берутся из значений ESR по умолчанию. ESR 2.6.2 не пишет пороги в state-файл; мост уже умеет читать опциональные поля `threshold_2..threshold_8` / `thresholds=...`, если они появятся.
- Сводный фракционный ранг ZoneRanking и его подписи не изменяются.

## Сборка и тесты

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

Скрипт удаляет старые бинарники, собирает `ESRZoneRankingBridgeCore.dll`, `ESRZoneRankingBridge.asi`
и запускает офлайн-тесты (`bridge_tests.exe`, `hook_tests.exe`).
Проверка конкретного файла `ZoneRankingAsi`:

```powershell
python tests\verify_zoneranking_patterns.py <path-to-ZoneRankingAsi.asi-or-.dll>
```
