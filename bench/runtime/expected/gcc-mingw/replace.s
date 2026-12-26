; GNU 16.2.0
; enter<0> (target)
sub rsp, 40
mov eax, 42
cmp ecx, 49
jle .L1
call [QWORD PTR dl::next<target>[rip]]
.L1:
add rsp, 40
ret
