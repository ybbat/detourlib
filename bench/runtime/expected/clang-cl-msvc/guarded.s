; Clang 21.0.0
; enter<0> (target)
push rbp
sub rsp, 48
lea rbp, [rsp + 48]
mov qword ptr [rbp - 8], -2
mov dword ptr [rbp - 12], ecx
call maythrow(int)
.L1:
mov ecx, dword ptr [rbp - 12]
add rsp, 48
pop rbp
rex64 jmp qword ptr [rip + dl::next<target>]
; funclet
! mov qword ptr [rsp + 16], rdx
! push rbp
! sub rsp, 32
! lea rbp, [rdx + 48]
! call dl::report_current_exception<target>
! lea rax, [rip + .L1]
! add rsp, 32
! pop rbp
! ret
