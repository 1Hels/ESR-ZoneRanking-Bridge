# Технический разбор интеграции ESR → ZoneRanking 1.4.5

## Проверенная цель

- `ZoneRankingAsi.asi` (ASI-редакция) и `ZoneRankingAsi.dll` (UE4SS-редакция) 1.4.5 байт-в-байт совпадают:
  размер `1 242 112` Б, SHA256 `2a51122ed4cd61060b459629a9cbb204ac4b5b35470e6f4068d99f3f62cd34d2`.
- `ZoneRanking - UE4SS 1.4` из Vortex staging содержит то же ядро SHA256 `2a51122e…`.
- `ExpSystemRanks_State.txt` (формат 1, ESR 2.6.2) содержит `experience`, `gamma_tier`,
  `gamma_title_ru`, `gamma_title_en`, `gamma_title_localized`, `language`.

## Архитектура моста

Одно нативное ядро `ESRZoneRankingBridgeCore.dll` (C++17, статический CRT, только `KERNEL32.dll`).
Две тонкие обёртки:

1. `ESRZoneRankingBridge.asi` — импортирует `BridgeStart` из ядра, запускает его в отдельном потоке из `DllMain`.
2. `ue4ss/Mods/ESRZoneRankingBridge/Scripts/main.lua` — вызывает
   `package.loadlib("ESRZoneRankingBridgeCore.dll", "luaopen_esrbridge")`; ядро экспортирует
   `luaopen_esrbridge`, который запускает `BridgeStart` и возвращает 0. C++ ABI UE4SS не используется.

Ядро каждые 250 мс читает state-файл ESR и ищет загруженный модуль `ZoneRankingAsi.dll` или `ZoneRankingAsi.asi`.
При совпадении сигнатур ставит 7 call-site патчей через трамплины, выделенные в пределах ±1.25 ГБ от модуля.

## Найденные точки в ядре ZoneRanking 1.4.5

| RVA | Назначение | Патч |
|---|---|---|
| `0x3dbe0` | `spielerPunkte()`: формула очков игрока (убийства, квесты, фракция, помощь, ×1.5) | не патчится; заменены 5 вызовов |
| `0x194ae`, `0x1ba27`, `0x31c53`, `0x3b746`, `0x3b76b` | вызовы `0x3dbe0` | → `BridgePointsHook` (возвращает `experience` ESR) |
| `0x393d0` | форматирование титула вида `Title (N/8)` | не патчится; заменены 2 вызова |
| `0x1a9d2` | вызов `0x393d0` для строки списка | → `BridgeRowTitleHook` |
| `0x1b31c` | вызов `0x393d0` для сводного титула игрока | → `BridgeSummaryTitleHook` |
| `0x293eb` | вызов `0x393d0` для фракционного ранга | **не** патчится |
| `0x19f20` | обновление UI страницы рейтинга | не патчится |
| `0x31640` | сборка и сортировка списка рейтинга | не патчится |

### Строка списка

В `0x19f20` текущий элемент списка лежит по `[caller_rsp + 0x58]` (RSP функции не меняется после пролога).
Структура элемента (создаётся в `0x17040`):

- `+0x30` — `int64 points`;
- `+0x38` — `uint8 is_player` (`1` у игрока);
- `+0x3c` — `int place`.

`BridgeRowTitleHook` читает элемент, для игрока берёт тир/титул ESR, для NPC считает тир по `points`
через пороги ESR и подставляет соответствующее локализованное название из таблицы ZoneRanking.

### Языковые блоки ZoneRanking

Массив из 18 блоков по `0x140` байт начинается с RVA `0xfff40`:

`en, de, ru, uk, pl, fr, it, pt-BR, tr, zh-Hans, zh-Hant, es, es-419, cs, ja, ko, sr, ar`.

Поля блока:

- `+0x00` — `const char*` код языка;
- `+0x10` — `const wchar_t*` формат `Rank %d`;
- `+0x70..+0xa8` — 8 указателей на локализованные названия тиров;
- `+0xb0` — подсказка (`hinweis`), `+0xb8` — текст «нет статистики» (`leer`).

Активный блок определяется по паре `(указатель на титул, указатель на формат)` с уточнением по коду языка из ESR state.
Для `ru`/`en` подсказки заменяются на тексты про ExpSystemRanks.

## Поведение и state-контракт

- Читается `%LOCALAPPDATA%\Stalker2\Saved\ExpSystemRanks_State.txt`.
- Принимается только `format_version=1`, `status=ready`, наличие `experience`.
- `gamma_tier` используется как есть (1..8); при отсутствии вычисляется по порогам.
- Титул игрока: `gamma_title_localized` → `gamma_title_ru/en` → таблица ZoneRanking.
- Последнее валидное состояние сохраняется при временной недоступности/недописанном файле.
- Пороги NPC определяются по `thresholds`: если в state заданы опциональные
  `threshold_2..threshold_8` или `thresholds=...` (например, ESR с экспортом настроек), используются они.
  Иначе мост читает актуальные пороги напрямую из загруженного `ESRNativeCore.dll` ESR 2.6.2
  (read-only по фиксированному RVA `0x470d0` с проверкой точного билда: PE timestamp/size, magic
  `format_version=1`, строго возрастающие пороги; лог `thresholds=esr-live(2.6.2)`).
  При несовпадении билда ESR или отсутствии модуля — fail-closed откат на дефолты
  `0, 2000, 3000, 5000, 8000, 12000, 17000, 24000` (`thresholds=default(ESR)`).

## Безопасность и fail-closed

Перед патчем проверяются:

- PE x64, `SizeOfImage`;
- 5 сигнатур функций (`0x19f20`, `0x31640`, `0x3dbe0`, `0x393d0`, `0x39330`);
- 7 call-site: опкод `E8` и точная цель;
- таблица из 18 языковых блоков и указатели на коды/титулы.

При несовпадении патч не ставится, в лог пишется причина. `BridgeStop` восстанавливает оригинальные `rel32`.
