; Clang 21.0.0
; enter<0> (target)
push rbx
sub rsp, 32
movzx eax, byte ptr [rdi]
test al, 1
je .L1
mov eax, dword ptr [rdi + 8]
jmp .L2
.L1:
shr eax
.L2:
inc eax
mov dword ptr [rip + bench_dl::sink], eax
mov rax, qword ptr [rip + dl::next<target>]
mov rcx, qword ptr [rdi + 16]
mov qword ptr [rsp + 16], rcx
movups xmm0, xmmword ptr [rdi]
movaps xmmword ptr [rsp], xmm0
xorps xmm0, xmm0
movups xmmword ptr [rdi], xmm0
mov qword ptr [rdi + 16], 0
mov rdi, rsp
call rax
test byte ptr [rsp], 1
je .L3
mov rsi, qword ptr [rsp]
mov rdi, qword ptr [rsp + 16]
and rsi, -2
mov rbx, rax
call operator delete(void*, unsigned long)@PLT
mov rax, rbx
.L3:
add rsp, 32
pop rbx
ret
! mov rbx, rax
! test byte ptr [rsp], 1
! je .L4
! mov rsi, qword ptr [rsp]
! mov rdi, qword ptr [rsp + 16]
! and rsi, -2
! call operator delete(void*, unsigned long)@PLT
.L4:
! mov rdi, rbx
! call _Unwind_Resume@PLT
