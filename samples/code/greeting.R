# A small R sample for trying out the colors.

# Counts the greetings it has given.
make_greeter <- function(name) {
  count <- 0
  function(loud = FALSE) {
    count <<- count + 1
    text <- sprintf("Hello, %s! (greeting number %d)", name, count)
    if (loud) toupper(text) else text
  }
}

greet <- make_greeter("Haiku")
words <- c("one", "two", "three")
for (word in words) {
  print(greet(nchar(word) > 3))
}

values <- c(1.5, 2.25, NA, Inf)
mean(values, na.rm = TRUE)
nothing <- NULL
