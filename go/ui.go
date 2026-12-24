package main

import (
	"context"
	"fmt"
	"strconv"
	"strings"

	"fyne.io/fyne/v2"
	"fyne.io/fyne/v2/container"
	"fyne.io/fyne/v2/dialog"
	"fyne.io/fyne/v2/widget"
)

type MainWindow struct {
	db *DB
	ctx context.Context
	app fyne.App
	win fyne.Window

	// формы
	custName, custPhone, custAddr *widget.Entry
	courName *widget.Entry
	courTrans *widget.Select
	dishTitle, dishCat, dishPrice *widget.Entry
	orderCust, orderCour *widget.Select
	orderDate *widget.Entry
	itemOrder, itemDish *widget.Select
	itemQty *widget.Entry
	updOrder, updStatus *widget.Select
	delDish *widget.Select

	// запросы
	qSelect *widget.Select
	priceEdit *widget.Entry
	table *widget.Table
	cols []string
	data [][]string

	custItems, courItems, dishItems, orderItems []ComboItem
}

type ComboItem struct {
	Label string
	ID    int
}

func NewMainWindow(db *DB, ctx context.Context, a fyne.App) *MainWindow {
	w := &MainWindow{db: db, ctx: ctx, app: a}
	w.win = a.NewWindow("Служба доставки еды (Go + Fyne)")
	w.build()
	w.reload()
	return w
}

func (w *MainWindow) build() {
	w.custName = widget.NewEntry()
	w.custPhone = widget.NewEntry()
	w.custAddr = widget.NewEntry()

	w.courName = widget.NewEntry()
	w.courTrans = widget.NewSelect(
		[]string{"велосипед", "автомобиль", "самокат", "пешком"}, nil)

	w.dishTitle = widget.NewEntry()
	w.dishCat = widget.NewEntry()
	w.dishPrice = widget.NewEntry()
	w.dishPrice.SetText("100.00")

	w.orderCust = widget.NewSelect(nil, nil)
	w.orderCour = widget.NewSelect(nil, nil)
	w.orderDate = widget.NewEntry()
	w.orderDate.SetText("2026-12-23")

	w.itemOrder = widget.NewSelect(nil, nil)
	w.itemDish = widget.NewSelect(nil, nil)
	w.itemQty = widget.NewEntry()
	w.itemQty.SetText("1")

	w.updOrder = widget.NewSelect(nil, nil)
	w.updStatus = widget.NewSelect(
		[]string{"Готовится", "В пути", "Доставлен", "Отменён"}, nil)

	w.delDish = widget.NewSelect(nil, nil)

	// Левая колонка
	left := container.NewVBox(
		widget.NewLabel("Добавить клиента"),
		widget.NewForm(
			widget.NewFormItem("ФИО:", w.custName),
			widget.NewFormItem("Телефон:", w.custPhone),
			widget.NewFormItem("Адрес:", w.custAddr)),
		widget.NewButton("Добавить клиента", w.onAddCustomer),

		widget.NewLabel("Добавить курьера"),
		widget.NewForm(
			widget.NewFormItem("ФИО:", w.courName),
			widget.NewFormItem("Транспорт:", w.courTrans)),
		widget.NewButton("Добавить курьера", w.onAddCourier),

		widget.NewLabel("Добавить блюдо"),
		widget.NewForm(
			widget.NewFormItem("Название:", w.dishTitle),
			widget.NewFormItem("Категория:", w.dishCat),
			widget.NewFormItem("Цена:", w.dishPrice)),
		widget.NewButton("Добавить блюдо", w.onAddDish),
	)

	// Правая колонка
	right := container.NewVBox(
		widget.NewLabel("Создать заказ"),
		widget.NewForm(
			widget.NewFormItem("Клиент:", w.orderCust),
			widget.NewFormItem("Курьер:", w.orderCour),
			widget.NewFormItem("Дата:", w.orderDate)),
		widget.NewButton("Создать заказ", w.onAddOrder),

		widget.NewLabel("Добавить позицию"),
		widget.NewForm(
			widget.NewFormItem("Заказ:", w.itemOrder),
			widget.NewFormItem("Блюдо:", w.itemDish),
			widget.NewFormItem("Кол-во:", w.itemQty)),
		widget.NewButton("Добавить позицию", w.onAddItem),

		widget.NewLabel("Обновление / удаление"),
		widget.NewForm(
			widget.NewFormItem("Заказ:", w.updOrder),
			widget.NewFormItem("Статус:", w.updStatus)),
		widget.NewButton("Обновить статус", w.onUpdateStatus),

		widget.NewForm(
			widget.NewFormItem("Блюдо:", w.delDish)),
		widget.NewButton("Удалить блюдо", w.onDeleteDish),
	)

	tab1 := container.NewHSplit(left, right)

	// Вкладка 2
	w.qSelect = widget.NewSelect([]string{
		"1. Все клиенты",
		"2. Все курьеры",
		"3. Меню по цене",
		"4. Заказы (JOIN)",
		"5. Клиенты и заказы (LEFT JOIN)",
		"6. Состав заказов (INNER JOIN)",
		"7. Блюда дороже цены",
		"8. Сумма трат (SUM)",
		"9. Популярные блюда (HAVING)",
		"10. Загруженность курьеров (COUNT)",
		"11. Дороже средней (AVG)",
	}, nil)
	w.priceEdit = widget.NewEntry()
	w.priceEdit.SetText("400")

	controls := container.NewHBox(
		widget.NewLabel("Запрос:"), w.qSelect,
		widget.NewLabel("Цена (№7):"), w.priceEdit,
		widget.NewButton("Выполнить", w.onRunQuery))

	w.table = widget.NewTable(
		func() (int, int) { return len(w.data) + 1, len(w.cols) },
		func() fyne.CanvasObject { return widget.NewLabel("") },
		func(id widget.TableCellID, o fyne.CanvasObject) {
			lbl := o.(*widget.Label)
			if id.Row == 0 {
				if id.Col < len(w.cols) {
					lbl.SetText(w.cols[id.Col])
				}
				return
			}
			if id.Row-1 < len(w.data) && id.Col < len(w.data[id.Row-1]) {
				lbl.SetText(w.data[id.Row-1][id.Col])
			}
		})

	tab2 := container.NewBorder(controls, nil, nil, nil, w.table)

	tabs := container.NewAppTabs(
		container.NewTabItem("1. Ввод и редактирование", tab1),
		container.NewTabItem("2. Запросы и просмотр", tab2))
	w.win.SetContent(tabs)
}

// Загрузка списков

func (w *MainWindow) reload() {
	w.custItems, _ = w.loadList(
		`SELECT customer_id, full_name FROM customers ORDER BY full_name`)
	w.courItems, _ = w.loadList(
		`SELECT courier_id, full_name FROM couriers ORDER BY full_name`)
	w.dishItems, _ = w.loadDishList()
	w.orderItems, _ = w.loadOrderList()

	w.orderCust.Options = labels(w.custItems)
	w.orderCour.Options = append(
		[]string{"— без курьера / самовывоз —"}, labels(w.courItems)...)
	w.itemDish.Options = labels(w.dishItems)
	w.delDish.Options = labels(w.dishItems)
	w.itemOrder.Options = labels(w.orderItems)
	w.updOrder.Options = labels(w.orderItems)
}

func (w *MainWindow) loadList(sql string) ([]ComboItem, error) {
	cols, data, err := w.db.Query(w.ctx, sql)
	_ = cols
	if err != nil {
		return nil, err
	}
	var items []ComboItem
	for _, r := range data {
		id, _ := strconv.Atoi(r[0])
		items = append(items, ComboItem{Label: r[1], ID: id})
	}
	return items, nil
}

func (w *MainWindow) loadDishList() ([]ComboItem, error) {
	_, data, err := w.db.Query(w.ctx,
		`SELECT dish_id, title, price FROM dishes ORDER BY title`)
	if err != nil {
		return nil, err
	}
	var items []ComboItem
	for _, r := range data {
		id, _ := strconv.Atoi(r[0])
		items = append(items, ComboItem{
			Label: fmt.Sprintf("%s (%s ₽)", r[1], r[2]),
			ID:    id})
	}
	return items, nil
}

func (w *MainWindow) loadOrderList() ([]ComboItem, error) {
	_, data, err := w.db.Query(w.ctx, `
		SELECT o.order_id, c.full_name, o.status
		FROM orders o JOIN customers c ON c.customer_id=o.customer_id
		ORDER BY o.order_id`)
	if err != nil {
		return nil, err
	}
	var items []ComboItem
	for _, r := range data {
		id, _ := strconv.Atoi(r[0])
		items = append(items, ComboItem{
			Label: fmt.Sprintf("№%s — %s (%s)", r[0], r[1], r[2]),
			ID:    id})
	}
	return items, nil
}

func labels(items []ComboItem) []string {
	out := make([]string, len(items))
	for i, it := range items {
		out[i] = it.Label
	}
	return out
}

func (w *MainWindow) findID(sel string, items []ComboItem) int {
	for _, it := range items {
		if it.Label == sel {
			return it.ID
		}
	}
	return -1
}

// Обработчики
func (w *MainWindow) onAddCustomer() {
	if ok, msg := isValidFullName(w.custName.Text); !ok {
		dialog.ShowInformation("Ошибка", msg, w.win)
		return
	}
	err := w.db.Exec(w.ctx,
		`INSERT INTO customers(full_name,phone,address) VALUES($1,$2,$3)`,
		w.custName.Text, w.custPhone.Text, w.custAddr.Text)
	if err != nil {
		dialog.ShowError(err, w.win)
		return
	}
	w.custName.SetText("")
	w.custPhone.SetText("")
	w.custAddr.SetText("")
	w.reload()
}

func (w *MainWindow) onAddCourier() {
	if ok, msg := isValidFullName(w.courName.Text); !ok {
		dialog.ShowInformation("Ошибка", msg, w.win)
		return
	}
	err := w.db.Exec(w.ctx,
		`INSERT INTO couriers(full_name,transport) VALUES($1,$2)`,
		w.courName.Text, w.courTrans.Selected)
	if err != nil {
		dialog.ShowError(err, w.win)
		return
	}
	w.courName.SetText("")
	w.reload()
}

func (w *MainWindow) onAddDish() {
	price, err := strconv.ParseFloat(
		strings.ReplaceAll(w.dishPrice.Text, ",", "."), 64)
	if err != nil || price <= 0 {
		dialog.ShowInformation("Ошибка", "Некорректная цена.", w.win)
		return
	}
	if err := w.db.Exec(w.ctx,
		`INSERT INTO dishes(title,category,price) VALUES($1,$2,$3)`,
		w.dishTitle.Text, w.dishCat.Text, price); err != nil {
		dialog.ShowError(err, w.win)
		return
	}
	w.dishTitle.SetText("")
	w.dishCat.SetText("")
	w.reload()
}

func (w *MainWindow) onAddOrder() {
	custID := w.findID(w.orderCust.Selected, w.custItems)
	if custID < 0 {
		dialog.ShowInformation("Ошибка", "Выберите клиента.", w.win)
		return
	}
	var courierID any
	if idx := indexOf(w.courItems, w.orderCour.Selected); idx >= 0 {
		courierID = w.courItems[idx].ID
	}
	err := w.db.Exec(w.ctx,
		`INSERT INTO orders(customer_id,courier_id,order_date,status)
		 VALUES($1,$2,$3,'Готовится')`,
		custID, courierID, w.orderDate.Text)
	if err != nil {
		dialog.ShowError(err, w.win)
		return
	}
	w.reload()
}

func (w *MainWindow) onAddItem() {
	orderID := w.findID(w.itemOrder.Selected, w.orderItems)
	dishID := w.findID(w.itemDish.Selected, w.dishItems)
	qty, _ := strconv.Atoi(w.itemQty.Text)
	if orderID < 0 || dishID < 0 || qty <= 0 {
		dialog.ShowInformation("Ошибка", "Проверьте поля.", w.win)
		return
	}
	err := w.db.Exec(w.ctx, `
		INSERT INTO order_items(order_id,dish_id,quantity)
		VALUES($1,$2,$3)
		ON CONFLICT (order_id,dish_id)
		DO UPDATE SET quantity = order_items.quantity + EXCLUDED.quantity`,
		orderID, dishID, qty)
	if err != nil {
		dialog.ShowError(err, w.win)
		return
	}
	w.itemQty.SetText("1")
}

func (w *MainWindow) onUpdateStatus() {
	orderID := w.findID(w.updOrder.Selected, w.orderItems)
	if orderID < 0 {
		dialog.ShowInformation("Ошибка", "Выберите заказ.", w.win)
		return
	}
	err := w.db.Exec(w.ctx,
		`UPDATE orders SET status=$1 WHERE order_id=$2`,
		w.updStatus.Selected, orderID)
	if err != nil {
		dialog.ShowError(err, w.win)
		return
	}
	w.reload()
}

func (w *MainWindow) onDeleteDish() {
	dishID := w.findID(w.delDish.Selected, w.dishItems)
	if dishID < 0 {
		dialog.ShowInformation("Ошибка", "Выберите блюдо.", w.win)
		return
	}
	if err := w.db.Exec(w.ctx,
		`DELETE FROM dishes WHERE dish_id=$1`, dishID); err != nil {
		dialog.ShowError(err, w.win)
		return
	}
	w.reload()
}

func (w *MainWindow) onRunQuery() {
	idx := w.qSelect.SelectedIndex()
	var cols []string
	var data [][]string
	var err error

	if idx == 6 {
		p, perr := strconv.ParseFloat(
			strings.ReplaceAll(w.priceEdit.Text, ",", "."), 64)
		if perr != nil || p < 0 {
			dialog.ShowInformation("Ошибка", "Некорректная цена.", w.win)
			return
		}
		cols, data, err = w.db.Query(w.ctx,
			`SELECT title AS "Название", category AS "Категория",
			 price AS "Цена" FROM dishes WHERE price >= $1`, p)
	} else {
		sql := queryByIndex(idx)
		if sql == "" {
			return
		}
		cols, data, err = w.db.Query(w.ctx, sql)
	}

	if err != nil {
		dialog.ShowError(err, w.win)
		return
	}
	w.cols, w.data = cols, data
	w.table.Refresh()
}

func indexOf(items []ComboItem, label string) int {
    for i, it := range items {
        if it.Label == label {
            return i
        }
    }
    return -1
}

func queryByIndex(i int) string {
    switch i {
    case 0:
        return `SELECT customer_id AS "№", full_name AS "ФИО",
                phone AS "Телефон", address AS "Адрес"
                FROM customers ORDER BY customer_id`
    case 1:
        return `SELECT courier_id AS "№", full_name AS "ФИО",
                transport AS "Транспорт"
                FROM couriers ORDER BY courier_id`
    case 2:
        return `SELECT dish_id AS "№", title AS "Название",
                category AS "Категория", price AS "Цена"
                FROM dishes ORDER BY price ASC`
    case 3:
        return `SELECT o.order_id AS "№ заказа",
                c.full_name AS "Клиент",
                COALESCE(cr.full_name, '— самовывоз —') AS "Курьер",
                o.order_date AS "Дата",
                o.status AS "Статус"
                FROM orders o
                INNER JOIN customers c ON o.customer_id = c.customer_id
                LEFT JOIN couriers cr ON o.courier_id = cr.courier_id`
    case 4:
        return `SELECT c.full_name AS "Клиент", c.phone AS "Телефон",
                o.order_id AS "№ заказа", o.status AS "Статус"
                FROM customers c
                LEFT JOIN orders o ON c.customer_id = o.customer_id`
    case 5:
        return `SELECT oi.item_id AS "№ позиции", o.order_id AS "№ заказа",
                d.title AS "Блюдо", d.price AS "Цена",
                oi.quantity AS "Кол-во",
                (d.price * oi.quantity) AS "Сумма"
                FROM order_items oi
                INNER JOIN orders o ON oi.order_id = o.order_id
                INNER JOIN dishes d ON oi.dish_id = d.dish_id`
    case 7:
        return `SELECT c.full_name AS "Клиент",
                SUM(d.price * oi.quantity) AS "Общая сумма"
                FROM customers c
                JOIN orders o       ON c.customer_id = o.customer_id
                JOIN order_items oi ON o.order_id    = oi.order_id
                JOIN dishes d       ON oi.dish_id    = d.dish_id
                GROUP BY c.full_name`
    case 8:
        return `SELECT d.title AS "Блюдо", SUM(oi.quantity) AS "Всего"
                FROM dishes d
                JOIN order_items oi ON d.dish_id = oi.dish_id
                GROUP BY d.title
                HAVING SUM(oi.quantity) >= 2`
    case 9:
        return `SELECT cr.full_name AS "Курьер",
                cr.transport AS "Транспорт",
                COUNT(o.order_id) AS "Заказов"
                FROM couriers cr
                LEFT JOIN orders o ON cr.courier_id = o.courier_id
                GROUP BY cr.full_name, cr.transport`
    case 10:
        return `SELECT title AS "Блюдо", price AS "Цена"
                FROM dishes
                WHERE price > (SELECT AVG(price) FROM dishes)`
    }
    return ""
}

func isValidFullName(s string) (bool, string) {
	s = strings.TrimSpace(s)
	if s == "" {
		return false, "ФИО не может быть пустым."
	}
	words := strings.Fields(s)
	if len(words) < 2 {
		return false, "ФИО должно содержать минимум два слова."
	}
	for _, w := range words {
		r := []rune(w)
		if len(r) < 2 {
			return false, fmt.Sprintf("Слово «%s» слишком короткое.", w)
		}
		for i, c := range r {
			ok := (c >= 'А' && c <= 'Я') || c == 'Ё' ||
				(c >= 'а' && c <= 'я') || c == 'ё' ||
				(c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
			if !ok {
				return false, fmt.Sprintf("Слово «%s» — только буквы.", w)
			}
			if i == 0 && !((c >= 'А' && c <= 'Я') || c == 'Ё' ||
				(c >= 'A' && c <= 'Z')) {
				return false, fmt.Sprintf("Слово «%s» — с большой буквы.", w)
			}
		}
	}
	return true, ""
}