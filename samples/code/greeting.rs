// A small Rust sample for trying out the colors.
use std::collections::HashMap;

/* Counts the greetings it has given. */
struct Greeter<'a> {
    name: &'a str,
    count: u32,
}

impl<'a> Greeter<'a> {
    fn new(name: &'a str) -> Self {
        Greeter { name, count: 0 }
    }

    fn greet(&mut self, loud: bool) -> String {
        self.count += 1;
        let text = format!("Hello, {}! (greeting number {})", self.name, self.count);
        if loud { text.to_uppercase() } else { text }
    }
}

fn main() {
    let mut greeter = Greeter::new("Haiku");
    let mut seen: HashMap<char, i64> = HashMap::new();
    seen.insert('h', 1_000);
    for word in ["one", "two", "three"] {
        println!("{}", greeter.greet(word.len() > 3));
    }
}
