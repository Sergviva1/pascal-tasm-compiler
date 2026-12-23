.8086
.MODEL SMALL
.STACK 4096

.DATA
    v_0 DW 0
    cg_stack_limit DW 0

.CODE
p_1 PROC NEAR
    mov cx, sp
    sub cx, 4
    jnc stack_cmp_0
    jmp near ptr cg_stack_error
stack_cmp_0:
    cmp cx, cg_stack_limit
    jae stack_ok_0
    jmp near ptr cg_stack_error
stack_ok_0:
    push bp
    mov bp, sp
    sub sp, 2
    xor ax, ax
    mov word ptr [bp-2], ax
    mov si, bp
    mov ax, word ptr ss:[si+6]
    mov cx, sp
    sub cx, 2
    jnc stack_cmp_1
    jmp near ptr cg_stack_error
stack_cmp_1:
    cmp cx, cg_stack_limit
    jae stack_ok_1
    jmp near ptr cg_stack_error
stack_ok_1:
    push ax
    mov ax, 2
    mov bx, ax
    pop ax
    imul bx
    jno arith_ok_2
    jmp near ptr cg_arithmetic_error
arith_ok_2:
    mov si, bp
    mov word ptr ss:[si-2], ax
    mov sp, bp
    pop bp
    ret
p_1 ENDP

main PROC
    mov ax, @data
    mov ds, ax
    mov ax, sp
    sub ax, 3968
    mov cg_stack_limit, ax
    xor bp, bp
    mov ax, 3
    mov word ptr v_0, ax
    mov ax, word ptr v_0
    mov cx, sp
    sub cx, 2
    jnc stack_cmp_3
    jmp near ptr cg_stack_error
stack_cmp_3:
    cmp cx, cg_stack_limit
    jae stack_ok_3
    jmp near ptr cg_stack_error
stack_ok_3:
    push ax
    mov cx, sp
    sub cx, 4
    jnc stack_cmp_4
    jmp near ptr cg_stack_error
stack_cmp_4:
    cmp cx, cg_stack_limit
    jae stack_ok_4
    jmp near ptr cg_stack_error
stack_ok_4:
    xor si, si
    push si
    call p_1
    add sp, 4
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
cg_divide ENDP
cg_div_error:
    mov ax, 4C02h
    int 21h
cg_arithmetic_error:
    mov ax, 4C03h
    int 21h
cg_stack_error:
    mov ax, 4C04h
    int 21h
cg_pointer_error:
    mov ax, 4C05h
    int 21h
END main
