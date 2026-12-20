package main

import (
	"reflect"
	"testing"
)

func TestSafeScenario(t *testing.T) {
	config, err := loadScenario("bank.txt")
	if err != nil {
		t.Fatal(err)
	}
	order, ok := config.Bank.IsSafe()
	if !ok || !reflect.DeepEqual(order, []int{1, 3, 4, 0, 2}) {
		t.Fatalf("order: %v", order)
	}
	want := []RequestResult{Unsafe, Granted, ExceedsNeed, Wait}
	if len(config.Requests) != len(want) {
		t.Fatal("request count")
	}
	for i, r := range config.Requests {
		got, _ := config.Bank.Request(r.Process, r.Amount)
		if got != want[i] {
			t.Fatalf("request %d: got %d, want %d", i, got, want[i])
		}
		if i == 0 {
			original, err := loadScenario("bank.txt")
			if err != nil || !reflect.DeepEqual(config.Bank, original.Bank) {
				t.Fatal("failed rollback")
			}
		}
	}
	if !reflect.DeepEqual(config.Bank.Available, Resources{2, 3, 0}) {
		t.Fatal(config.Bank.Available)
	}
}

func TestUnsafeScenario(t *testing.T) {
	config, err := loadScenario("unsafe.txt")
	if err != nil {
		t.Fatal(err)
	}
	if _, ok := config.Bank.IsSafe(); ok {
		t.Fatal("unsafe scenario accepted")
	}
}
