program Combined;
const Limit = 10;
var x: integer;
procedure Change(p: ^integer);
    procedure Step();
    begin
        if p^ < Limit then
        begin
            p^ := p^ + 1
        end
        else
            p^ := 0
    end;
begin
    Step()
end;
begin
    x := 5;
    Change(@x)
end.
