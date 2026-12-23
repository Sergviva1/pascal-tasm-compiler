.8086
.MODEL SMALL
.STACK 256

.DATA
    cg_dummy DB 0
    v_0 DW ?
    v_1 DW ?

.CODE
p_0 PROC NEAR
    mov ax, [si]
    push ax
    mov ax, 2
    mov bx, ax
    pop ax
    imul bx
    jno arith_ok_0
    jmp near ptr cg_arithmetic_error
arith_ok_0:
    mov [si], ax

    ret
p_0 ENDP

p_3 PROC NEAR
    mov ax, [si]
    push ax
    mov ax, 10
    mov bx, ax
    pop ax
    cmp ax, bx
    mov ax, 1
    jl cmp_done_3
    dec ax
cmp_done_3:
    or ax, ax
    jnz then_4
    jmp next_4
then_4:
    mov ax, [si]
    push ax
    mov ax, 0
    mov bx, ax
    pop ax
    cmp ax, bx
    mov ax, 1
    jl cmp_done_6
    dec ax
cmp_done_6:
    or ax, ax
    jnz then_5
    jmp next_5
then_5:
    mov ax, [si]
    push ax
    mov ax, 2
    mov bx, ax
    pop ax
    call cg_divide
    mov [si], ax

    jmp next_7
next_5:
    call p_0
next_7:
    jmp next_10
next_4:
    push si
    mov si, OFFSET v_1
    call p_0
    pop si
    mov ax, [si]
    push ax
    mov ax, 2
    mov bx, ax
    pop ax
    sub ax, bx
    jno arith_ok_1
    jmp near ptr cg_arithmetic_error
arith_ok_1:
    mov [si], ax

next_10:
    ret
p_3 ENDP

main PROC
    mov ax, @data
    mov ds, ax

    mov ax, -5
    mov v_0, ax

    mov ax, 3
    mov v_1, ax

    push si
    mov si, OFFSET v_0
    call p_3
    pop si
    push si
    mov si, OFFSET v_1
    call p_3
    pop si
    mov ax, v_0
    push ax
    mov ax, 12
    mov bx, ax
    pop ax
    add ax, bx
    jno arith_ok_2
    jmp near ptr cg_arithmetic_error
arith_ok_2:
    mov v_0, ax

    push si
    mov si, OFFSET v_0
    call p_3
    pop si
    mov ax, 4C00h
    int 21h
main ENDP

cg_divide PROC NEAR
    or bx, bx
    jz cg_div_error
    cmp ax, 8000h
    jne cg_div_ok
    cmp bx, -1
    je cg_div_error
cg_div_ok:
    cwd
    idiv bx
    ret
cg_div_error:
    mov ax, 4C02h
    int 21h
cg_divide ENDP

cg_arithmetic_error:
    mov ax, 4C03h
    int 21h
END main
