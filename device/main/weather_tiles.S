// Read-only, flash-mapped RGB565 tiles. The generic image uses the vector fallback.
.section .rodata.skydar_weather,"a",@progbits
.balign 4
.global skydar_weather
skydar_weather:
.ascii "SKYDAR_WX_SLOT07"
.space 915200
