; GNU 16.2.0
; enter<0> (target)
push rsi
push rbx
sub rsp, 88
pxor xmm0, xmm0
mov r9, QWORD PTR dl::next<target>[rip]
mov rax, QWORD PTR 8[rcx]
mov r8, QWORD PTR [rcx]
lea edx, 1[rax]
mov DWORD PTR bench_dl::sink[rip], edx
lea rbx, 64[rsp]
lea rdx, 16[rcx]
movaps XMMWORD PTR 48[rsp], xmm0
movaps XMMWORD PTR 64[rsp], xmm0
mov QWORD PTR 48[rsp], rbx
cmp r8, rdx
je .L3
mov QWORD PTR 48[rsp], r8
mov r8, QWORD PTR 16[rcx]
mov QWORD PTR 64[rsp], r8
.L1:
mov QWORD PTR [rcx], rdx
mov BYTE PTR 16[rcx], 0
mov QWORD PTR 8[rcx], 0
lea rcx, 48[rsp]
mov QWORD PTR 56[rsp], rax
call r9
mov rcx, QWORD PTR 48[rsp]
cmp rcx, rbx
je .L2
mov QWORD PTR 40[rsp], rax
mov rax, QWORD PTR 64[rsp]
lea rdx, 1[rax]
call operator delete(void*, unsigned long long)
mov rax, QWORD PTR 40[rsp]
.L2:
add rsp, 88
pop rbx
pop rsi
ret
.L3:
lea r8, 1[rax]
and r8d, 63
je .L1
xor r10d, r10d
.L4:
mov r11d, r10d
add r10d, 1
movzx esi, BYTE PTR [rdx+r11]
mov BYTE PTR [rbx+r11], sil
cmp r10d, r8d
jb .L4
jmp .L1
! mov rsi, rax
! mov rcx, QWORD PTR 48[rsp]
! cmp rcx, rbx
! jne .L6
.L5:
! mov rcx, rsi
! call _Unwind_Resume
.L6:
! mov rax, QWORD PTR 64[rsp]
! lea rdx, 1[rax]
! call operator delete(void*, unsigned long long)
! jmp .L5
