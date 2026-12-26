#include "tutor.h"
#include "display.h"
#include "esp_timer.h"
#include "driver/usb_serial_jtag.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void send(const char *s) {
    if(usb_serial_jtag_is_connected()) usb_serial_jtag_write_bytes(s,strlen(s),pdMS_TO_TICKS(100));
}

static const char help[]="\r\nMecatronică | 64 de teme | ESP32-C3\r\n"
    "Ce este un encoder?  /  Dă-mi un exemplu de PWM\r\n"
    ":teme = lista   :ajutor = comenzi   :repetă = reafișare\r\n"
    "Un număr cere definiția. BOOT alternează definiția și exemplul.\r\n";

void app_main(void) {
    usb_serial_jtag_driver_config_t usb={.tx_buffer_size=2048,.rx_buffer_size=512};
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
    init_tutor();
    display_init();
    send(help);
    send("> ");
    static char input[INPUT_MAX+1],answer[RESPONSE_MAX];
    bool cr=false,overflow=false;
    int n=0,next=0;
    int64_t change=0;
    while(1) {
        if(change && esp_timer_get_time()>=change)
            change=display_next()?esp_timer_get_time()+4800000:0;
        char c;
        if(usb_serial_jtag_read_bytes(&c,1,pdMS_TO_TICKS(30))!=1) {
            if(!button()) continue;
            snprintf(input,sizeof input,"%s%s",next%2?"Exemplu de ":"Ce este ",title(next/2));
            next=(next+1)%(2*lessons());
            n=strlen(input);
            overflow=false;
            cr=false;
            send(input);
            c='\r';
        }
        bool ignore=cr && c=='\n';
        cr=c=='\r';
        if(ignore) continue;
        if(c==8 || c==127) {
            if(n) {
                while(--n>0 && ((unsigned char)input[n]&0xc0)==0x80) {}
                send("\b \b");
            }
        } else if(c==3 || c==27) {
            n=0;overflow=false;send("\r\n> ");
        } else if(c=='\r'||c=='\n') {
            input[n]=0;
            send("\r\n");
            if(overflow) send("Întrebare prea lungă.\r\n");
            else if(!strcmp(input,":teme")) {
                for(int j=0;j<lessons();j++) {
                    char row[88];snprintf(row,sizeof row,"%d. %s\r\n",j+1,title(j));send(row);
                }
            } else if(!strcmp(input,":repeta") || !strcmp(input,":repetă")) {
                if(answer[0]) { display_begin(answer);send(answer);send("\r\n");change=esp_timer_get_time()+4800000; }
            } else if(!n || input[0]==':') send(help);
            else {
                char *end;
                long id=strtol(input,&end,10);
                if(!*end && id>0 && id<=lessons()) {
                    snprintf(input,sizeof input,"Ce este %s",title(id-1));
                    next=(id-1)*2+1;
                }
                display_begin(input);
                vTaskDelay(pdMS_TO_TICKS(500));
                ask(input,answer);
                send(answer);send("\r\n");
                display_begin(answer);
                change=esp_timer_get_time()+4800000;
            }
            n=0;overflow=false;send("> ");
        } else if((unsigned char)c>=32) {
            if(n<INPUT_MAX) { input[n++]=c;send((char[]){c,0}); }
            else overflow=true;
        }
    }
}
