; Clang 21.0.0
; enter<0> (target)
push rsi
sub rsp, 32
mov esi, ecx
call maythrow(int)
mov ecx, esi
add rsp, 32
pop rsi
rex64 jmp qword ptr [rip + dl::next<target>]
