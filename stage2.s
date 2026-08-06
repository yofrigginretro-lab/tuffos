.code16
.global _start
_start:
mov $msg_ok,%si
call print_str

mov $dap2,%si
mov $0x42,%ah
mov (0x0500),%dl
int $0x13
jc disk_error

in $0x92,%al
or $2,%al
out %al,$0x92

cli
lgdt gdt_descriptor
mov %cr0,%eax
or $1,%eax
mov %eax,%cr0
ljmp $0x08,$pm_entry

disk_error:
mov $err_msg,%si
call print_str
1: hlt
jmp 1b

print_str:
lodsb
or %al,%al
jz pdone
mov $0x0e,%ah
xor %bx,%bx
int $0x10
jmp print_str
pdone:
ret

.align 4
gdt_start:
.quad 0
.word 0xffff
.word 0x0000
.byte 0x00
.byte 0x9a
.byte 0xcf
.byte 0x00
.word 0xffff
.word 0x0000
.byte 0x00
.byte 0x92
.byte 0xcf
.byte 0x00
gdt_end:

gdt_descriptor:
.word gdt_end-gdt_start-1
.long gdt_start

.align 4
dap2:
.byte 0x10
.byte 0
.word 64
.word 0x0000
.word 0x1000
.long 17
.long 0

msg_ok:
.asciz "Toes Booting. Loading Kernel."
err_msg:
.asciz "Skif! Kernel Read Failed."

.code32
pm_entry:
mov $0x10,%ax
mov %ax,%ds
mov %ax,%es
mov %ax,%ss
mov %ax,%fs
mov %ax,%gs
mov $0x90000,%esp

mov $0x10000,%esi
mov $0x100000,%edi
mov $(64*512/4),%ecx
rep movsl

ljmp $0x08,$0x100000
