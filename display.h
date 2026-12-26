#pragma once
#include <stdbool.h>
void display_init(void);
bool story_button(void);
void display_begin(const char *prompt);
void display_append(const char *text);
void display_finish(void);
void display_report(void (*send)(const char *));
