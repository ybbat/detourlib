; GNU 16.2.1
; enter<0> (target)
cmp edi, 49
jle .L1
sub rsp, 8
call [QWORD PTR dl::next<target>[rip]]
add rsp, 8
ret
.L1:
mov eax, 42
ret
