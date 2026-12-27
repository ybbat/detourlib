; GNU 16.2.1
; enter<0> (target)
cmp edi, 49
jle .L1
jmp [QWORD PTR dl::next<target>[rip]]
.L1:
mov eax, 42
ret
