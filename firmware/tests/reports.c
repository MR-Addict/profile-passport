#include "report.h"
#include "gauge.h"
#include <assert.h>
#include <stdio.h>

static void notifications(void) {
    BadgeReport next = { .bytes = {0x52, 2, 1, 0, 255, 3, 1, 80, 4, 42, 0, 3, 1, 10, 0, 0} };
    ReportHistory h = {0};
    assert(sizeof(next.bytes) == 16 && report_due(&h, &next, 0));
    h = (ReportHistory){ .sent = next, .valid = true, .at = 1000 };
    assert(!report_due(&h, &next, 10999));
    assert(report_due(&h, &next, 11000));
    next.bytes[9] = 35;
    assert(!report_due(&h, &next, 1149));
    assert(report_due(&h, &next, 1150));
    // During a fade every other field, including the command and the phase,
    // must still be delivered immediately.
    for (int i = 2; i < 16; ++i) {
        if (i == 9) continue;
        BadgeReport urgent = next;
        urgent.bytes[i] ^= 1;
        assert(report_differs(&h.sent, &urgent));
        assert(report_due(&h, &urgent, 1001));
    }
    next = h.sent;
    next.ticket++;
    assert(report_due(&h, &next, 1000));
    next = h.sent;
    h.at = UINT32_MAX - 99;
    assert(!report_due(&h, &next, 9899) && report_due(&h, &next, 9900));
    report_for_read(&next, 0);
    assert(!report_differs(&next, &h.sent));
    report_for_read(&next, 1);
    assert(!next.bytes[4] && !next.bytes[5] && !next.bytes[6]);
    assert(next.bytes[2] == 1 && next.bytes[7] == 80);
    next = h.sent;
    ++next.session;
    assert(report_due(&h, &next, h.at));
    h.valid = false;
    assert(report_due(&h, &h.sent, h.at));
}

static void battery(void) {
    bool ready = false;
    assert(gauge_percent(&ready, 0, 4100, 0) == -1 && !ready);
    assert(gauge_percent(&ready, 1000, 0, 95) == -1 && !ready);
    assert(gauge_percent(&ready, 2000, 4100, 96) == 96 && ready);
    assert(gauge_percent(&ready, 31000, 3700, 0) == 0);
    ready = false;
    assert(gauge_percent(&ready, 0, 3400, 0) == 0 && ready);
    ready = false;
    assert(gauge_percent(&ready, 30000, 4100, 0) == 0 && ready);
    assert(gauge_percent(&ready, 60000, 4100, 255) == -1);
}

int main(void) {
    notifications();
    battery();
    puts("V2 report scheduling, session isolation and battery startup: PASS");
}
