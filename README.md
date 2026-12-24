# Информационная система службы доставки еды

Лабораторная работа №6 — Базы данных (PostgreSQL).

GUI-приложение на **C++ / Qt** и **Go / Fyne** для управления службой доставки еды:
клиенты, курьеры, блюда, заказы и состав заказов. База данных — **PostgreSQL**.

---

## Возможности

- **Вкладка 1 — Ввод и редактирование данных:**
  - добавление клиентов, курьеров, блюд;
  - создание заказов (клиент, курьер, дата с ограничением ±30 дней);
  - добавление позиций в заказ (с автоматическим суммированием количества);
  - обновление статуса заказа (`UPDATE`);
  - удаление блюда (`DELETE`).

- **Вкладка 2 — Запросы и просмотр таблиц:**
  - 11 аналитических запросов (`SELECT`, `JOIN`, `WHERE`, `HAVING`, `SUM`, `COUNT`, `AVG`, подзапрос);
  - параметризованный запрос №7 (цена через `bindValue` / `$1` — защита от SQL-инъекций).

- **Автоматическая инициализация БД:** при первом запуске создаётся база `food_delivery` и таблицы из `database.sql`.

- **Валидация ввода:** ФИО (2+ слова, только буквы, с большой буквы), дата заказа (сегодня..+30 дней).

- **Курьер «самовывоз»:** в запросе №4 через `COALESCE(cr.full_name, '— самовывоз —')`.

---

## Технологии

- **C++17**
- **Qt** (Widgets, Sql) — `QMainWindow`, `QTabWidget`, `QTableView`, `QSqlQueryModel`, `QSqlDatabase`
- **Go 1.21+** (`github.com/jackc/pgx/v5`, `fyne.io/fyne/v2`)
- **PostgreSQL** (драйвер `QPSQL` / `pgx`)
- **CMake** (сборка C++)
- **AUTOMOC** (генерация `moc_*.cpp` для `Q_OBJECT`)

---

## Структура проекта

```
delivery/
├── CMakeLists.txt          # сборка C++/Qt
├── main.cpp                # C++ точка входа
├── DatabaseManager.h       # C++ класс работы с БД
├── DatabaseManager.cpp
├── MainWindow.h            # C++ главное окно
├── MainWindow.cpp
├── database.sql            # DDL (общий для C++ и Go)
├── .gitignore
├── README.md
└── go/
    ├── main.go             # Go точка входа (Fyne)
    ├── db.go               # Go подключение + запросы
    ├── ui.go               # Go GUI (Fyne)
    ├── database.sql        # копия DDL (для Go)
    ├── go.mod
    └── go.sum
```
---

## Требования

- **PostgreSQL** (локально, порт `5432`), база `food_delivery` создаётся автоматически.
- **C++:** Qt 5/6 (`Widgets`, `Sql`), драйвер `QPSQL`, CMake ≥ 3.16, C++17.
  - Ubuntu: `sudo apt install libqt6sql6-psql` (или `libqt5sql5-psql`)
- **Go:** Go 1.21+, `pgx/v5`, `fyne/v2`.
  - Ubuntu (Fyne): `sudo apt install libwayland-dev xorg-dev libgl1-mesa-dev libxkbcommon-dev`

---

## Сборка и запуск — C++/Qt

```bash
cd ~/delivery
mkdir -p build && cd build
cmake ..
cmake --build .
./DeliverySystem
```

Сборка и запуск — Go/Fyne

```bash
cd ~/delivery/go
go mod tidy
go build -o delivery .
PGPASS=postgres ./delivery
```
Пароль передаётся через переменную окружения PGPASS (os.Getenv("PGPASS")).