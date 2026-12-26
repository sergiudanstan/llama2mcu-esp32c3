#include <assert.h>
#include "display.c"

static void save(const char *file) {
    FILE *f=fopen(file,"wb");
    assert(f);
    fprintf(f,"P6\n160 160\n255\n");
    for (int y=0;y<SIZE;y++) for (int x=0;x<SIZE;x++) {
        int p=__builtin_bswap16(preview[y][x]);
        int r=(x-80)*(x-80)+(y-80)*(y-80);
        if (p!=__builtin_bswap16(pack(BG)) && p!=__builtin_bswap16(pack(EDGE))) assert(r<76*76);
        if (r>80*80) p=0;
        fputc((p>>11)*255/31,f); fputc(((p>>5)&63)*255/63,f); fputc((p&31)*255/31,f);
    }
    assert(!fclose(f));
}

int main(int argc,char **argv) {
    display_init();
    save("build/home.ppm");
    display_begin("Once upon a time");
    display_append(", there was a little girl named Lily.");
    save("build/live.ppm");
    display_append(" She loved to play outside in the sunshine. One day, she went to the park with her mommy.");
    display_finish();
    save("build/page.ppm");
    for (int i=0;i<rows;i++) puts(lines[i]);
    assert(rows==5 && !strcmp(lines[rows-1],"mommy."));
    display_begin("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    display_append(" The  quick brown fox.\r\n\xff~");
    assert(rows<=LINES);
    int limit=argc==1?TEXT_WIDTH:atoi(argv[1]);
    for (int i=0;i<rows;i++) assert(width(lines[i])<=limit);
    display_begin("New story!");
    assert(rows==1 && !strcmp(lines[0],"New story!"));
}
