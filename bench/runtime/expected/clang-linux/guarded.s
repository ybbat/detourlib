; Clang 21.0.0
; enter<0> (target)
push rbx
mov ebx, edi
call maythrow(int)@PLT
.L1:
mov edi, ebx
pop rbx
jmp qword ptr [rip + dl::next<target>]
! mov rdi, rax
! call __cxa_begin_catch@PLT
! call dl::report_current_exception<target>
! call __cxa_end_catch@PLT
! jmp .L1
