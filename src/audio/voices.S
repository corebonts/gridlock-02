/* The human voices, coded once by tools/voice_bake.py and embedded in the program on every platform. The index is included only so that a new bake,
 * which always writes both files, makes the build pick this up again. */
#define VOICE(group, at, n)
#include "audio/voices_index.inc"

.section .rodata
.balign 8
.globl gVoiceOgg, gVoiceOggEnd
.hidden gVoiceOgg
.hidden gVoiceOggEnd
gVoiceOgg:
.incbin "src/audio/voices.ogg"
gVoiceOggEnd:
.byte 0

.section .note.GNU-stack,"",%progbits
