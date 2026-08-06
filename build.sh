set -e
as --32 stage1.s -o stage1.o
ld -m elf_i386 --oformat binary -Ttext 0x7c00 -o stage1.bin stage1.o
as --32 stage2.s -o stage2.o
ld -m elf_i386 --oformat binary -Ttext 0x7e00 -o stage2.bin stage2.o
as --32 kstart.s -o kstart.o
gcc -m32 -ffreestanding -fno-pic -fno-stack-protector -fno-builtin -nostdlib -O1 -c kernel.c -o kernel.o
ld -m elf_i386 -T kernel.ld -nostdlib -o kernel.elf kstart.o kernel.o
objcopy -O binary kernel.elf kernel.bin
gcc -m32 -ffreestanding -fno-pic -fno-stack-protector -fno-builtin -nostdlib -O1 -c addon1.c -o addon1.o
ld -m elf_i386 -T addon.ld -nostdlib -o addon1.elf addon1.o
objcopy -O binary addon1.elf addon1.bin
dd if=/dev/zero of=tuffos.img bs=1M count=4
dd if=stage1.bin of=tuffos.img bs=512 seek=0 conv=notrunc
dd if=stage2.bin of=tuffos.img bs=512 seek=1 conv=notrunc
dd if=kernel.bin of=tuffos.img bs=512 seek=17 conv=notrunc
dd if=addon1.bin of=tuffos.img bs=512 seek=2048 conv=notrunc
