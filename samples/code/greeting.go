// A small Go sample for trying out the colors.
package main

import (
	"fmt"
	"strings"
)

/* Counts the greetings it has given. */
type Greeter struct {
	name  string
	count int
}

func (g *Greeter) Greet(loud bool) string {
	g.count++
	text := fmt.Sprintf("Hello, %s! (greeting number %d)", g.name, g.count)
	if loud {
		return strings.ToUpper(text)
	}
	return text
}

func main() {
	greeter := &Greeter{name: "Haiku"}
	words := []string{"one", "two", "three"}
	for _, word := range words {
		fmt.Println(greeter.Greet(len(word) > 3))
	}
	var nothing error = nil
	raw := `a raw
string`
	_, _ = nothing, raw
}
