; Clang 21.0.0
; enter<0> (target)
push rbp
sub rsp, 48
lea rbp, [rsp + 48]
mov qword ptr [rbp - 8], -2
mov eax, 42
cmp ecx, 50
jl .L1
call qword ptr [rip + dl::next<target>]
.L1:
nop
add rsp, 48
pop rbp
ret
; funclet
! mov qword ptr [rsp + 16], rdx
! push rbp
! sub rsp, 32
! lea rbp, [rdx + 48]
! call __std_terminate
! int3
