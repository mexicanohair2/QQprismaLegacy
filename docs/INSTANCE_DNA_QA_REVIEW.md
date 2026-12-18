# Instance DNA v1 — актуальная независимая статическая QA-проверка

Дата: 2026-12-18  
Репозиторий: `mexicanohair2/QQprisma`  
Проверенная ветка: `feature/qqprisma-system-features`  
Проверенный HEAD: `e3e7019d7937e3766769dabded4299e30bcedf8c`  
Основа сравнения: `develop` @ `ca9f06ffbd768a261913b4b8791a84550c901584`  
Метод: чтение актуальных файлов GitHub и статический анализ. Локальная сборка и выполнение тестов недоступны.

## Итог

**Статус: needs_review. Не сливать до устранения замечаний и реального CI/build/test.**

Важно: предыдущая версия этого документа анализировала ранний снимок `f9fc4384d542aa17c183d88b895baedb9434bb3e`. Она устарела относительно проверенного HEAD. В текущей версии PR #2 уже присутствуют explicit artifact roots, типизированные метаданные из Prism API, отмена через Task, сравнение манифестов и Windows reparse-point detection. Старые замечания об отсутствии этих механизмов больше не являются корректным описанием HEAD e3e7019.

## Что подтверждено в текущем коде

- `makeInstanceDNARequest()` получает UUID, PackProfile components, Minecraft version и Java version из Prism API.
- Запрос содержит пять категорий корней: mods, jar mods, resource packs, shader packs и texture packs.
- `createInstanceDNAManifest()` обходит только переданные корни, а не весь instance root.
- Корни и потомки проверяются на canonical containment относительно instance root и allowlisted root.
- На Windows проверяется `FILE_ATTRIBUTE_REPARSE_POINT`; ошибки проверки атрибутов приводят к отказу операции.
- Хеширование SHA-256 потоковое, блоками 1 MiB.
- Установлены лимиты файлов, директорий, записей и суммарного объёма.
- Есть кооперативная отмена между обходом записей и блоками хеширования.
- Есть разбор схемы, проверка fingerprint и сравнение компонентов/артефактов.
- CMake source/test registration присутствуют в PR #2.
- Тестовый файл содержит проверки allowlist-поведения, traversal, symlink omission, лимитов, cancellation, детерминизма, сравнения и tampering.

## Оставшиеся замечания

### P1 — Категория корня не привязана к ожидаемому пути внутри сервиса

Файл: `launcher/qqsystems/InstanceDNA.cpp`, функция `createInstanceDNAManifest()`.

Проверка гарантирует, что переданный корень находится внутри instance root, но публичный `InstanceDNARequest` позволяет вызывающему коду указать произвольную директорию внутри экземпляра и пометить её, например, категорией Mods. Безопасность фактически зависит от того, что все вызывающие стороны используют только `makeInstanceDNARequest()`.

Риск: будущий вызывающий код может случайно передать config или другую приватную директорию и включить её содержимое в fingerprint.

**Требуемое действие:** сделать границу allowlist enforceable внутри сервиса: сопоставлять категорию с ожидаемым путём/Prism accessor либо скрыть произвольное создание запроса за узким API. Добавить тест, который передаёт `config/` как Mods и ожидает отказ. Не считать комментарий «trusted roots» достаточной защитой.

### P2 — Проверка изменений файла не является атомарным snapshot

Файл: `launcher/qqsystems/InstanceDNA.cpp`, `hashFile()`.

Проверяются canonical path, размер и время модификации до/после чтения. Это best-effort обнаружение изменений, а не гарантия идентичности открытого файлового объекта на всём интервале. Существующее описание PR корректно называет это best-effort.

**Требуемое действие:** сохранить это ограничение в пользовательской документации; не обещать атомарный snapshot. При необходимости усилить проверку стабильной file identity платформенными средствами.

### P2 — Windows reparse-point runtime coverage не подтверждено

Статический код содержит Windows-ветку, но тесты с реальными junction/reparse points на Windows не были выполнены и в текущем тестовом файле не подтверждены как runtime-покрытие.

**Требуемое действие:** добавить Windows-specific тесты для junction/directory reparse point и выполнить их на Windows runner.

### P2 — Task background execution не подтверждён тестом

Класс Task документирует, что прямой вызов `start()` исполняет задачу в вызывающем потоке. Текущий тест `taskWrapperPublishesCompletedManifest()` вызывает `task.start()` напрямую. Он проверяет результат Task, но не подтверждает запуск через Prism task runner и отсутствие блокировки UI.

**Требуемое действие:** интеграционный тест через реальный Prism task runner; до UI wiring не запускать синхронно из UI-потока.

## Проверки и блокировки

- GitHub source review текущего HEAD: выполнен.
- Сверка Prism API для MinecraftInstance и PackProfile: выполнена на develop.
- Сверка CMake registration в PR: выполнена.
- Qt tests: исходники проверены, **не запускались**.
- CMake configure/build: **не запускались**.
- GitHub Actions для PR head: workflow runs не возвращены.
- Windows runtime/reparse-point validation: **не выполнена**.
- Независимая динамическая QA: **не выполнена**.

Отсутствие workflow runs — не успешный CI. Статическая проверка не заменяет компиляцию и runtime tests.

## Решение

Сохранить текущую реализацию как кандидат на интеграцию. Перед слиянием закрыть P1 по принудительной привязке категории к допустимому корню, добавить соответствующий тест и получить успешную сборку/Qt tests на Windows. Затем повторить независимую проверку актуального commit SHA.

Никакие изменения в `develop` этим аудитом не выполнялись.


## Follow-up review — category/root binding fix (2026-12-18)

Reviewed the implementation after the Instance DNA artifact-root hardening changes.

### P1 finding status: addressed in source, pending execution
- `createInstanceDNAManifest()` now independently derives the approved Prism path for every artifact category from `instanceRoot`.
- `JarMods` is bound to `instanceRoot/jarmods`.
- Mods, resource packs, shader packs and texture packs are bound to the active Prism game root using the same `minecraft` versus `.minecraft` selection rule as `MinecraftInstance::gameRoot()`.
- Caller-provided roots are compared against the derived absolute path before any directory is opened or scanned.
- Duplicate category entries are rejected.
- A caller can no longer relabel `config/` as Mods merely by supplying that path in `InstanceDNARequest`.
- The public header now documents that the service enforces category-to-directory mapping.

### Regression coverage added
- Added `rejectsCategoryRelabelingOfConfigDirectory()`.
- Added `acceptsPrismDotMinecraftGameRootWhenItIsActive()`.
- Updated existing fixture paths to match Prism's actual game-root layout.
- Updated deterministic relative-path expectations to include `minecraft/`.

### Static review observations
- The derived directory mapping matches the current `MinecraftInstance.cpp` implementations of `gameRoot()`, `jarModsDir()`, `modsRoot()`, `resourcePacksDir()`, `shaderPacksDir()`, and `texturePacksDir()` on `develop`.
- The root identity check is lexical/absolute-path based and is followed by the existing canonical containment and link/reparse-point checks. It does not replace those checks.
- No application files outside Instance DNA and its tests were changed in this follow-up.

### Verification status
- GitHub source re-read after commits: completed.
- Category-to-root mapping static comparison against Prism accessors: completed.
- Regression tests authored and registered in the existing Qt test executable.
- CMake configure/build: not run.
- Qt tests: not run.
- Windows junction/reparse-point runtime tests: not run.
- GitHub Actions workflow runs for the current PR head: none returned.
- Independent dynamic QA: not completed.

**Decision:** the previously reported P1 category/root confusion is addressed by the current source implementation, but QQSYS-001 remains `needs_review` until compilation, Qt tests and Windows runtime validation are executed. Do not merge PR #2.


## Windows junction regression follow-up — 2026-12-18

### Change
- Added Windows-only Qt test `omitsWindowsDirectoryJunctionsAndRecordsWarning()` in `tests/InstanceDNA_test.cpp`.
- The test creates a directory junction with Windows `mklink /J`, points it from the allowlisted Mods directory to a directory outside the instance, and asserts that the target file is not included and a `filesystem-link-omitted` warning is recorded.
- The test uses a real Windows filesystem junction rather than relying on `QFile::link()`, which may not exercise the Windows reparse-point branch.

### Verification
- Test source re-read from GitHub after commit.
- Windows-only code is guarded by `Q_OS_WIN`; the existing non-Windows symlink test remains under `#ifndef Q_OS_WIN`.
- This test has **not** been compiled or executed. Windows runner validation remains outstanding.
- The test does not prove that the Windows reparse-point branch passes at runtime.

### Current decision
- Static source status: junction regression coverage authored.
- Runtime status: `needs_review`.
- Keep PR #2 Draft and unmerged pending Windows build, Qt tests, and task-runner integration validation.
