% A small Prolog sample for trying out the colors.
/* Counts the greetings it has given. */
:- dynamic count/1.
count(0).

greeting(Name, Text) :-
    retract(count(N0)),
    N is N0 + 1,
    assertz(count(N)),
    format(atom(Text), "Hello, ~w! (greeting number ~d)", [Name, N]).

loud(Name, Text) :-
    greeting(Name, Plain),
    upcase_atom(Plain, Text).

greet_all([]).
greet_all([Name|Rest]) :-
    (   atom_length(Name, Length), Length > 3
    ->  loud(Name, Text)
    ;   greeting(Name, Text)
    ),
    writeln(Text),
    greet_all(Rest).

:- initialization(greet_all(['one', 'two', 'three'])).
