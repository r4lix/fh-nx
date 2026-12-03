/* The port's scripts (host/js/env.js, boot.js) built into the NRO, so the release is the .nro alone. Each is followed by a
   NUL. main.c runs these unless sdmc:/switch/fh-nx/js/use_sd_js exists (development: the scripts on the SD card). */
    .section .rodata.fh_js, "a"
    .balign 16
    .global fh_env_js, fh_env_js_end, fh_boot_js, fh_boot_js_end
fh_env_js:
    .incbin "js/env.js"
fh_env_js_end:
    .byte 0
    .balign 16
fh_boot_js:
    .incbin "js/boot.js"
fh_boot_js_end:
    .byte 0
