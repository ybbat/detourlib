; GNU 16.2.1
; enter<0> (target)
sub rsp, 88
mov rcx, QWORD PTR [rdi]
pxor xmm0, xmm0
mov rsi, QWORD PTR dl::next<target>[rip]
mov QWORD PTR 72[rsp], rbx
lea rbx, 32[rsp]
mov rax, QWORD PTR fs:40
mov QWORD PTR 56[rsp], rax
mov rax, QWORD PTR 8[rdi]
movaps XMMWORD PTR 16[rsp], xmm0
movaps XMMWORD PTR 32[rsp], xmm0
mov QWORD PTR 16[rsp], rbx
lea edx, 1[rax]
mov DWORD PTR bench_dl::sink[rip], edx
lea rdx, 16[rdi]
cmp rcx, rdx
je .L3
mov QWORD PTR 16[rsp], rcx
mov rcx, QWORD PTR 16[rdi]
mov QWORD PTR 32[rsp], rcx
.L1:
mov QWORD PTR [rdi], rdx
mov BYTE PTR 16[rdi], 0
mov QWORD PTR 8[rdi], 0
lea rdi, 16[rsp]
mov QWORD PTR 24[rsp], rax
call rsi
mov rdi, QWORD PTR 16[rsp]
cmp rdi, rbx
je .L2
mov QWORD PTR 8[rsp], rax
mov rax, QWORD PTR 32[rsp]
lea rsi, 1[rax]
call operator delete(void*, unsigned long)@PLT
mov rax, QWORD PTR 8[rsp]
.L2:
mov rdx, QWORD PTR 56[rsp]
sub rdx, QWORD PTR fs:40
jne .L5
mov rbx, QWORD PTR 72[rsp]
add rsp, 88
ret
.L3:
lea rcx, 1[rax]
and ecx, 63
je .L1
xor r8d, r8d
.L4:
mov r9d, r8d
add r8d, 1
movzx r10d, BYTE PTR [rdx+r9]
mov BYTE PTR [rbx+r9], r10b
cmp r8d, ecx
jb .L4
jmp .L1
.L5:
mov QWORD PTR 80[rsp], r14
.L6:
call __stack_chk_fail@PLT
! mov QWORD PTR 80[rsp], r14
! mov r14, rax
! mov rdi, QWORD PTR 16[rsp]
! cmp rdi, rbx
! jne .L8
.L7:
! mov rax, QWORD PTR 56[rsp]
! sub rax, QWORD PTR fs:40
! jne .L6
! mov rdi, r14
! call _Unwind_Resume@PLT
.L8:
! mov rax, QWORD PTR 32[rsp]
! lea rsi, 1[rax]
! call operator delete(void*, unsigned long)@PLT
! jmp .L7
