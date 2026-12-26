#include <stdio.h>
#include <string.h>
#include "llama.h"
#include "text.h"
#include "display.h"

#ifdef ESP_PLATFORM
#include "driver/usb_serial_jtag.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_system.h"
#include "freertos/task.h"

static void send_text(const char *s) {
    usb_serial_jtag_write_bytes(s, strlen(s), pdMS_TO_TICKS(100));
}

static bool interrupted(void) {
    vTaskDelay(1);
    char c;
    while (usb_serial_jtag_read_bytes(&c, 1, 0) > 0) {
        if (c == 3 || c == 27) return true;
    }
    return false;
}
#else
#include <stdbool.h>
static void send_text(const char *s) { fputs(s, stdout); }
static bool interrupted(void) { return false; }
#endif

static _Alignas(4) unsigned char cache[LLAMA_KV_BYTES];
static const char start[] = "Once upon a time";
enum { TEST_LEN = 32, INPUT_MAX = 96 };

static void generate(const char *prompt, bool test, uint64_t seed) {
    int ids[INPUT_MAX + 2], results[TEST_LEN];
    int count = text_encode(prompt, ids, INPUT_MAX + 2);
    if (count < 1 || count > LLAMA_CTX - TEST_LEN) {
        send_text("Try a shorter prompt.\r\n");
        return;
    }
    int token = ids[0], n = 0;
    send_text(prompt);
    display_begin(prompt);
#ifdef ESP_PLATFORM
    int64_t since = 0;
#endif
    for (int pos = 0; pos < LLAMA_CTX; ++pos) {
        if (interrupted()) break;
#ifdef ESP_PLATFORM
        if (pos == count - 1) since = esp_timer_get_time();
#endif
        float *logits = llama_forward(token, pos);
        if (pos + 1 < count) {
            token = ids[pos + 1];
            continue;
        }
        int next = test ? sample_argmax(logits, VOCAB_SIZE) :
                          sample_topp(logits, VOCAB_SIZE, 0.85f, 0.9f, &seed);
        if (TOKEN_IS_END(next)) break;
        const char *part = text_decode(token, next);
        send_text(part);
        display_append(part);
        token = next;
        if (test) results[n] = next;
        n++;
        if (test && n == TEST_LEN) break;
        if (!test && n >= 64 && strpbrk(part, ".!?")) break;
    }
    char line[120];
#ifdef ESP_PLATFORM
    int64_t us = esp_timer_get_time() - since;
    if (n && us > 0) {
        snprintf(line, sizeof line, "\r\n[%d generated tokens in %lld ms | %.2f tok/s | %lu bytes free]\r\n",
                 n, (long long)(us / 1000), n * 1000000.0 / us, (unsigned long)esp_get_free_heap_size());
        send_text(line);
    }
#endif
    display_finish();
    if (test) {
        send_text("\r\nIDs");
        for (int i = 0; i < n; ++i) {
            snprintf(line, sizeof line, " %d", results[i]);
            send_text(line);
        }
    }
    send_text("\r\n");
}

#ifdef ESP_PLATFORM
static const char banner[] =
    "\r\nllama2mcu | ESP32-C3 | TinyStories 2.8M | 4-bit | 128 tokens\r\n"
    "Type a story starter, or press Enter for a new story.\r\n"
    "Press BOOT to start on the LCD. :screen shows the current LCD lines.\r\n"
    "Esc stops generation. :test runs a benchmark. :help shows this menu.\r\n";

void app_main(void) {
    usb_serial_jtag_driver_config_t usb = { .tx_buffer_size = 1024, .rx_buffer_size = 256 };
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
    llama_init(cache);
    display_init();
    send_text(banner);
    send_text("> ");
    char input[INPUT_MAX + 1], ch;
    int len = 0;
    bool cr = false;
    while (1) {
        if (usb_serial_jtag_read_bytes(&ch, 1, pdMS_TO_TICKS(20)) != 1) {
            if (!story_button()) continue;
            ch = '\r';
        }
        bool ignore = cr && ch == '\n';
        cr = ch == '\r';
        if (ignore) continue;
        if (ch == '\r' || ch == '\n') {
            input[len] = 0;
            send_text("\r\n");
            if (!strcmp(input, ":help")) send_text(banner);
            else if (!strcmp(input, ":screen")) display_report(send_text);
            else if (!strcmp(input, ":test")) generate(start, true, 1);
            else generate(len ? input : start, false, ((uint64_t)esp_random() << 32) | esp_random() | 1);
            len = 0;
            send_text("> ");
        } else if (ch == 8 || ch == 127) {
            if (len) { --len; send_text("\b \b"); }
        } else if (ch == 3 || ch == 27) {
            len = 0;
            send_text("\r\n> ");
        } else if (ch >= ' ' && ch <= '~' && len < INPUT_MAX) {
            input[len++] = ch;
            send_text((char[]){ch,0});
        }
    }
}
#else
int main(void) {
    llama_init(cache);
    generate(start, true, 1);
    return 0;
}
#endif
