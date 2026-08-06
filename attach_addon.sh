set -e
gcc -m32 -ffreestanding -fno-pic -fno-stack-protector -fno-builtin -nostdlib -O1 -c "$1" -o myaddon.o
ld -m elf_i386 -T addon.ld -nostdlib -o myaddon.elf myaddon.o
objcopy -O binary myaddon.elf myaddon.bin
dd if=myaddon.bin of=tuffos.img bs=512 seek=2048 conv=notrunc
