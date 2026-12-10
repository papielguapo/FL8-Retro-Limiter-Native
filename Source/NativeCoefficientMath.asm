option casemap:none
.const
exactControl WORD 027fh
one REAL8 1.0
two REAL4 2.0
millisecondScale DWORD 03a83126fh
pointEight BYTE 0cdh,0cch,0cch,0cch,0cch,0cch,0cch,0cch,0feh,03fh
pointZeroOne BYTE 00ah,0d7h,0a3h,070h,03dh,00ah,0d7h,0a3h,0f8h,03fh
.code
; Exactly reproduces00462d60's80-bit intermediate andfloat final quantization.
fl8_native_time_samples PROC
 fnstcw WORD PTR[rsp+24]
 fldcw WORD PTR exactControl
 movss DWORD PTR[rsp+8],xmm0
 mov DWORD PTR[rsp+16],edx
 fild DWORD PTR[rsp+16]
 fmul DWORD PTR[rsp+8]
 fmul DWORD PTR millisecondScale
 fstp DWORD PTR[rsp+8]
 movss xmm0,DWORD PTR[rsp+8]
 fldcw WORD PTR[rsp+24]
 ret
fl8_native_time_samples ENDP
; exp(numerator/denominator), matching Delphi403004.
fl8_native_exp_ratio PROC
 fnstcw WORD PTR[rsp+24]
 fldcw WORD PTR exactControl
 movsd QWORD PTR[rsp+8],xmm0
 movsd QWORD PTR[rsp+16],xmm1
 fld QWORD PTR[rsp+8]
 fdiv QWORD PTR[rsp+16]
 fldl2e
 fmulp st(1),st(0)
 fld st(0)
 frndint
 fsub st(1),st(0)
 fxch st(1)
 f2xm1
 fld1
 faddp st(1),st(0)
 fscale
 fstp st(1)
 fstp QWORD PTR[rsp+8]
 movsd xmm0,QWORD PTR[rsp+8]
 fldcw WORD PTR[rsp+24]
 ret
fl8_native_exp_ratio ENDP
fl8_native_scaled_release PROC
 fnstcw WORD PTR[rsp+24]
 fldcw WORD PTR exactControl
 movsd QWORD PTR[rsp+8],xmm0
 mov DWORD PTR[rsp+16],edx
 fild DWORD PTR[rsp+16]
 fsqrt
 fld QWORD PTR[rsp+8]
 fmul DWORD PTR two
 fdivrp st(1),st(0)
 fstp QWORD PTR[rsp+8]
 movsd xmm0,QWORD PTR[rsp+8]
 fldcw WORD PTR[rsp+24]
 ret
fl8_native_scaled_release ENDP
fl8_native_scaled_smoothing PROC
 fnstcw WORD PTR[rsp+24]
 fldcw WORD PTR exactControl
 mov DWORD PTR[rsp+8],ecx
 mov DWORD PTR[rsp+16],edx
 fild DWORD PTR[rsp+16]
 fsqrt
 fild DWORD PTR[rsp+8]
 fld TBYTE PTR pointEight
 fmulp st(1),st(0)
 fdivrp st(1),st(0)
 fstp QWORD PTR[rsp+8]
 movsd xmm0,QWORD PTR[rsp+8]
 fldcw WORD PTR[rsp+24]
 ret
fl8_native_scaled_smoothing ENDP
fl8_native_comp_factor PROC
 fnstcw WORD PTR[rsp+24]
 fldcw WORD PTR exactControl
 mov DWORD PTR[rsp+8],ecx
 fild DWORD PTR[rsp+8]
 fsqrt
 fdivr QWORD PTR one
 fstp QWORD PTR[rsp+8]
 movsd xmm0,QWORD PTR[rsp+8]
 fldcw WORD PTR[rsp+24]
 ret
fl8_native_comp_factor ENDP
fl8_native_comp_time PROC
 fnstcw WORD PTR[rsp+24]
 fldcw WORD PTR exactControl
 movsd QWORD PTR[rsp+8],xmm0
 movsd QWORD PTR[rsp+16],xmm1
 fld QWORD PTR[rsp+8]
 test r8d,r8d
 jz comp_time_attack
 fmul DWORD PTR two
comp_time_attack:
 fmul QWORD PTR[rsp+16]
 fstp QWORD PTR[rsp+8]
 movsd xmm0,QWORD PTR[rsp+8]
 fldcw WORD PTR[rsp+24]
 ret
fl8_native_comp_time ENDP
fl8_native_gate PROC
 fnstcw WORD PTR[rsp+24]
 fldcw WORD PTR exactControl
 movsd QWORD PTR[rsp+8],xmm0
 fld QWORD PTR[rsp+8]
 fcomp QWORD PTR one
 fnstsw ax
 sahf
 ja gate_positive
 fld QWORD PTR one
 jmp gate_denominator
gate_positive:
 fld QWORD PTR[rsp+8]
gate_denominator:
 fmul DWORD PTR two
 fstp QWORD PTR[rsp+8]
 fld TBYTE PTR pointZeroOne
 fldln2
 fxch st(1)
 fyl2x
 fdiv QWORD PTR[rsp+8]
 fldl2e
 fmulp st(1),st(0)
 fld st(0)
 frndint
 fsub st(1),st(0)
 fxch st(1)
 f2xm1
 fld1
 faddp st(1),st(0)
 fscale
 fstp st(1)
 fstp DWORD PTR[rsp+8]
 movss xmm0,DWORD PTR[rsp+8]
 fldcw WORD PTR[rsp+24]
 ret
fl8_native_gate ENDP
END
