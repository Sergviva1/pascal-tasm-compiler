program TypeError;
var x: integer;
procedure SetOne(p: ^integer);
begin
    p^ := 1
end;
begin
    x := 0;
    SetOne(x)
end.
