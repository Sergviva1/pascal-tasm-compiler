program Test1;
const
    Limit = 10;
    Enabled = true;
var
    x, y: integer;
    flag: boolean;
begin
    x := 5 + 2;
    flag := (x < Limit) and Enabled;

    if flag then
        y := x * 2
    else
        y := 0
end.
