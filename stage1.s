.code16
.global _start
_start:
cli
xor %ax,%ax
mov %ax,%ds
mov %ax,%es
mov %ax,%ss
mov $0x7c00,%sp
sti
mov %dl,(0x0500)
mov $dap1,%si
mov $0x42,%ah
int $0x13
jc disk_error
ljmp $0x0000,$0x7e00

disk_error:
mov $err_msg,%si
pstr:
lodsb
or %al,%al
jz halt
mov $0x0e,%ah
xor %bx,%bx
int $0x10
jmp pstr
halt:
hlt
jmp halt

.align 4
dap1:
.byte 0x10
.byte 0
.word 16
.word 0x7e00
.word 0x0000
.long 1
.long 0

err_msg:
.asciz "Skif! Stage2 Read Failed."

.fill 510-(.-_start),1,0
.word 0xaa55
