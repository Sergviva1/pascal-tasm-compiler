.8086
.MODEL SMALL
.STACK 256

.DATA
    cg_dummy DB 0
    v_0 DW ?

.CODE
p_0 PROC NEAR
    mov ax, [si]
    push ax
    mov ax, 5
    mov bx, ax
    pop ax
    add ax, bx
    jno arith_ok_0
    jmp near ptr cg_arithmetic_error
arith_ok_0:
    mov [si], ax

    ret
p_0 ENDP

main PROC
    mov ax, @data
    mov ds, ax

    mov ax, 2
    mov v_0, ax

    push si
    mov si, OFFSET v_0
    call p_0
    pop si
    mov ax, 4C00h
    int 21h
main ENDP

cg_arithmetic_error:
    mov ax, 4C03h
    int 21h
END main
