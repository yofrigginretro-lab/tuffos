.code32
.global _start
.extern kernel_main
_start:
mov $0x9F000,%esp
call kernel_main
cli
1: hlt
jmp 1b

.global idt_flush
idt_flush:
mov 4(%esp),%eax
lidt (%eax)
ret

.macro ISR_NOERR num
.global isr\num
isr\num:
cli
push $0
push $\num
jmp isr_common
.endm

.macro ISR_ERR num
.global isr\num
isr\num:
cli
push $\num
jmp isr_common
.endm

ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR   8
ISR_NOERR 9
ISR_ERR   10
ISR_ERR   11
ISR_ERR   12
ISR_ERR   13
ISR_ERR   14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR   17
ISR_NOERR 18

.extern isr_handler
isr_common:
pusha
mov %ds,%ax
push %eax
mov $0x10,%ax
mov %ax,%ds
mov %ax,%es
mov %ax,%fs
mov %ax,%gs
call isr_handler
pop %eax
mov %ax,%ds
mov %ax,%es
mov %ax,%fs
mov %ax,%gs
popa
add $8,%esp
iret
