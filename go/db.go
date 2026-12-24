package main

import (
	"context"
	"fmt"
	"os"

	"github.com/jackc/pgx/v5/pgxpool"
)

type DB struct{ pool *pgxpool.Pool }

func NewDB() *DB { return &DB{} }

func (d *DB) Connect(ctx context.Context, host string, port int,
	dbName, user, pass string) error {

	admin, err := pgxpool.New(ctx, fmt.Sprintf(
		"postgres://%s:%s@%s:%d/postgres?sslmode=disable",
		user, pass, host, port))
	if err != nil {
		return err
	}
	defer admin.Close()

	var one int
	if err := admin.QueryRow(ctx,
		"SELECT 1 FROM pg_database WHERE datname=$1", dbName).Scan(&one); err != nil {
		if _, e := admin.Exec(ctx,
			fmt.Sprintf(`CREATE DATABASE "%s"`, dbName)); e != nil {
			return e
		}
	}

	d.pool, err = pgxpool.New(ctx, fmt.Sprintf(
		"postgres://%s:%s@%s:%d/%s?sslmode=disable",
		user, pass, host, port, dbName))
	if err != nil {
		return err
	}
	ddl, err := os.ReadFile("database.sql")
	if err != nil {
		return err
	}
	_, err = d.pool.Exec(ctx, string(ddl))
	return err
}

func (d *DB) Close() { d.pool.Close() }

// Exec для INSERT/UPDATE/DELETE
func (d *DB) Exec(ctx context.Context, sql string, args ...any) error {
	_, err := d.pool.Exec(ctx, sql, args...)
	return err
}

// Query возвращает заголовки и строки
func (d *DB) Query(ctx context.Context, sql string,
	args ...any) ([]string, [][]string, error) {

	rows, err := d.pool.Query(ctx, sql, args...)
	if err != nil {
		return nil, nil, err
	}
	defer rows.Close()

	fields := rows.FieldDescriptions()
	cols := make([]string, len(fields))
	for i, f := range fields {
		cols[i] = string(f.Name)
	}

	var data [][]string
	for rows.Next() {
		vals, _ := rows.Values()
		row := make([]string, len(vals))
		for i, v := range vals {
			row[i] = fmt.Sprint(v)
		}
		data = append(data, row)
	}
	return cols, data, nil
}