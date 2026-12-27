; GNU 16.2.1
; enter<0> (target)
sub rsp, 24
mov DWORD PTR 12[rsp], edi
call maythrow(int)@PLT
mov edi, DWORD PTR 12[rsp]
add rsp, 24
jmp [QWORD PTR dl::next<target>[rip]]
