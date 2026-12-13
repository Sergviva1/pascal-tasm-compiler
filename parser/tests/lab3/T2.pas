program Test2;
const
    Min = -10;
    Max = 100;
var
    x, y: integer;
begin
    x := 25;

    if x >= Min then
    begin
        if x <= Max then
        begin
            y := x + 1;
            x := y * 2
        end
        else
            y := Max
    end
    else
        y := Min;

    if y <> 0 then
        x := x div 2
end.
