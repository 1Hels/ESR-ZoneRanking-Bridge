ESR - ZoneRanking Integration Bridge 0.5.1

Требования:
- ExpSystemRanks 2.6.x (проверено на 2.6.2)
- ZoneRanking 1.4.x (ядро ZoneRankingAsi 1.4.5, SHA256 2a51122e...)
- Для UE4SS-редакции ZoneRanking: установленный UE4SS
- Для ASI-редакции ZoneRanking: установленный ASI-загрузчик

Установка:
1. Установите архив через Vortex (в корне архива папка Stalker2/).
   Vortex должен определить тип мода как «UE4SS Script-LogicMod Combo»
   и развернуть всё дерево Stalker2/ (core DLL, ASI и UE4SS-мод).
2. Перезапустите игру.
3. Проверьте лог: %LOCALAPPDATA%\Stalker2\Saved\ESRZoneRankingBridge.log
   (должно быть: CORE start version=0.5.0 build=release и PATCH installed ... sites=7).

Служебный файл VortexComboMarker.pak в Win64 — только маркер автоопределения Vortex; игра его не загружает.

Что делает мост:
- Очки игрока в рейтинге ZoneRanking = опыт ExpSystemRanks.
- Титул игрока = ранг ExpSystemRanks, независимо от места в таблице.
- Бонусы/очки ZoneRanking игроку отключены.
- Титулы NPC считаются по их очкам через пороги ESR.
- Портреты, NPC-симуляция и интерфейс ZoneRanking сохранены.
- Если state-файл ESR отсутствует или невалиден, очки/титул игрока остаются штатными ZoneRanking.

Ограничение: мост привязан к точной сборке ядра ZoneRanking 1.4.5.
Если ZoneRanking обновится, мост безопасно отключится и напишет об этом в лог.

Requirements (EN):
- ExpSystemRanks 2.6.x, ZoneRanking 1.4.x (ZoneRankingAsi core 1.4.5).
- UE4SS edition needs UE4SS; ASI edition needs an ASI loader.
- Install via Vortex, restart the game, check ESRZoneRankingBridge.log.
- Player points/rank come from ExpSystemRanks; NPC titles are point-based; ZoneRanking UI/portraits stay intact.
