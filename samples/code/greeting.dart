// A small Dart sample for trying out the colors.
import 'dart:math';

/* Counts the greetings it has given. */
class Greeter {
  final String name;
  int _count = 0;

  Greeter(this.name);

  String greet({bool loud = false}) {
    _count++;
    final text = 'Hello, $name! (greeting number $_count)';
    return loud ? text.toUpperCase() : text;
  }
}

void main() {
  final greeter = Greeter('Haiku');
  final words = <String>['one', 'two', 'three'];
  for (final word in words) {
    print(greeter.greet(loud: word.length > 3));
  }
  double? nothing = null;
  print(nothing ?? pi);
}
