/* franges FACE [CHARSET]: GetFontUnicodeRanges and glyph indices of a font */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
int main( int argc, char **argv )
{
    HDC dc = CreateCompatibleDC( 0 ); char face[64]; GLYPHSET *gs; DWORD i, size; WORD gi[2]; WCHAR s[2] = {'S', 0xf053}; TEXTMETRICA tm;
    HFONT f = CreateFontA( -21, 0, 0, 0, 400, 0, 0, 0, argc > 2 ? atoi( argv[2] ) : 1, 0, 0, 0, 0, argv[1] );
    SelectObject( dc, f ); GetTextFaceA( dc, 64, face ); GetTextMetricsA( dc, &tm );
    size = GetFontUnicodeRanges( dc, NULL ); gs = malloc( size ); GetFontUnicodeRanges( dc, gs );
    printf( "%s -> %s charset %d first %x last %x default %x break %x; accel %lx glyphs %lu ranges %lu:", argv[1], face, tm.tmCharSet, tm.tmFirstChar, tm.tmLastChar, tm.tmDefaultChar, tm.tmBreakChar, gs->flAccel, gs->cGlyphsSupported, gs->cRanges );
    for (i = 0; i < gs->cRanges && i < 12; i++) printf( " %x+%u", gs->ranges[i].wcLow, gs->ranges[i].cGlyphs );
    GetGlyphIndicesW( dc, s, 2, gi, GGI_MARK_NONEXISTING_GLYPHS ); printf( " | glyph of 0053 %04x, f053 %04x\n", gi[0], gi[1] );
    return 0;
}
