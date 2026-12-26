#pragma once
#include <stdbool.h>
enum { INPUT_MAX=190, RESPONSE_MAX=640 };
void init_tutor(void);
int lessons(void);
const char *title(int number);
bool ask(const char *input, char *response);
