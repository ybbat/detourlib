; Clang 21.0.0
; enter<0> (target)
push rbp
push rsi
sub rsp, 72
lea rbp, [rsp + 64]
mov qword ptr [rbp], -2
mov rdx, rcx
movzx eax, byte ptr [rcx]
test al, 1
je .L1
mov eax, dword ptr [rdx + 8]
jmp .L2
.L1:
shr eax
.L2:
inc eax
mov dword ptr [rip + bench_dl::sink], eax
mov rax, qword ptr [rip + dl::next<target>]
mov rcx, qword ptr [rdx + 16]
mov qword ptr [rbp - 16], rcx
movups xmm0, xmmword ptr [rdx]
movaps xmmword ptr [rbp - 32], xmm0
xorps xmm0, xmm0
movups xmmword ptr [rdx], xmm0
mov qword ptr [rdx + 16], 0
lea rcx, [rbp - 32]
mov qword ptr [rbp - 8], rdx
call rax
mov rcx, qword ptr [rbp - 8]
test byte ptr [rcx], 1
je .L3
mov rdx, qword ptr [rcx]
mov rcx, qword ptr [rcx + 16]
and rdx, -2
mov rsi, rax
call operator delete(void *, unsigned __int64)
mov rax, rsi
.L3:
add rsp, 72
pop rsi
pop rbp
ret
; funclet
! mov qword ptr [rsp + 16], rdx
! push rbp
! push rsi
! sub rsp, 40
! lea rbp, [rdx + 64]
! mov rcx, qword ptr [rbp - 8]
! test byte ptr [rcx], 1
! je .L4
! mov rdx, qword ptr [rcx]
! mov rcx, qword ptr [rcx + 16]
! and rdx, -2
! call operator delete(void *, unsigned __int64)
.L4:
! nop
! add rsp, 40
! pop rsi
! pop rbp
! ret
