/* Embed the 4 unmodified TTF fonts directly into .rodata for single-file Linux builds.
 * See THIRD_PARTY_LICENSES.md for SIL OFL 1.1 (Lato) and Bitstream Vera / DejaVu notices. */

.section .rodata
.balign 8

.global gEmbFontSansBlack, gEmbFontSansBlackEnd
gEmbFontSansBlack:
.incbin "android/app/src/main/assets/fonts/sans_black.ttf"
gEmbFontSansBlackEnd:

.balign 8
.global gEmbFontSansBold, gEmbFontSansBoldEnd
gEmbFontSansBold:
.incbin "android/app/src/main/assets/fonts/sans_bold.ttf"
gEmbFontSansBoldEnd:

.balign 8
.global gEmbFontSerifBold, gEmbFontSerifBoldEnd
gEmbFontSerifBold:
.incbin "android/app/src/main/assets/fonts/serif_bold.ttf"
gEmbFontSerifBoldEnd:

.balign 8
.global gEmbFontMonoBold, gEmbFontMonoBoldEnd
gEmbFontMonoBold:
.incbin "android/app/src/main/assets/fonts/mono_bold.ttf"
gEmbFontMonoBoldEnd:

.section .note.GNU-stack,"",@progbits
