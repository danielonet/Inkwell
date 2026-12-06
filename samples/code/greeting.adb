-- A small Ada sample for trying out the colors.
with Ada.Text_IO; use Ada.Text_IO;
with Ada.Strings.Fixed;

procedure Greeting is
   --  Counts the greetings it has given.
   type Count_Type is range 0 .. 1_000;

   Name  : constant String := "Haiku";
   Count : Count_Type := 0;
   Loud  : Boolean := True;
begin
   for I in 1 .. 3 loop
      Count := Count + 1;
      if Loud and then I > 1 then
         Put_Line ("Hello, " & Name & "! (greeting number" &
                   Count_Type'Image (Count) & ")");
      else
         Put_Line ("Hello, " & Name);
      end if;
   end loop;
end Greeting;
