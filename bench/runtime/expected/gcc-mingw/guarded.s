; GNU 16.2.0
; enter<0> (target)
push rbx
sub rsp, 32
mov ebx, ecx
call maythrow(int)
.L1:
mov ecx, ebx
add rsp, 32
pop rbx
rex.W jmp [QWORD PTR dl::next<target>[rip]]
! mov rcx, rax
! call __cxa_begin_catch
! call dl::report_current_exception<target>
! call __cxa_end_catch
! jmp .L1
