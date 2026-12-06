// A small Kotlin sample for trying out the colors.
package samples

/* Counts the greetings it has given. */
data class Greeter(val name: String) {
    private var count = 0

    fun greet(loud: Boolean = false): String {
        count++
        val text = "Hello, $name! (greeting number $count)"
        return if (loud) text.uppercase() else text
    }
}

fun main() {
    val greeter = Greeter("Haiku")
    val words = listOf("one", "two", "three")
    for (word in words) {
        println(greeter.greet(word.length > 3))
    }
    val nothing: String? = null
    println(nothing ?: """no
        greeting""")
}
