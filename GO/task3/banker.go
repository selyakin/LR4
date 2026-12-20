package main

type Resources []int64

type Banker struct {
	Available  Resources
	Allocation []Resources
	Need       []Resources
}

type RequestResult int

const (
	Granted RequestResult = iota
	ExceedsNeed
	Wait
	Unsafe
)

func enough(required, available Resources) bool {
	for j, value := range required {
		if value > available[j] {
			return false
		}
	}
	return true
}

func (b *Banker) IsSafe() ([]int, bool) {
	work := append(Resources(nil), b.Available...)
	finished := make([]bool, len(b.Need))
	var order []int

	for len(order) < len(b.Need) {
		progress := false
		for i, need := range b.Need {
			if finished[i] || !enough(need, work) {
				continue
			}
			for j, value := range b.Allocation[i] {
				work[j] += value
			}
			finished[i] = true
			order = append(order, i)
			progress = true
		}
		if !progress {
			return nil, false
		}
	}
	return order, true
}

func (b *Banker) Request(process int, amount Resources) (RequestResult, []int) {
	if !enough(amount, b.Need[process]) {
		return ExceedsNeed, nil
	}
	if !enough(amount, b.Available) {
		return Wait, nil
	}

	// Пробная выдача с отменой при небезопасном состоянии.
	for j, value := range amount {
		b.Available[j] -= value
		b.Allocation[process][j] += value
		b.Need[process][j] -= value
	}
	if order, ok := b.IsSafe(); ok {
		return Granted, order
	}
	for j, value := range amount {
		b.Available[j] += value
		b.Allocation[process][j] -= value
		b.Need[process][j] += value
	}
	return Unsafe, nil
}
