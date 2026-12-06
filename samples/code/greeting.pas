{ A small Pascal sample for trying out the colors. }
program Greeting;

(* Counts the greetings it has given. *)
type
  TGreeter = class
  private
    FName: string;
    FCount: Integer;
  public
    constructor Create(const AName: string);
    function Greet(Loud: Boolean): string;
  end;

constructor TGreeter.Create(const AName: string);
begin
  FName := AName;
  FCount := 0;
end;

function TGreeter.Greet(Loud: Boolean): string;
begin
  Inc(FCount);
  Result := 'Hello, ' + FName + '! (greeting number ' + IntToStr(FCount) + ')';
  if Loud then
    Result := UpperCase(Result);
end;

var
  Greeter: TGreeter;
  I: Integer;
begin
  Greeter := TGreeter.Create('Haiku'); // the name
  for I := 1 to 3 do
    WriteLn(Greeter.Greet(I > 1));
  Greeter.Free;
end.
