// A small C# sample for trying out the colors.
using System;
using System.Collections.Generic;

namespace Samples
{
    /* Counts the greetings it has given. */
    public class Greeter
    {
        private readonly string name;
        private int count = 0;

        public Greeter(string name)
        {
            this.name = name;
        }

        public string Greet(bool loud)
        {
            count++;
            string text = $"Hello, {name}! (greeting number {count})";
            return loud ? text.ToUpper() : text;
        }
    }

    public static class Program
    {
        public static void Main(string[] args)
        {
            var greeter = new Greeter("Haiku");
            var words = new List<string> { "one", "two", "three" };
            foreach (var word in words)
                Console.WriteLine(greeter.Greet(word == null));
        }
    }
}
