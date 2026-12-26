; Clang 21.0.0
; enter<0> (target)
push rax
mov dword ptr [rip + bench_dl::sink], edi
call qword ptr [rip + dl::next<target>]
add eax, dword ptr [rip + bench_dl::sink]
pop rcx
ret
