#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

// Only the 16 wire bytes go on air. The session and ticket are local queue
// metadata, including when the same command is explicitly retried.
typedef struct {
    uint8_t bytes[16];
    uint32_t session, ticket;
} BadgeReport;

typedef struct {
    BadgeReport sent;
    uint32_t at;
    bool valid;
} ReportHistory;

static inline bool report_differs(const BadgeReport *a, const BadgeReport *b) {
    return a->ticket != b->ticket || a->session != b->session ||
           memcmp(a->bytes, b->bytes, sizeof a->bytes) != 0;
}

static inline bool report_due(const ReportHistory *h, const BadgeReport *next, uint32_t now) {
    if (!h->valid || now - h->at >= 10000) return true;
    const BadgeReport *last = &h->sent;
    if (last->ticket != next->ticket || last->session != next->session) return true;
    // Brightness is byte 9. Never coalesce phase, setting, command or battery changes.
    if (memcmp(last->bytes, next->bytes, 9) || memcmp(last->bytes + 10, next->bytes + 10, 6))
        return true;
    bool animating = next->bytes[12] == 1 || next->bytes[12] == 3;
    return last->bytes[9] != next->bytes[9] && (!animating || now - h->at >= 150);
}

static inline void report_for_read(BadgeReport *r, uint32_t session) {
    // A reconnect may read before the UI task has observed disconnection.
    if (r->session != session) memset(r->bytes + 4, 0, 3);
}
