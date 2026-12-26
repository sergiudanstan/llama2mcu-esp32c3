#include "language.h"
#include "display.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "font.h"
enum { SIZE = 160, STRIP = 16, LINES = 5, TEXT_WIDTH = 114 };
static _Alignas(4) uint16_t pixels[STRIP][SIZE];
static int top;
static unsigned frames;
static bool done;
static char text[768];
static const char *page;
static char lines[LINES][48];
static int rows;

#ifdef ESP_PLATFORM
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "panel_init.h"

enum { DC = 4, CS = 5, CLK = 6, MOSI = 7, RESET = 8, BOOT = 9 };
static spi_device_handle_t spi;

static void tx(bool data, const void *buf, size_t len) {
    spi_transaction_t t = {.length = len * 8, .tx_buffer = buf};
    if (len <= sizeof t.tx_data) {
        t.flags = SPI_TRANS_USE_TXDATA;
        memcpy(t.tx_data, buf, len);
    }
    gpio_set_level(DC, data);
    ESP_ERROR_CHECK(spi_device_polling_transmit(spi, &t));
}

static void command(uint8_t cmd, const uint8_t *data, size_t len) {
    tx(false, &cmd, 1);
    if (len) tx(true, data, len);
}

static void hardware_init(void) {
    gpio_config_t outputs = {.pin_bit_mask = (1ULL<<DC)|(1ULL<<CS)|(1ULL<<RESET), .mode=GPIO_MODE_OUTPUT};
    gpio_config_t button = {.pin_bit_mask = 1ULL<<BOOT, .mode=GPIO_MODE_INPUT, .pull_up_en=GPIO_PULLUP_ENABLE};
    ESP_ERROR_CHECK(gpio_config(&outputs));
    ESP_ERROR_CHECK(gpio_config(&button));
    gpio_set_level(CS, 1);
    spi_bus_config_t bus = {.mosi_io_num=MOSI, .miso_io_num=-1, .sclk_io_num=CLK,
        .quadwp_io_num=-1, .quadhd_io_num=-1, .max_transfer_sz=sizeof pixels};
    spi_device_interface_config_t dev = {.clock_speed_hz=20000000, .mode=0, .spics_io_num=-1, .queue_size=1};
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &spi));
    for (int i=0; i<3; ++i) {
        gpio_set_level(RESET, i != 1);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    for (size_t i=0; i<sizeof startup;) {
        uint8_t cmd=startup[i++], len=startup[i++];
        if (cmd==0xff) {
            vTaskDelay(pdMS_TO_TICKS(len));
        } else {
            gpio_set_level(CS, 0);
            command(cmd, startup+i, len);
            gpio_set_level(CS, 1);
            i+=len;
        }
    }
}

bool button(void) {
    if (gpio_get_level(BOOT)) return false;
    vTaskDelay(pdMS_TO_TICKS(25));
    if (gpio_get_level(BOOT)) return false;
    while (!gpio_get_level(BOOT)) vTaskDelay(pdMS_TO_TICKS(10));
    return true;
}

static void flush_strip(void) {
    if (!top) {
        const uint8_t span[] = {0, 0, 0, SIZE-1};
        gpio_set_level(CS, 0);
        command(0x2a,span,4);
        command(0x2b,span,4);
        command(0x2c,NULL,0);
    }
    tx(true, pixels, sizeof pixels);
    if (top + STRIP == SIZE) gpio_set_level(CS, 1);
}
#else
static void hardware_init(void) {}
static uint16_t preview[SIZE][SIZE];
static void flush_strip(void) { memcpy(preview[top], pixels, sizeof pixels); }
#endif

// Colours in RGB. The panel takes big-endian RGB565.
enum { BG=0x07192b, WHITE=0xf5f6eb, MINT=0x57e6cc, GOLD=0xffce73, EDGE=0x20606b };
static uint16_t pack(unsigned c) {
    return __builtin_bswap16(((c>>8)&0xf800) | ((c>>5)&0x7e0) | ((c>>3)&31));
}

static void dot(int x, int y, unsigned color) {
    if ((unsigned)(y-top)<STRIP && (unsigned)x<SIZE) pixels[y-top][x]=pack(color);
}

static int width(const char *s) {
    int w=0;
    for (;*s;s++) w+=glyphs[(unsigned char)*s-32].advance;
    return w;
}

static void centered(const char *s, int baseline, unsigned ink) {
    if (baseline+5<top || baseline-16>=top+STRIP) return;
    int x=(SIZE-width(s))/2;
    for (;*s;s++) {
        const __typeof__(*glyphs) *g=&glyphs[(unsigned char)*s-32];
        for (int y=0;y<g->h;y++) {
            int row=baseline+g->y+y;
            if ((unsigned)(row-top)>=STRIP) continue;
            for (int i=0;i<g->w;i++) {
                int a=g->data[y*g->w+i];
                if (!a) continue;
                unsigned c=0;
                for (int shift=0;shift<=16;shift+=8)
                    c|=((((ink>>shift)&255)*a+((BG>>shift)&255)*(255-a))/255)<<shift;
                dot(x+g->x+i,row,c);
            }
        }
        x+=g->advance;
    }
}

static void book(int y) {
    for (int side=-1;side<=1;side+=2)
        for (int dx=0;dx<=11;dx++) {
            int x=80+side*dx;
            int rise=(dx<3?2:dx<6?1:0);
            for (int dy=0;dy<13;dy++)
                if (dy<2 || dy>=11 || dx==0 || dx>=10) dot(x,y+dy+rise,GOLD);
        }
}

// Fit one page to the circular face without splitting ordinary words.
static void wrap(void) {
    rows=0;
    const char *s=page;
    while (*s && rows<LINES) {
        while (*s==' ') s++;
        if (!*s) break;
        int n=0, space=-1, w=0;
        while (s[n] && n<(int)sizeof lines[0]-1) {
            if (s[n]==' ') space=n;
            w+=glyphs[(unsigned char)s[n]-32].advance;
            if (w>TEXT_WIDTH) break;
            n++;
        }
        if (s[n] && space>0) n=space;
        memcpy(lines[rows],s,n);
        lines[rows++][n]=0;
        s+=n;
    }
    while (*s==' ') s++;
    page=s;
    done=!*page;
}

static void render(void) {
    wrap();
    for (top=0;top<SIZE;top+=STRIP) {
        for (int y=0;y<STRIP;y++) for (int x=0;x<SIZE;x++) {
            int dx=x-80,dy=top+y-80,r2=dx*dx+dy*dy;
            pixels[y][x]=pack(r2>=76*76 && r2<78*78 ? EDGE : BG);
        }
        if (!rows) {
            book(23);
            centered(LCD_TITLE,64,WHITE);
            for (int x=57;x<104;x++) dot(x,76,EDGE);
            centered(LCD_BUTTON,100,MINT);
            centered(LCD_USB,120,WHITE);
        } else {
            book(13);
            for (int i=0;i<rows;i++)
                centered(lines[i],85+(2*i-rows+1)*19/2,i==rows-1?MINT:WHITE);
            if (done) {
                for (int dx=-6;dx<=6;dx++) for (int j=0;j<3;j++)
                    dot(80+dx,141-abs(dx+2)+j,GOLD);
            } else {
                for (int i=0;i<3;i++) for (int x=-2;x<=2;x++) for (int y=-2;y<=2;y++)
                    if (x*x+y*y<=4) dot(72+i*8+x,139+y,i==(int)(frames%3)?GOLD:EDGE);
            }
        }
        flush_strip();
    }
    frames++;
}

void display_init(void) {
    hardware_init();
    page=text;
    render();
}

static unsigned char glyph(const unsigned char **p) {
    unsigned c=*(*p)++;
    if (c>=32 && c<127) return c;
    if (c>=0xc2 && c<=0xdf && **p>=128 && **p<192) {
        static const uint16_t ro[]={0xc483,0xc3a2,0xc3ae,0xc899,0xc89b,0xc482,0xc382,
                                    0xc38e,0xc898,0xc89a,0xc397,0xc2b7,0xc2ab,0xc2bb};
        c=c*256+*(*p)++;
        for (size_t i=0;i<sizeof ro/sizeof *ro;i++) if (c==ro[i]) return 127+i;
    }
    return ' ';
}

void display_begin(const char *message) {
    const unsigned char *src=(const unsigned char *)message;
    size_t n=0;
    while (*src && n<sizeof text-1) text[n++]=glyph(&src);
    text[n]=0;
    page=text;
    render();
}

bool display_next(void) {
    if (done) return false;
    render();
    return true;
}
