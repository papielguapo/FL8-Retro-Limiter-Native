option casemap:none
.const
fl8_cw word 027fh
fl8_tiny real4 5.9604644775390625e-8
.code
; Exact instruction order of FL8 004635c4. Win64 ABI, no external process.
fl8Envelope PROC
 test r8d,r8d
 jle env_done
 sub rsp,16
 fnstcw word ptr [rsp]
 fldcw fl8_cw
 mov rax,rcx
 fld qword ptr [rax+8]
 fld qword ptr [rax]
 fld qword ptr [rax+16]
 cmp dword ptr [rax+24],0
 jne env_fixed
env_loop:
 fld real4 ptr [rdx]
 fucomi st(0),st(1)
 fsub st(1),st(0)
 fld st(3)
 fcmovnb st(0),st(3)
 fmulp st(2),st(0)
 faddp st(1),st(0)
 fst real4 ptr [rdx]
 add rdx,4
 dec r8d
 jnz env_loop
 jmp env_finish
env_fixed:
 fld real4 ptr [rdx]
 fsub st(1),st(0)
 fxch st(1)
 fmul st(0),st(2)
 faddp st(1),st(0)
 fst real4 ptr [rdx]
 add rdx,4
 dec r8d
 jnz env_fixed
env_finish:
 fld st(0)
 fabs
 fld fl8_tiny
 fucomip st(0),st(1)
 fstp st(0)
 fldz
 fcmovb st(0),st(1)
 fstp qword ptr [rax+16]
 fstp st(0)
 fcompp
 fldcw word ptr [rsp]
 add rsp,16
env_done:
 ret
fl8Envelope ENDP
END
