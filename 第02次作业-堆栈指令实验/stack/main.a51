; Example 2-10

; Examining the stack, show the contents of the register and SP 
; after execution of the following instructions. All value are in hex.

ORG 0000H         ; 指定代码从0地址开始

MOV SP, #5FH      ; make RAM location 60H first stack location
MOV R2, #25H
MOV R1, #12H
MOV R4, #0F3H
PUSH 2            ; PUSH R2
PUSH 1            ; PUSH R1
PUSH 4            ; PUSH R4

SJMP $            ; 无限循环，防止程序跑飞

END               ; 告诉编译器这是程序的结尾