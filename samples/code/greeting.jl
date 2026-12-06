# A small Julia sample for trying out the colors.
#= Counts the greetings it has given. =#
mutable struct Greeter
    name::String
    count::Int
end

function greet(g::Greeter; loud::Bool = false)
    g.count += 1
    text = "Hello, $(g.name)! (greeting number $(g.count))"
    return loud ? uppercase(text) : text
end

greeter = Greeter("Haiku", 0)
for word in ["one", "two", "three"]
    println(greet(greeter; loud = length(word) > 3))
end

@time sum(1:1_000_000)
nothing_here = nothing
println(isnothing(nothing_here) ? pi : 0x2A)
