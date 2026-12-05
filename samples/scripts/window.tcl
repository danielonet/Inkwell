#!/usr/bin/env tclsh
# A small Tcl script.
proc greet {name} {
	puts "Hello, $name"
}
set names [list Ada Grace]
foreach name $names {
	greet $name
}
