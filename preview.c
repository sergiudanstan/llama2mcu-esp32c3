#include <assert.h>
#include "display.c"
static int shots;
static void check_frame(const char *file) {
    FILE *f=file?fopen(file,"wb"):NULL;
    if(file){ assert(f); fprintf(f,"P6\n160 160\n255\n"); }
    for(int y=0;y<SIZE;y++)for(int x=0;x<SIZE;x++){
        uint16_t pixel=preview[y][x];
        int r=(x-80)*(x-80)+(y-80)*(y-80);
        if(pixel!=pack(BG) && pixel!=pack(EDGE)) assert(r<76*76);
        if(f) {
            unsigned p=r>80*80?0:__builtin_bswap16(pixel);
            fputc((p>>11)*255/31,f);fputc(((p>>5)&63)*255/63,f);fputc((p&31)*255/31,f);
        }
    }
    if(f) assert(!fclose(f));
    shots++;
}
int main(int argc,char **argv) {
    int limit=argc>1?atoi(argv[1]):TEXT_WIDTH;
    display_init();check_frame("build/home.ppm");
    char in[768];
    int count=0;
    while(fgets(in,sizeof in,stdin)) {
        in[strcspn(in,"\r\n")]=0;
        display_begin(in);
        int part=0;size_t visible=0;
        do {
            assert(rows && rows<=5);
            for(int i=0;i<rows;i++){
                assert(width(lines[i])<=limit);
                for(const char *p=lines[i];*p;p++)visible+=*p!=' ';
            }
            char file[80];
            snprintf(file,sizeof file,"build/pid%d.ppm",part);
            check_frame(count==44?file:NULL);
            ++part;
            assert(part<20);
        }while(display_next());
        size_t expected=0;
        for(const unsigned char *s=(const unsigned char*)in;*s;s++)if(*s!=' ' && (*s&192)!=128)expected++;
        assert(expected==visible);
        count++;
    }
    assert(count==128);
    printf("%d answers, %d frames incl. home, every non-space glyph accounted for\n",count,shots);
}
