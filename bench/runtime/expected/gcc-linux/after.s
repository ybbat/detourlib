; GNU 16.2.1
; enter<0> (target)
sub rsp, 8
call [QWORD PTR dl::next<target>[rip]]
add eax, DWORD PTR bench_dl::sink[rip]
add rsp, 8
ret
