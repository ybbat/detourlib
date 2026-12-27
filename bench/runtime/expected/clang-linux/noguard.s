; Clang 21.0.0
; enter<0> (target)
push rbx
mov ebx, edi
call maythrow(int)@PLT
mov edi, ebx
pop rbx
jmp qword ptr [rip + dl::next<target>]
