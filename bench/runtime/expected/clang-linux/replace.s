; Clang 21.0.0
; enter<0> (target)
push rax
mov eax, 42
cmp edi, 50
jl .L1
call qword ptr [rip + dl::next<target>]
.L1:
pop rcx
ret
! mov rdi, rax
! call __clang_call_terminate
