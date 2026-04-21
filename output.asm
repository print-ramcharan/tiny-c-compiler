section .data
section .text
    global _start

_start:
    push ebp
    mov ebp, esp
    sub esp, 4096

    mov eax, 10
    mov dword [ebp-8], eax ; store y
    mov eax, 20
    mov dword [ebp-12], eax ; store z
    mov eax, 30
    mov dword [ebp-16], eax ; store t1
    mov eax, 30
    mov dword [ebp-4], eax ; store x
    mov eax, 30
    mov dword [ebp-20], eax ; store t2
    mov eax, 30
    push eax
    call print_num
    add esp, 4
    mov eax, 100
    mov dword [ebp-24], eax ; store t3
    mov eax, 100
    mov dword [ebp-8], eax ; store y
    mov eax, 100
    mov dword [ebp-28], eax ; store t4
    mov eax, 100
    push eax
    call print_num
    add esp, 4
    mov eax, -70
    mov dword [ebp-32], eax ; store t5
    mov eax, -70
    mov dword [ebp-12], eax ; store z
    mov eax, -70
    push eax
    call print_num
    add esp, 4

    mov esp, ebp
    pop ebp
    mov eax, 1
    xor ebx, ebx
    int 0x80

print_num:
    push ebp
    mov ebp, esp
    sub esp, 16
    mov eax, [ebp+8]
    mov ecx, 10
    mov ebx, ebp
    dec ebx
    mov byte [ebx], 10
    test eax, eax
    jns .convert
    neg eax
.convert:
    xor edx, edx
    div ecx
    add dl, '0'
    dec ebx
    mov [ebx], dl
    test eax, eax
    jnz .convert
    mov eax, [ebp+8]
    test eax, eax
    jns .write
    dec ebx
    mov byte [ebx], '-'
.write:
    mov eax, 4
    mov ecx, ebx
    mov ebx, 1
    mov edx, ebp
    sub edx, ecx
    int 0x80
    leave
    ret
