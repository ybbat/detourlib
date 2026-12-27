; GNU 16.2.0
; enter<0> (target)
cmp ecx, 49
jle .L1
rex.W jmp [QWORD PTR dl::next<target>[rip]]
.L1:
mov eax, 42
ret
