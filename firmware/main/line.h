#pragma once
#include <stdbool.h>
#include <stdint.h>

// One untrusted byte stream per physical BLE connection. After overflow or a
// control byte, ignore everything through LF so a suffix cannot be a new packet.
typedef struct {
    char value[192];
    unsigned used;
    bool discard;
} LineReader;

static inline bool line_push(LineReader *line, uint8_t c) {
    if (c == '\n') {
        bool ready = !line->discard && line->used != 0;
        line->value[line->used] = 0;
        line->used = 0;
        line->discard = false;
        return ready;
    }
    if (c < 32 || c > 126 || line->used == sizeof(line->value) - 1)
        line->discard = true;
    if (!line->discard) line->value[line->used++] = (char)c;
    return false;
}
