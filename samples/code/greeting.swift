// A small Swift sample for trying out the colors.
import Foundation

/* Counts the greetings it has given. */
struct Greeter {
    let name: String
    private(set) var count = 0

    mutating func greet(loud: Bool = false) -> String {
        count += 1
        let text = "Hello, \(name)! (greeting number \(count))"
        return loud ? text.uppercased() : text
    }
}

@main
struct Program {
    static func main() {
        var greeter = Greeter(name: "Haiku")
        let words = ["one", "two", "three"]
        for word in words {
            print(greeter.greet(loud: word.count > 3))
        }
        let nothing: String? = nil
        print(nothing ?? "no greeting")
    }
}
