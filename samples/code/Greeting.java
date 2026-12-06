// A small Java sample for trying out the colors.
package samples;

import java.util.ArrayList;
import java.util.List;

/* Counts the greetings it has given. */
public class Greeting {
    private final String name;
    private int count = 0;

    public Greeting(String name) {
        this.name = name;
    }

    @Override
    public String toString() {
        count++;
        return "Hello, " + name + "! (greeting number " + count + ")";
    }

    public static void main(String[] args) {
        List<Greeting> greetings = new ArrayList<>();
        greetings.add(new Greeting("Haiku"));
        for (Greeting greeting : greetings) {
            System.out.println(greeting);
        }
        char initial = 'H';
        double pi = 3.14159;
        boolean done = true;
    }
}
