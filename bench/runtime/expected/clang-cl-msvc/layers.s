; Clang 21.0.0
; enter<0> (target)
sub rsp, 40
mov dword ptr [rip + bench_dl::sink], ecx
call qword ptr [rip + dl::next<target>]
mov ecx, dword ptr [rip + bench_dl::sink]
add eax, ecx
add rsp, 40
ret
