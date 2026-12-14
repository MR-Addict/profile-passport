#include "line.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int feed(LineReader *in, const char *s) {
    int delivered = 0;
    for (; *s; ++s) delivered += line_push(in, *s);
    return delivered;
}
int main(void) {
    LineReader input = {0};
    assert(!feed(&input, "\nS2,"));
    assert(feed(&input, "25,2\n") == 1);
    assert(!strcmp(input.value, "S2,25,2"));
    assert(feed(&input, "E2,1\nE2,2\n") == 2);
    assert(!strcmp(input.value, "E2,2"));
    assert(!feed(&input, "P2,2,3,"));
    assert(feed(&input, "0\nS2,25,2\nP2,2,3,0\n") == 3);
    assert(!strcmp(input.value, "P2,2,3,0"));
    assert(!feed(&input, "C2,65535,65535,"));
    assert(feed(&input, "5,30\n") == 1 && !strcmp(input.value, "C2,65535,65535,5,30"));
    assert(!feed(&input, "E2,"));
    input = (LineReader){0}; // reconnect
    assert(feed(&input, "1\n") == 1 && !strcmp(input.value, "1"));
    assert(!feed(&input, "E2,"));
    assert(!line_push(&input, 0));
    assert(!feed(&input, "1\n"));
    for (int i = 0; i < 191; ++i) assert(!line_push(&input,'a'));
    assert(line_push(&input,'\n') && strlen(input.value) == 191);
    for (int i = 0; i < 192; ++i) assert(!line_push(&input,'a'));
    assert(!feed(&input, "E2,4\n"));
    assert(feed(&input, "E2,3\n") == 1);
    assert(!strcmp(input.value,"E2,3"));
    puts("BLE stream fragmentation, bounds and reconnect: PASS");
}
