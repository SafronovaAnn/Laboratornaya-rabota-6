package main

import (
	"context"
	"fmt"
	"os"

	"fyne.io/fyne/v2"
	"fyne.io/fyne/v2/app"
)

func main() {
	ctx := context.Background()
	a := app.New()
	db := NewDB()

	if err := db.Connect(ctx, "localhost", 5432, "food_delivery",
		"postgres", os.Getenv("PGPASS")); err != nil {
		fmt.Println("Ошибка подключения:", err)
		os.Exit(1)
	}
	defer db.Close()

	w := NewMainWindow(db, ctx, a)
	w.win.Resize(fyne.NewSize(1100, 720))
	w.win.ShowAndRun()
}