.globl _start

.data

skibidi:
        .asciz "hello world\n"
len:
        .quad . - skibidi
        
.text

_start:
        movq  $1, %rax
        movq  $1, %rdi
        movq  $skibidi, %rsi
        movq  len, %rdx
        syscall

        movq $60, %rax
        movq  $0, %rdi
        syscall
