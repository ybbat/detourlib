; GNU 16.2.0
; enter<0> (target)
sub rsp, 40
mov DWORD PTR bench_dl::sink[rip], ecx
call [QWORD PTR dl::next<target>[rip]]
add eax, DWORD PTR bench_dl::sink[rip]
add rsp, 40
ret
