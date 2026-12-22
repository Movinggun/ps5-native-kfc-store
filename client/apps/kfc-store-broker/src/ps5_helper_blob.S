.section .rodata
.balign 16
.global kfc_broker_helper_elf
.global kfc_broker_helper_elf_end
kfc_broker_helper_elf:
.incbin "apps/kfc-shop/native/http-installer-helper/build/kfc-http-installer.elf"
kfc_broker_helper_elf_end:
