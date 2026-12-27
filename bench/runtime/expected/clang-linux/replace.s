; Clang 21.0.0
; enter<0> (target)
cmp edi, 50
jge .L1
mov eax, 42
ret
.L1:
jmp qword ptr [rip + dl::next<target>]
