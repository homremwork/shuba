# Shuba

[![Download latest APK](https://img.shields.io/badge/Download-latest%20APK-3DDC84?logo=android&logoColor=white)](https://github.com/homremwork/shuba/releases/latest/download/Shuba-arm64-v8a.apk)

[English version below](#english)

## Русский

Shuba — локальное Android-приложение для учёта личных вещей, которые хранятся, ищутся или продаются на вторичном рынке. Оно хранит предметы, места хранения, фотографии, заметки, метки, статус продажи, сведения об объявлении и базовые данные о покупке или продаже на одном устройстве. Это целевой каталог, а не складская платформа, облачный сервис, клиент маркетплейса или бухгалтерская система.

### Граница продукта

- Канонические данные каталога и внутренние фотографии находятся в приватном хранилище приложения на одном Android-устройстве.
- Предметы могут быть назначены вложенным хранилищам; оба вида записей поддерживают метки, заметки, фотографии и архивацию.
- Фотографии выбираются системным средством, внутри хранятся как JPEG XL, а пользователю экспортируются как JPEG.
- Поддерживаются ручные незашифрованные ZIP-резервные копии и импорт: каталог переносится во временную область, проверяется, явно подтверждается и защищается откатом.
- В первую версию не входят облачная синхронизация, автоматизация маркетплейсов, классификация изображений, SQL, расширенный учёт финансов, широкие разрешения на медиатеку, прямая съёмка камерой и полноценный настольный продукт.

Если текст документации расходится с исполняемым контрактом или исходным кодом, приоритет у контракта и кода. Семантика продукта находится в [`Source/Domain`](Source/Domain), сценарии каталога — в [`Source/Catalog`](Source/Catalog), хранение данных — в [`Source/Persistence`](Source/Persistence), платформенные границы — в [`Source/Platform`](Source/Platform), а JUCE-интерфейс — в [`Source/UI`](Source/UI).

### Первые шаги

При создании пустого каталога Shuba покажет основные действия. Нажмите **?** вверху экрана, чтобы увидеть подсказки для текущей задачи. В разделе **Ещё → Все инструкции** доступны пошаговые примеры для работы с предметами, хранилищами, поиском, фотографиями, продажами, архивом и резервными копиями.

Если при сохранении поле подсветилось как ошибочное, нажмите **?**. Подсказка объяснит, что исправить. Так же можно уточнить, что произойдёт при очистке меток, удалении фото, отказе от черновика или сохранении с предупреждением.

Введите запрос, например **как удалить фото**, и выберите нужный шаг. Во время показа нажмите на номер шага, чтобы увидеть всю инструкцию и перейти к другому действию. Если вы закрыли инструкцию, откройте **Все инструкции → Продолжить просмотр**. Shuba помнит ваш шаг до завершения показа или закрытия приложения.

Нажмите **Показать**, чтобы закрыть инструкцию и ненадолго выделить нужную кнопку или поле. Это не нажмёт кнопку и не изменит данные. Чтобы вернуться к прежнему месту на экране, закройте инструкцию через **×** или системную кнопку «Назад». На экранах с пометкой **Пример** показаны учебные данные, поэтому кнопки **Показать** там нет.

В отладочной сборке с демокаталогом запустите показ через **?**.

### Валюта и качество JPEG

Откройте **Ещё → Настройки каталога**, укажите валюту и нажмите **Сохранить**. Если в карточке предмета введена сумма, а поле валюты пустое, рядом появится кнопка **+ BYN** или выбранное вами обозначение. Нажмите её, чтобы заполнить поле, или введите другую валюту вручную. Сохранённые цены останутся прежними.

Качество от 1 до 100 влияет только на новые копии JPEG. Для небольшого файла попробуйте 70, для более чёткого изображения выберите 90. Оригиналы в каталоге не изменятся. Настройки сохраняются в резервной копии. Чтобы вернуться к BYN и 90%, нажмите **Вернуть исходные значения**, затем **Сохранить**.

### Фильтры поиска

В разделах **Каталог** и **Хранилища** нажмите на фильтр с крестиком, чтобы убрать его. Запрос и сортировка сохранятся. Кнопки категорий и типов хранилищ снимают выбор со всей группы. Чтобы изменить отдельные значения, откройте **Фильтры**.

В **Хранилищах** можно выбрать типы, родительское хранилище, состояние фотографий и показ архива. **Верхний уровень** показывает хранилища без родителя. Число вверху обновляется по мере выбора. Нажмите **Применить** или вернитесь назад, чтобы оставить прежние настройки.

**Очистить фильтры** сохраняет поисковый запрос и сортировку. Если совпадений нет, кнопка **Сбросить поиск и фильтры** очищает и запрос, и фильтры.

### Ход работы и отмена

При добавлении нескольких фото надпись **3 / 5** означает, что Shuba обрабатывает третье фото. Процент показывает ход текущего шага. На следующем шаге отсчёт может начаться заново. Для остановки нажмите **Отмена**, когда она доступна, и дождитесь результата. Уже сохранённые фотографии останутся в каталоге. При восстановлении каталога держите приложение открытым до завершения замены.

### Проверка записей

Откройте **Ещё → Копии и восстановление → Посмотреть проблемы**. Нажмите на название предмета или хранилища. Если отсутствует файл, в альбоме откроется соответствующая фотография. Если потеряна связь с хранилищем, её можно изменить в карточке. Нажмите **Назад**, чтобы вернуться к отчёту. Для непрочитанных записей откройте технические сведения. Сохраните отдельный ZIP перед восстановлением.

### Как вернуться к прежнему каталогу

Откройте **Ещё → Копии и восстановление → Найти прежние каталоги**. Выберите копию и сравните количество предметов, хранилищ и фотографий. Кнопка «Назад» вернёт вас к списку без замены каталога. При наличии предупреждений их нужно принять отдельно.

Если в копии нет ни одной доступной записи, Shuba отдельно предупредит, что после замены каталог будет пуст. Нажатие «Я понимаю риски» только открывает кнопку замены. До самой замены можно вернуться назад.

Если в копии нет списка предметов, хранилищ или фотографий, после восстановления этот список будет пустым. Если файл настроек отсутствует или повреждён, Shuba предложит применить настройки по умолчанию. Проверьте предупреждения до замены каталога.

Восстановление заменяет весь каталог. Чтобы сохранить текущие изменения, сначала сделайте отдельный ZIP-архив. Обычно Shuba хранит на устройстве одну предыдущую копию. При следующем восстановлении она может быть заменена, а при удалении приложения или очистке данных локальные копии пропадут.

### Карта документации

| Документ | Когда читать |
| --- | --- |
| [`docs/architecture.md`](docs/architecture.md) | Нужны границы системы, неизменяемые правила, модель данных/восстановления и правила владения. |
| [`docs/development.md`](docs/development.md) | Нужны правила локальной разработки, владения генерируемыми файлами, проверки хоста и сопровождение локализации. |
| [`docs/release.md`](docs/release.md) | Нужны граница подписи, процедура получения проверенного артефакта, доказательства приёмки и стоп-условия выпуска. |
| [`docs/ci.md`](docs/ci.md) | Нужны обязательные GitHub-проверки, границы кэшей и защищённые сценарии подписанной репетиции, кандидата и продвижения выпуска. |
| [`docs/roadmap.md`](docs/roadmap.md) | Нужны текущий контекст следующей задачи, сознательные ограничения и правила определения малого последующего блока. |

### Карта источников истины

| Источник | Чем владеет |
| --- | --- |
| [`Shuba.jucer`](Shuba.jucer:3) | Метаданные JUCE-проекта и авторитетный набор Android-исходников/ресурсов. |
| [`CMakeLists.txt`](CMakeLists.txt:1) и [`CMakePresets.json`](CMakePresets.json:1) | Linux host targets, тесты, контракт локализации, статический анализ и CI-пресеты. |
| [`release/release.properties`](release/release.properties:1) | Несекретные идентификаторы приложения, требования к Android/инструментам, имя артефакта, отпечаток сертификата и запретный список разрешений. |
| [`Source`](Source) | Поведение программы и публичные внутренние контракты. |
| [`tests`](tests) | Регрессионные доказательства поведения; номера в именах тестов сохранены как стабильные имена файлов. |
| [`Localization`](Localization) | Шаблон для переводчиков и production-каталог русского языка. |
| [`tools`](tools) и [`.github/workflows`](.github/workflows) | Исполняемые процедуры выпуска и размещённого CI. |

### Неизменяемые правила сопровождения

1. Логику продукта и предметной области нужно писать на C++23. Интеграция Android/JUCE должна оставаться небольшой, стабильной и изолированной интерфейсами.
2. Генерируемые [`Builds/Android`](Builds/Android) и [`JuceLibraryCode`](JuceLibraryCode) считаются одноразовым выводом. Изменяйте [`Shuba.jucer`](Shuba.jucer:3), исходный код или отслеживаемые инструменты выпуска, затем регенерируйте; не вносите ручные изменения в Android-файлы как в источник истины.
3. Нельзя добавлять зависимость сборки, тестов, запуска, упаковки или выпуска от временных плановых материалов. Они не являются источником истины проекта.
4. Надёжное восстановление и безопасность выпуска важнее оптимизаций производительности. Изменение, ослабляющее staging, атомарную замену, сериализацию операций, работу с секретами или проверку, требует явного архитектурного решения.
5. Новая задача должна быть узкой: один владеющий подсистемой блок, сохраняемый инвариант, целевые тесты и конкретное доказательство приёмки. Текущая граница работ описана в [`docs/roadmap.md`](docs/roadmap.md).

Перед изменением постоянных данных, медиа, восстановления, локализации или платформенного кода прочитайте [`docs/architecture.md`](docs/architecture.md).

---

## English

Shuba is a local-first Android catalog for people who store, find, and sell personal resale items. It keeps items, storage locations, photos, notes, tags, sale state, listing details, and basic acquisition or sale figures on one device. It is a focused catalog, not an inventory platform, cloud service, marketplace client, or accounting system.

### Product boundary

- Canonical catalog data and internal photo media are app-private and local to one Android device.
- Items can be assigned to nested storages; both records support tags, notes, photos, and archive state.
- Photos are selected through the system path, stored internally as JPEG XL, and exported for users as JPEG.
- Manual, unencrypted ZIP backup/import is supported; catalog import is staged, validated, confirmed, and rollback-protected.
- First-version scope excludes cloud sync, marketplace automation, image classification, SQL, advanced accounting, broad media-library permission, direct camera capture, and a general desktop product.

The executable contract and the code take precedence over prose when they differ. Product semantics live in [`Source/Domain`](Source/Domain), catalog use cases in [`Source/Catalog`](Source/Catalog), persistence in [`Source/Persistence`](Source/Persistence), platform boundaries in [`Source/Platform`](Source/Platform), and the JUCE UI in [`Source/UI`](Source/UI).

### Getting started

Shuba offers a walkthrough when it creates a new, empty catalog. Tap **?** at the top of a screen for help with the current task. Open **More → All guides** to explore items, storages, search, photos, sales, archiving, backups and recovery.

If Save highlights an error, tap **?** to see how to correct that field. You can also open Help while deciding whether to clear tags, remove photos, discard a draft or continue past a warning. Closing Help leaves that decision to you.

Search for a task such as **delete a photo** and select a step. During a walkthrough, tap the step number to see the whole sequence and jump to another action. If you close a guide, open **All guides → Continue reading** to pick up where you left off. Shuba remembers your place until you finish a walkthrough or close the app.

Tap **Show me** to close the guide and briefly highlight the button or field on your screen. You decide whether to use it. Close with **×** or Android Back to return to your original scroll position. Screens marked **Example** use sample data and have no **Show me** button.

In a debug build with the demo catalog, start the walkthrough with **?**.

### Currency and JPEG quality

Open **More → Catalog settings**, enter a currency label and tap **Save settings**. When you enter an amount on an item and leave its currency blank, tap **+ BYN** (or your chosen label) to fill it in. You can also type a different currency. Saved prices stay the same.

Quality from 1 to 100 applies only to new JPEG exports. Try 70 for smaller files or 90 for more detail. The photos in your catalog stay unchanged. A backup includes the settings. To return to BYN and 90% quality, tap **Use defaults** and then **Save settings**.

### Filtering search results

In **Catalog** or **Storages**, tap an applied filter marked **×** to remove it. Your search and sort order stay in place. The category and storage type buttons each clear their whole group. Open **Filters** to change individual selections within a group.

In **Storages**, tap **Filters** to choose one or more types, a direct parent, a photo condition or archived records. **Top level** shows locations with no parent. The count at the top previews your results as you choose. Tap **Apply** to update the list or use Back to discard your changes.

**Clear filters** keeps your search text and sorting. If you have no matches, **Reset search and filters** clears both the search and filters. **View all** above the storage cards in Catalog carries your search, photo filter, archive choice and sorting to Storages.

### Following a task

When adding several photos, **3 / 5** means Shuba is working on the third photo. A percentage shows how far the current step has progressed and can start over when the next step begins. Tap **Cancel** when available and wait for the result. Photos already saved in the catalog stay there. Keep Shuba open while it installs a restored catalog.

### Checking affected records

Open **More → Backup and recovery → View issues**. Tap an item or storage name to open its details. A missing file opens the album at that photo. For a broken location, edit the record and choose a new storage or clear the link. **Back** returns to the report. Check technical details for unreadable entries and save a separate ZIP before restoring anything.

### Going back to an earlier catalog

Open **More → Backup and recovery → Find earlier catalogs**. Choose a copy to compare item, storage and photo counts. Back returns to the list without changing your catalog. If Shuba finds problems, you must acknowledge the warning separately before confirming replacement.

Shuba warns before an empty copy can replace a catalog that may contain records. **I understand the risks** only reveals the Replace button. You can still go back.

If a backup is missing the item, storage or photo list, that list will be empty after the restore. If settings are missing or unreadable, Shuba offers to use the defaults. Check these warnings before replacing your catalog.

Restoring replaces the entire catalog. Save a separate ZIP first to keep your current changes. Shuba normally keeps one previous catalog on this device. A later restore can replace that copy, and clearing app data or uninstalling Shuba removes local copies.

### Documentation map

| Read this | When you need |
| --- | --- |
| [`docs/architecture.md`](docs/architecture.md) | System boundaries, durable invariants, data/recovery model, and ownership rules. |
| [`docs/development.md`](docs/development.md) | Local development rules, generated-file ownership, host validation, and localization maintenance. |
| [`docs/release.md`](docs/release.md) | Signing boundary, verified-artifact procedure, acceptance evidence, and release stop conditions. |
| [`docs/ci.md`](docs/ci.md) | Required GitHub checks, cache boundaries, and the protected signed rehearsal, candidate, and promotion workflows. |
| [`docs/roadmap.md`](docs/roadmap.md) | Current next-task context, deliberate limitations, and how to define a small follow-up block. |

### Repository authority map

| Authority | Owns |
| --- | --- |
| [`Shuba.jucer`](Shuba.jucer:3) | JUCE project metadata and the authoritative Android source/resource inventory. |
| [`CMakeLists.txt`](CMakeLists.txt:1) and [`CMakePresets.json`](CMakePresets.json:1) | Linux host targets, tests, localization contract, static analysis, and CI presets. |
| [`release/release.properties`](release/release.properties:1) | Non-secret application identity, Android/toolchain requirements, artifact name, signer fingerprint, and permission denylist. |
| [`Source`](Source) | Runtime behavior and public internal contracts. |
| [`tests`](tests) | Regression evidence for owned behavior; the test names follow the original implementation block numbers only as stable filenames. |
| [`Localization`](Localization) | Tracked translator template and Russian production catalog. |
| [`tools`](tools) and [`.github/workflows`](.github/workflows) | Executable release and hosted-CI procedures. |

### Non-negotiable maintenance rules

1. Keep product and business logic in C++23. Android/JUCE integration must remain small, stable, and isolated behind interfaces.
2. Treat generated [`Builds/Android`](Builds/Android) and [`JuceLibraryCode`](JuceLibraryCode) output as disposable. Change [`Shuba.jucer`](Shuba.jucer:3), source, or tracked release tooling, then regenerate; never patch generated Android build files as the source of truth.
3. Do not add a build, test, runtime, packaging, or release dependency on temporary planning material. The directory is historical working material and is not a project authority.
4. Preserve recovery and release safety over performance shortcuts. A change that weakens staging, atomic replacement, operation serialization, secret handling, or verification requires an explicit architecture decision.
5. Keep a new task narrow: name one owning subsystem, the invariant to preserve, targeted tests, and concrete acceptance evidence. See [`docs/roadmap.md`](docs/roadmap.md) for the current work boundary.

See [`docs/architecture.md`](docs/architecture.md) for the system model before changing persistent data, media, recovery, localization, or platform code.
