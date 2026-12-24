#include "MainWindow.h"
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include <QTableView>
#include <QMessageBox>
#include <QHeaderView>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QRegularExpression>
#include <QDate>
#include <QStringList>

MainWindow::MainWindow(DatabaseManager& manager, QWidget* parent)
    : QMainWindow(parent), dbManager(manager) {
    tableModel = new QSqlQueryModel(this);
    SetupUi();
    setWindowTitle("Информационная система службы доставки еды");
    resize(1100, 720);
}

MainWindow::~MainWindow() {}

bool MainWindow::IsValidFullName(const QString& text, QString& errorMsg) {
    QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        errorMsg = "ФИО не может быть пустым.";
        return false;
    }

    static const QRegularExpression wordRe("^[А-ЯЁA-Z][а-яёa-z]+$");
    const QStringList words = trimmed.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (words.size() < 2) {
        errorMsg = "ФИО должно содержать минимум два слова (фамилия и имя).";
        return false;
    }

    for (const QString& w : words) {
        if (!wordRe.match(w).hasMatch()) {
            errorMsg = QString("Слово «%1» должно быть только из русских или латинских букв и начинаться с большой буквы.").arg(w);
            return false;
        }
    }
    return true;
}

bool MainWindow::IsValidPhone(const QString& text, QString& errorMsg) {
    QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        errorMsg = "Телефон не может быть пустым.";
        return false;
    }

    static const QRegularExpression allowedRe("^[0-9+\\-() ]+$");
    if (!allowedRe.match(trimmed).hasMatch()) {
        errorMsg = "Телефон может содержать только цифры, +, -, пробелы и скобки.";
        return false;
    }
    if (trimmed.length() > 20) {
        errorMsg = "Телефон не должен превышать 20 символов.";
        return false;
    }

    int digits = 0;
    for (const QChar& ch : trimmed) {
        if (ch.isDigit()) ++digits;
    }
    if (digits < 10) {
        errorMsg = "Телефон должен содержать минимум 10 цифр.";
        return false;
    }
    return true;
}

void MainWindow::SetupUi() {
    QTabWidget* tabs = new QTabWidget(this);
    tabs->addTab(CreateDataEntryTab(), "1. Ввод и редактирование данных");
    tabs->addTab(CreateQueriesTab(), "2. Запросы и просмотр таблиц");
    setCentralWidget(tabs);
}

QWidget* MainWindow::CreateDataEntryTab() {
    QWidget* tab = new QWidget();
    QHBoxLayout* mainLayout = new QHBoxLayout(tab);
    mainLayout->setSpacing(16);

    QVBoxLayout* leftCol = new QVBoxLayout();
    QVBoxLayout* rightCol = new QVBoxLayout();

    QGroupBox* custGroup = new QGroupBox("Добавить клиента (customers)");
    QFormLayout* custForm = new QFormLayout(custGroup);
    custNameEdit = new QLineEdit();
    custNameEdit->setPlaceholderText("Иванов Иван");
    custPhoneEdit = new QLineEdit();
    custPhoneEdit->setPlaceholderText("+7-900-000-00-00");
    custAddressEdit = new QLineEdit();
    QPushButton* btnAddCust = new QPushButton("Добавить клиента");
    custForm->addRow("ФИО:", custNameEdit);
    custForm->addRow("Телефон:", custPhoneEdit);
    custForm->addRow("Адрес:", custAddressEdit);
    custForm->addRow(btnAddCust);
    connect(btnAddCust, &QPushButton::clicked, this, &MainWindow::OnAddCustomer);

    QGroupBox* courGroup = new QGroupBox("Добавить курьера (couriers)");
    QFormLayout* courForm = new QFormLayout(courGroup);
    courNameEdit = new QLineEdit();
    courNameEdit->setPlaceholderText("Петров Пётр");
    courTransportCombo = new QComboBox();
    courTransportCombo->addItems({"велосипед", "автомобиль", "самокат", "пешком"});
    QPushButton* btnAddCour = new QPushButton("Добавить курьера");
    courForm->addRow("ФИО:", courNameEdit);
    courForm->addRow("Транспорт:", courTransportCombo);
    courForm->addRow(btnAddCour);
    connect(btnAddCour, &QPushButton::clicked, this, &MainWindow::OnAddCourier);

    QGroupBox* dishGroup = new QGroupBox("Добавить блюдо (dishes)");
    QFormLayout* dishForm = new QFormLayout(dishGroup);
    dishTitleEdit = new QLineEdit();
    dishCategoryEdit = new QLineEdit();
    dishPriceSpin = new QDoubleSpinBox();
    dishPriceSpin->setRange(0.01, 100000.0);
    dishPriceSpin->setDecimals(2);
    dishPriceSpin->setValue(100.0);
    QPushButton* btnAddDish = new QPushButton("Добавить блюдо");
    dishForm->addRow("Название:", dishTitleEdit);
    dishForm->addRow("Категория:", dishCategoryEdit);
    dishForm->addRow("Цена:", dishPriceSpin);
    dishForm->addRow(btnAddDish);
    connect(btnAddDish, &QPushButton::clicked, this, &MainWindow::OnAddDish);

    leftCol->addWidget(custGroup);
    leftCol->addWidget(courGroup);
    leftCol->addWidget(dishGroup);

    QGroupBox* orderGroup = new QGroupBox("Создать заказ (orders)");
    QFormLayout* orderForm = new QFormLayout(orderGroup);
    orderCustCombo = new QComboBox();
    orderCourCombo = new QComboBox();
    orderDateEdit = new QDateEdit(QDate::currentDate());
    orderDateEdit->setCalendarPopup(true);
    orderDateEdit->setDisplayFormat("yyyy-MM-dd");
    orderDateEdit->setMinimumDate(QDate::currentDate());
    orderDateEdit->setMaximumDate(QDate::currentDate().addDays(30));
    QPushButton* btnAddOrder = new QPushButton("Создать заказ");
    orderForm->addRow("Клиент:", orderCustCombo);
    orderForm->addRow("Курьер:", orderCourCombo);
    orderForm->addRow("Дата:", orderDateEdit);
    orderForm->addRow(btnAddOrder);
    connect(btnAddOrder, &QPushButton::clicked, this, &MainWindow::OnAddOrder);

    QGroupBox* itemGroup = new QGroupBox("Добавить блюдо в заказ (order_items)");
    QFormLayout* itemForm = new QFormLayout(itemGroup);
    itemOrderCombo = new QComboBox();
    itemDishCombo = new QComboBox();
    itemQtySpin = new QSpinBox();
    itemQtySpin->setRange(1, 1000);
    itemQtySpin->setValue(1);
    QPushButton* btnAddItem = new QPushButton("Добавить позицию");
    itemForm->addRow("Заказ:", itemOrderCombo);
    itemForm->addRow("Блюдо:", itemDishCombo);
    itemForm->addRow("Количество:", itemQtySpin);
    itemForm->addRow(btnAddItem);
    connect(btnAddItem, &QPushButton::clicked, this, &MainWindow::OnAddOrderItem);

    QGroupBox* editGroup = new QGroupBox("Изменение и удаление записей");
    QFormLayout* editForm = new QFormLayout(editGroup);
    updOrderCombo = new QComboBox();
    updStatusCombo = new QComboBox();
    updStatusCombo->addItems({"Готовится", "В пути", "Доставлен", "Отменён"});
    QPushButton* btnUpdOrder = new QPushButton("Обновить статус заказа (UPDATE)");
    delDishCombo = new QComboBox();
    QPushButton* btnDelDish = new QPushButton("Удалить блюдо (DELETE)");
    editForm->addRow("Заказ:", updOrderCombo);
    editForm->addRow("Новый статус:", updStatusCombo);
    editForm->addRow(btnUpdOrder);
    editForm->addRow("Блюдо для удаления:", delDishCombo);
    editForm->addRow(btnDelDish);
    connect(btnUpdOrder, &QPushButton::clicked, this, &MainWindow::OnUpdateOrderStatus);
    connect(btnDelDish, &QPushButton::clicked, this, &MainWindow::OnDeleteDish);

    rightCol->addWidget(orderGroup);
    rightCol->addWidget(itemGroup);
    rightCol->addWidget(editGroup);

    mainLayout->addLayout(leftCol);
    mainLayout->addLayout(rightCol);

    ReloadCustomerCombo();
    ReloadCourierCombo();
    ReloadDishCombos();
    ReloadOrderCombos();

    return tab;
}

QWidget* MainWindow::CreateQueriesTab() {
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setSpacing(12);

    QHBoxLayout* controlsLayout = new QHBoxLayout();
    querySelector = new QComboBox();
    querySelector->addItem("1. Все клиенты (SELECT)");
    querySelector->addItem("2. Все курьеры (SELECT)");
    querySelector->addItem("3. Меню блюд по возрастанию цены (ORDER BY)");
    querySelector->addItem("4. Все заказы с именами клиентов и курьеров (LEFT JOIN)");
    querySelector->addItem("5. Все клиенты и их заказы, включая без заказов (LEFT JOIN)");
    querySelector->addItem("6. Состав всех заказов с расчетом стоимости позиции (INNER JOIN)");
    querySelector->addItem("7. Блюда дороже указанной цены (WHERE, параметризованный)");
    querySelector->addItem("8. Общая сумма трат каждого клиента (SUM + GROUP BY)");
    querySelector->addItem("9. Популярные блюда, заказанные от 2 раз (GROUP BY + HAVING)");
    querySelector->addItem("10. Загруженность курьеров (COUNT + LEFT JOIN)");
    querySelector->addItem("11. Блюда дороже средней цены по меню (Подзапрос + AVG)");

    priceFilterEdit = new QLineEdit("400");
    priceFilterEdit->setMaximumWidth(100);
    priceFilterEdit->setPlaceholderText("Цена для №7");

    QPushButton* runBtn = new QPushButton("Выполнить запрос");
    connect(runBtn, &QPushButton::clicked, this, &MainWindow::OnRunSelectedQuery);

    controlsLayout->addWidget(new QLabel("Выберите запрос:"));
    controlsLayout->addWidget(querySelector, 1);
    controlsLayout->addWidget(new QLabel("Параметр цены (для №7):"));
    controlsLayout->addWidget(priceFilterEdit);
    controlsLayout->addWidget(runBtn);

    tableView = new QTableView();
    tableView->setModel(tableModel);
    tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableView->setWordWrap(true);
    tableView->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    layout->addLayout(controlsLayout);
    layout->addWidget(tableView);
    return tab;
}

void MainWindow::ReloadCustomerCombo() {
    orderCustCombo->clear();
    QSqlQuery q(dbManager.GetDatabase());
    q.exec("SELECT customer_id, full_name FROM customers ORDER BY full_name;");
    while (q.next()) {
        orderCustCombo->addItem(q.value(1).toString(), q.value(0).toInt());
    }
}

void MainWindow::ReloadCourierCombo() {
    orderCourCombo->clear();
    orderCourCombo->addItem("без курьера/самовывоз", QVariant());
    QSqlQuery q(dbManager.GetDatabase());
    q.exec("SELECT courier_id, full_name FROM couriers ORDER BY full_name;");
    while (q.next()) {
        orderCourCombo->addItem(q.value(1).toString(), q.value(0).toInt());
    }
}

void MainWindow::ReloadDishCombos() {
    itemDishCombo->clear();
    delDishCombo->clear();
    QSqlQuery q(dbManager.GetDatabase());
    q.exec("SELECT dish_id, title, price FROM dishes ORDER BY title;");
    while (q.next()) {
        QString label = QString("%1 (%2 ₽)")
                            .arg(q.value(1).toString())
                            .arg(q.value(2).toDouble(), 0, 'f', 2);
        int id = q.value(0).toInt();
        itemDishCombo->addItem(label, id);
        delDishCombo->addItem(label, id);
    }
}

void MainWindow::ReloadOrderCombos() {
    itemOrderCombo->clear();
    updOrderCombo->clear();
    QSqlQuery q(dbManager.GetDatabase());
    q.exec("SELECT o.order_id, c.full_name, o.status "
           "FROM orders o JOIN customers c ON c.customer_id = o.customer_id "
           "ORDER BY o.order_id;");
    while (q.next()) {
        int id = q.value(0).toInt();
        QString client = q.value(1).toString();
        QString status = q.value(2).toString();
        QString base = QString("№%1 — %2").arg(id).arg(client);
        itemOrderCombo->addItem(base, id);
        updOrderCombo->addItem(QString("%1 (%2)").arg(base).arg(status), id);
    }
}

void MainWindow::OnAddCustomer() {
    QString err;
    if (!IsValidFullName(custNameEdit->text(), err)) {
        QMessageBox::warning(this, "Ошибка ввода", err);
        return;
    }
    if (!IsValidPhone(custPhoneEdit->text(), err)) {
        QMessageBox::warning(this, "Ошибка ввода", err);
        return;
    }
    if (custAddressEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка ввода", "Заполните адрес.");
        return;
    }

    if (dbManager.AddCustomer(custNameEdit->text(), custPhoneEdit->text(),
                              custAddressEdit->text())) {
        QMessageBox::information(this, "Успех", "Клиент добавлен в базу данных!");
        custNameEdit->clear();
        custPhoneEdit->clear();
        custAddressEdit->clear();
        ReloadCustomerCombo();
    } else {
        QMessageBox::critical(this, "Ошибка", dbManager.GetLastError());
    }
}

void MainWindow::OnAddCourier() {
    QString err;
    if (!IsValidFullName(courNameEdit->text(), err)) {
        QMessageBox::warning(this, "Ошибка ввода", err);
        return;
    }
    if (dbManager.AddCourier(courNameEdit->text(), courTransportCombo->currentText())) {
        QMessageBox::information(this, "Успех", "Курьер добавлен в базу данных!");
        courNameEdit->clear();
        ReloadCourierCombo();
    } else {
        QMessageBox::critical(this, "Ошибка", dbManager.GetLastError());
    }
}

void MainWindow::OnAddDish() {
    if (dishTitleEdit->text().trimmed().isEmpty() || dishCategoryEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка ввода", "Заполните название и категорию блюда.");
        return;
    }
    double price = dishPriceSpin->value();
    if (dbManager.AddDish(dishTitleEdit->text(), dishCategoryEdit->text(), price)) {
        QMessageBox::information(this, "Успех", "Блюдо добавлено в меню!");
        dishTitleEdit->clear();
        dishCategoryEdit->clear();
        dishPriceSpin->setValue(100.0);
        ReloadDishCombos();
    } else {
        QMessageBox::critical(this, "Ошибка", dbManager.GetLastError());
    }
}

void MainWindow::OnAddOrder() {
    QDate d = orderDateEdit->date();
    QDate today = QDate::currentDate();
    if (d < today || d > today.addDays(30)) {
        QMessageBox::warning(this, "Ошибка ввода", "Предзаказ максимум на месяц.");
        return;
    }

    if (orderCustCombo->count() == 0) {
        QMessageBox::warning(this, "Ошибка", "Нет клиентов. Добавьте клиента.");
        return;
    }
    unsigned custId = orderCustCombo->currentData().toUInt();
    if (custId == 0) {
        QMessageBox::warning(this, "Ошибка", "Выберите клиента.");
        return;
    }
    QVariant courierParam = orderCourCombo->currentData();
    QString date = orderDateEdit->date().toString("yyyy-MM-dd");

    if (dbManager.AddOrder(custId, courierParam, date, "Готовится")) {
        QMessageBox::information(this, "Успех", "Заказ создан! (статус: Готовится)");
        ReloadOrderCombos();
    } else {
        QMessageBox::critical(this, "Ошибка", dbManager.GetLastError());
    }
}

void MainWindow::OnAddOrderItem() {
    if (itemOrderCombo->count() == 0) {
        QMessageBox::warning(this, "Ошибка", "Нет заказов. Создайте заказ.");
        return;
    }
    if (itemDishCombo->count() == 0) {
        QMessageBox::warning(this, "Ошибка", "Нет блюд. Добавьте блюдо.");
        return;
    }
    unsigned orderId = itemOrderCombo->currentData().toUInt();
    unsigned dishId = itemDishCombo->currentData().toUInt();
    unsigned qty = itemQtySpin->value();

    if (dbManager.AddOrderItem(orderId, dishId, qty)) {
        QMessageBox::information(this, "Успех", "Позиция добавлена / количество увеличено!");
        itemQtySpin->setValue(1);
    } else {
        QMessageBox::critical(this, "Ошибка", dbManager.GetLastError());
    }
}

void MainWindow::OnUpdateOrderStatus() {
    if (updOrderCombo->count() == 0) {
        QMessageBox::warning(this, "Ошибка", "Нет заказов.");
        return;
    }
    unsigned orderId = updOrderCombo->currentData().toUInt();
    QString newStatus = updStatusCombo->currentText();

    if (dbManager.UpdateOrderStatus(orderId, newStatus)) {
        QMessageBox::information(this, "Успех", "Статус заказа обновлен!");
        ReloadOrderCombos();
    } else {
        QMessageBox::critical(this, "Ошибка", dbManager.GetLastError());
    }
}

void MainWindow::OnDeleteDish() {
    if (delDishCombo->count() == 0) {
        QMessageBox::warning(this, "Ошибка", "Нет блюд.");
        return;
    }
    unsigned dishId = delDishCombo->currentData().toUInt();
    if (dbManager.DeleteDish(dishId)) {
        QMessageBox::information(this, "Успех", "Блюдо удалено!");
        ReloadDishCombos();
        ReloadOrderCombos();
    } else {
        QMessageBox::critical(this, "Ошибка", dbManager.GetLastError());
    }
}

void MainWindow::OnRunSelectedQuery() {
    int index = querySelector->currentIndex();

    if (index == 6) {
        bool ok = false;
        double minPrice = priceFilterEdit->text().toDouble(&ok);
        if (!ok || minPrice < 0) {
            QMessageBox::warning(this, "Ошибка ввода", "Введите корректную неотрицательную цену.");
            return;
        }
        if (!dbManager.FillDishesAbovePrice(tableModel, minPrice)) {
            QMessageBox::critical(this, "Ошибка запроса", tableModel->lastError().text());
        }
        return;
    }

    QString sql;
    switch (index) {
    case 0:
        sql = R"(SELECT customer_id AS "№ клиента", full_name AS "ФИО",
                        phone AS "Телефон", address AS "Адрес"
                 FROM customers ORDER BY customer_id;)";
        break;
    case 1:
        sql = R"(SELECT courier_id AS "№ курьера", full_name AS "ФИО",
                        transport AS "Транспорт"
                 FROM couriers ORDER BY courier_id;)";
        break;
    case 2:
        sql = R"(SELECT dish_id AS "№ блюда", title AS "Название",
                        category AS "Категория", price AS "Цена"
                 FROM dishes ORDER BY price ASC;)";
        break;
    case 3:
        sql = R"(SELECT o.order_id AS "№ заказа", c.full_name AS "Клиент",
                        COALESCE(cr.full_name, 'самовывоз') AS "Курьер", o.order_date AS "Дата",
                        o.status AS "Статус"
                 FROM orders o
                 INNER JOIN customers c ON o.customer_id = c.customer_id
                 LEFT JOIN couriers cr ON o.courier_id = cr.courier_id;)";
        break;
    case 4:
        sql = R"(SELECT c.full_name AS "Клиент", c.phone AS "Телефон",
                        o.order_id AS "№ заказа", o.status AS "Статус"
                 FROM customers c
                 LEFT JOIN orders o ON c.customer_id = o.customer_id;)";
        break;
    case 5:
        sql = R"(SELECT oi.item_id AS "№ позиции", o.order_id AS "№ заказа",
                        d.title AS "Блюдо", d.price AS "Цена",
                        oi.quantity AS "Кол-во",
                        (d.price * oi.quantity) AS "Сумма"
                 FROM order_items oi
                 INNER JOIN orders o ON oi.order_id = o.order_id
                 INNER JOIN dishes d ON oi.dish_id  = d.dish_id;)";
        break;
    case 7:
        sql = R"(SELECT c.full_name AS "Клиент",
                        SUM(d.price * oi.quantity) AS "Общая сумма"
                 FROM customers c
                 JOIN orders o ON c.customer_id = o.customer_id
                 JOIN order_items oi ON o.order_id = oi.order_id
                 JOIN dishes d ON oi.dish_id = d.dish_id
                 GROUP BY c.full_name;)";
        break;
    case 8:
        sql = R"(SELECT d.title AS "Блюдо", SUM(oi.quantity) AS "Всего заказано"
                 FROM dishes d
                 JOIN order_items oi ON d.dish_id = oi.dish_id
                 GROUP BY d.title
                 HAVING SUM(oi.quantity) >= 2;)";
        break;
    case 9:
        sql = R"(SELECT cr.full_name AS "Курьер", cr.transport AS "Транспорт",
                        COUNT(o.order_id) AS "Кол-во заказов"
                 FROM couriers cr
                 LEFT JOIN orders o ON cr.courier_id = o.courier_id
                 GROUP BY cr.full_name, cr.transport;)";
        break;
    case 10:
        sql = R"(SELECT title AS "Блюдо", price AS "Цена"
                 FROM dishes
                 WHERE price > (SELECT AVG(price) FROM dishes);)";
        break;
    default:
        return;
    }

    if (!dbManager.FillQueryModel(tableModel, sql)) {
        QMessageBox::critical(this, "Ошибка запроса",
                              tableModel->lastError().text());
    }
}