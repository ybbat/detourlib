; GNU 16.2.0
; enter<0> (target)
sub rsp, 56
mov DWORD PTR 44[rsp], ecx
call maythrow(int)
mov ecx, DWORD PTR 44[rsp]
add rsp, 56
rex.W jmp [QWORD PTR dl::next<target>[rip]]
