# QQPrisma — аудит исходных проектов и безопасности

**Дата снимка:** 2026-12-18  
**Целевой проект:** `mexicanohair2/QQprisma`  
**Базовая ветка:** `develop`  
**Базовый commit:** `ca9f06ffbd768a261913b4b8791a84550c901584`  
**Эта запись:** предварительный аудит источников, не сертификат безопасности и не заключение о полном отсутствии вредоносного кода.

## 1. Итог

На дату аудита ни один сторонний репозиторий не прошёл полный malware-аудит. Были просмотрены метаданные, лицензии и отдельные исходные файлы. Исполняемые файлы не скачивались и не запускались; полный checkout, SAST/DAST, SBOM, анализ всех зависимостей и изолированная сборка не выполнялись.

**Нельзя считать Millida, Modrinth, Lunar, Dawn или Badlion полностью проверенными на вирусы.** Наличие открытого исходного кода, CI и заявленного сканирования релизов само по себе этого не доказывает.

Рекомендация: не копировать целые проекты. Сохранять Prism Launcher как основу QQPrisma, а функциональность переносить независимо, после проверки конкретного модуля, лицензии, зависимостей и тестов.

## 2. Состояние QQPrisma

- Репозиторий: https://github.com/mexicanohair2/QQprisma
- Default branch: `develop`
- Проверенный HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`
- PR #2: https://github.com/mexicanohair2/QQprisma/pull/2
- PR #2 — Draft, не слит; Instance DNA manifest v1. В описании PR указано, что CMake configure/build и Qt tests ещё не запускались.
- GitHub Actions для QQPrisma на момент запроса вернули 0 workflow runs.
- Ветка аудита создаётся отдельно от `develop`; production/main/develop не меняются.
- Java Edition only. Bedrock исключён из объёма QQPrisma.

## 3. Реестр источников

| Источник | Что подтверждено | Лицензия / ограничения | Решение |
|---|---|---|---|
| Prism Launcher — https://github.com/PrismLauncher/PrismLauncher | Текущая техническая база QQPrisma; C++/Qt, управление экземплярами и запуском | Репозиторий указывает GPL-3.0-only; сохранять лицензионные уведомления и совместимость производной работы | Продолжать развивать существующую основу, не дублировать её механизмы |
| Millida — https://github.com/millida/launcher | Публичный Tauri/Rust/React лаунчер; каталоги, профили, моды, Java, серверы, социальные функции, резервные копии | Корневой LICENSE — GPL-3.0; проверить также лицензии vendored/third-party компонентов. README заявляет VirusTotal-проверку установщиков и подпись; это заявление проекта, не независимая проверка в рамках этого аудита | Использовать идеи; точечное заимствование кода только после GPL-совместимости и проверки конкретного файла |
| Modrinth App — https://github.com/modrinth/code | Публичный monorepo; приложение находится в `apps/app`; Rust/Tauri и frontend-компоненты | `apps/app/COPYING.md` указывает GPL-3.0-only; отдельные пакеты могут иметь собственные лицензии. Брендинг Modrinth запрещён без письменного разрешения | Использовать каталог, метаданные и workflow как функциональный ориентир; код — только после пакетного license review |
| Lunar Client — https://github.com/LunarClient | Публичная организация и отдельные проекты/API, включая Apollo и ServerMappings; полный исходный код клиента не подтверждён как публичный | Лицензии проверять отдельно для каждого репозитория | Не искать обходные/неофициальные сливы; брать только общие идеи и публичные API при необходимости |
| Dawn (бывший Feather) — https://dawn.gg/ ; https://dawn.gg/thirdparty | Официальный сайт описывает клиент, модули, HUD, voice, waypoints, пользовательские моды. Есть отдельный список third-party лицензий | У каждого компонента собственная лицензия; наличие стороннего кода в third-party list не даёт автоматически права копировать весь клиент | UX и функции — ориентир; копирование исходников/ассетов не одобрено без проверки происхождения и лицензии каждого компонента |
| Badlion — https://github.com/BadlionClient | Официальная GitHub-организация содержит публичные API, но не полный исходный код клиента. BadlionClientModAPI — MIT | MIT применима только к конкретному репозиторию/API; не к закрытому клиенту | Использовать каталог игровых функций как идеи; API брать только если появится конкретная интеграционная задача |
| Исторический сторонний Badlion source archive — https://github.com/bastianleicht/badlion-src | Неофициальный исторический архив, не подтверждённый как официальный полный исходник | Происхождение, права на включённые компоненты и лицензии не подтверждены | Не копировать и не включать в QQPrisma |
| 16x Launcher | Точное название/официальный репозиторий не установлены однозначно | Нельзя проверять лицензию или безопасность неидентифицированного проекта | Требуется точная ссылка на репозиторий; до этого исключён из любых заимствований |

## 4. Что фактически просмотрено

### 4.1 Millida

Изучены отдельные исходные файлы:
- `src-tauri/src/secrets.rs`
- `src-tauri/src/navguard.rs`
- `src-tauri/src/update_start.rs`
- `src-tauri/src/packdrop.rs`
- `src-tauri/src/engine/mod.rs`
- `.github/workflows/verify.yml`
- корневой README и workflow directory.

Наблюдения:
- `navguard.rs`: внешняя навигация из главного/overlay webview блокируется и открывается во внешнем браузере. Это полезный defense-in-depth принцип.
- `packdrop.rs`: UI получает ID принятого системой файла, а не произвольный путь от webview; чтение начинается после пользовательского подтверждения. Хороший принцип границы доверия.
- `update_start.rs`: отложенная установка обновления и проверка подписи вынесены из UI-потока; переносить можно только после адаптации к QQPrisma updater и тестирования.
- `secrets.rs`: токены хранятся через AES-256-GCM; на Windows предусмотрен DPAPI. Найден участок, требующий отдельного исправления/экспертной проверки: `seal_device_key()` использует `dpapi(key, true).unwrap_or_else(|| key.to_vec())`, то есть при сбое DPAPI возвращает исходный ключ. Позже путь входа проверяет возможность защиты, но первоначальный путь создания ключа сохраняет результат `seal_device_key`. Нельзя переносить этот механизм как есть. Требование QQPrisma: fail-closed — если системная защита ключа не сработала, не сохранять секрет в открытом виде; показать ошибку и не продолжать сохранение токенов.
- README предлагает установку Unix-командой вида `curl ... | sh`. Это не доказательство вредоносности, но риск цепочки поставки: удалённый скрипт исполняется напрямую. Не использовать такой способ для установки или анализа в рамках QQPrisma.
- Workflow `verify.yml` описывает периодическую сверку распространяемых файлов с контрольными суммами и подписью. Сам факт наличия workflow не подтверждает, что конкретный релиз прошёл проверку; требуется смотреть результаты конкретного run и артефакты.

**Статус Millida:** частичный ручной просмотр исходников; вредоносные функции не подтверждены, но и отсутствие malware не доказано. Один конкретный security concern отмечен выше.

### 4.2 Modrinth

Проверено:
- корень monorepo и наличие `apps/app`;
- `apps/app/COPYING.md`;
- `apps/app/LICENSE`.

Подтверждено:
- приложение Modrinth App распространяется под GPL-3.0-only;
- правила копирования прямо указывают, что пакеты могут иметь отличающиеся лицензии;
- брендинг Modrinth нельзя включать без письменного разрешения.

Не выполнено:
- анализ Rust crates и npm/pnpm зависимостей;
- просмотр полного набора Tauri commands, update/download pipeline и file operations;
- SAST и проверка бинарных релизов.

### 4.3 Badlion, Lunar, Dawn

- Официальная организация Badlion показывает публичный BadlionClientModAPI и другие API/инструменты, а не полный клиент. Лицензия BadlionClientModAPI — MIT.
- Репозиторий LunarClient содержит публичные API/инструменты, но просмотренная информация не подтверждает открытый исходник самого Lunar Client.
- Официальная страница Dawn указывает, что Feather стал Dawn. На Dawn Third-party странице перечислены компоненты и их лицензии; эти лицензии относятся к указанным компонентам, а не дают разрешение копировать весь Dawn.
- Исторические и неофициальные архивы клиентов не рассматриваются как надёжные источники для заимствования.

## 5. Кандидаты функциональности для QQPrisma

Это приоритетный backlog для самостоятельной реализации на C++23/Qt поверх Prism Core. Это не утверждение о наличии готового или проверенного кода.

| Приоритет | Модуль | Требуемый результат | Заимствовать |
|---|---|---|---|
| P0 | Mod/Modpack catalog | Поиск, фильтры, страницы проекта, версии и файлы | API/форматы и идеи Modrinth; проверить актуальные API terms |
| P0 | Dependency resolver | Разрешение зависимостей с учётом версии Minecraft и loader | Алгоритмические идеи; независимая реализация и тесты |
| P0 | Mod compatibility | Проверка loader/game version, конфликтов и отсутствующих зависимостей | Модель данных и workflow Millida/Modrinth |
| P0 | Import/export | Импорт/экспорт сборок и профилей, включая mrpack где совместимо | Форматы и UX; безопасный parser |
| P0 | Java manager | Поиск/установка подходящей Java Runtime и проверка версии | Workflow Millida, использовать проверенные официальные источники runtime |
| P0 | Instance backup | Резервные копии экземпляров и миров, проверка целостности и восстановление с подтверждением | Идеи Millida; транзакционная реализация |
| P1 | Update center | Обновления клиента/модов/сборок, preview, backup и rollback | Идеи Millida/Modrinth; обязательная подпись/хэши |
| P1 | Download manager | Очередь, прогресс, повторы, отмена, проверка размера и SHA-256 | Общие workflow |
| P1 | Built-in HUD | FPS, ping, CPS, keystrokes, coordinates, armor/potions, zoom, waypoints | Функциональные идеи Badlion/Lunar/Dawn; собственный код и UI |
| P1 | HUD editor | Перемещение, масштабирование, видимость и профили HUD | Dawn/Feather как функциональный ориентир |
| P2 | Replay/media | Запись и просмотр игрового процесса | Идеи Millida; отдельный анализ производительности/лицензий |
| P2 | Friends/voice | Приглашения, чат и голос | Идеи; отдельный privacy/security проект |
| P2 | Hosting | Локальный/удалённый сервер и контроль затрат | Идеи; не включать в первый релиз без отдельного threat model |

## 6. Обязательные правила безопасности для QQPrisma

1. **Никакого слепого переноса.** Каждый файл/компонент получает source URL, commit SHA, лицензию, список изменений и владельца проверки.
2. **Fail-closed для секретов.** Не сохранять токены/ключи в открытом виде при сбое DPAPI/OS keychain.
3. **Подписанные обновления.** Проверять подпись, хэш, издателя и целевой канал до установки; не запускать скачанный файл до верификации.
4. **Без shell-pipe install.** Не выполнять удалённый скрипт напрямую из сети.
5. **Недоверенные архивы.** Ограничения на размер, число файлов, глубину, пути, symlinks/reparse points, zip-slip, дубликаты и decompression bombs.
6. **Путь и разрешения.** Не позволять webview произвольно выбирать системные пути/запускать команды; все файловые операции через узкий C++ API с подтверждением.
7. **Сеть.** Allowlist официальных endpoint-ов; TLS; не отправлять логи/списки модов/миры/токены без явного согласия.
8. **Зависимости.** Lockfiles, SBOM, лицензии, CVE audit, проверка maintainer/release provenance; обновления только через review.
9. **Изоляция.** Сборка и запуск подозрительных компонентов в disposable sandbox без пользовательских токенов и Minecraft-профилей.
10. **Обратимость.** Перед изменением instance/world/modpack создавать проверенную резервную копию; restore только после подтверждения.
11. **Тесты.** Unit, integration, malformed archive, path traversal, cancellation, interrupted download, tampered manifest/signature, corrupted backup, Windows-specific tests.
12. **Никаких обещаний «100% без вирусов».** Можно сообщать только конкретные выполненные проверки, их версии, дату и результаты.

## 7. Что требуется для полноценного malware/security аудита

Для каждого репозитория и каждой конкретной версии:
- зафиксировать commit SHA и release tag;
- получить полный исходный snapshot и все submodules;
- проверить workflow permissions, third-party Actions pinned by SHA, release automation и install scripts;
- собрать SBOM (CycloneDX или SPDX);
- выполнить dependency audit (Rust `cargo audit`, npm/pnpm audit, C++ dependency inventory);
- выполнить SAST (CodeQL/аналог) и secret scanning;
- проверить подозрительные сетевые endpoints, process execution, persistence/autostart, credential storage, filesystem traversal, dynamic loading;
- получить официальные release binaries, проверить подписи и SHA-256;
- прогнать бинарники через несколько актуальных AV engines/мультисканер и анализировать false positives;
- запустить только в disposable VM/sandbox без реальных аккаунтов;
- сохранить отчёты, версии инструментов, hashes и логи;
- провести ручное независимое code review.

На дату этой записи перечисленные процедуры не завершены. Отсутствие найденного IOC в просмотренных фрагментах не означает clean bill of health.

## 8. Блокировки и уточнения

- «16x Launcher» не идентифицирован однозначно. Нужен точный URL репозитория, прежде чем оценивать исходники.
- Полный исходный код Lunar/Dawn/Badlion не подтверждён как доступный для законного повторного использования.
- Для Modrinth необходимо отдельно проверить лицензию каждого пакета, который будет заимствован.
- Для Millida нужен полный dependency + source audit; текущий просмотр нескольких файлов недостаточен.
- У QQPrisma пока нет workflow runs на проверенном HEAD; собственная CI security pipeline ещё не подтверждена.

## 9. Следующие этапы

1. Завершить точную идентификацию 16x Launcher.
2. Снять commit-pinned snapshots Millida и Modrinth, получить полный список зависимостей и лицензий.
3. Проверить все файлы, отвечающие за download/install/update/auth/archive extraction/process launch.
4. Подготовить QQPrisma security CI: CodeQL, dependency review, secret scanning, SBOM, license report.
5. Отдельно проверить PR #2 и провести CMake build/Qt tests на Windows runner.
6. После review выбрать один P0 модуль и реализовать его в отдельной feature branch.
7. Не сливать в `develop` до CI, ручного review и пользовательского одобрения.

---

## Источники

- https://github.com/mexicanohair2/QQprisma
- https://github.com/PrismLauncher/PrismLauncher
- https://github.com/millida/launcher
- https://github.com/millida/launcher/blob/main/LICENSE
- https://github.com/millida/launcher/blob/main/README.md
- https://github.com/millida/launcher/blob/main/src-tauri/src/secrets.rs
- https://github.com/millida/launcher/blob/main/src-tauri/src/navguard.rs
- https://github.com/millida/launcher/blob/main/src-tauri/src/packdrop.rs
- https://github.com/modrinth/code
- https://github.com/modrinth/code/blob/main/apps/app/COPYING.md
- https://github.com/BadlionClient
- https://github.com/BadlionClient/BadlionClientModAPI
- https://github.com/LunarClient
- https://dawn.gg/
- https://dawn.gg/thirdparty
- https://github.com/bastianleicht/badlion-src (неофициальный архив; не использовать для заимствования)
