// Check the exact 20-row DMA traversal against a different split and initial
// memory pattern. A framebuffer simulator alone can conceal stale strip pixels.
#include "badge.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
using Frame = std::array<uint16_t,240*320>;

static void paint(Frame &pixels,int from,int end,int height,uint16_t old) {
    std::array<uint16_t,20*240+2> stripe;
    for(int y=from;y<end;y+=height){
        int rows=std::min(height,end-y);
        stripe.fill(old);
        badge_render(stripe.data()+1,y,rows);
        assert(stripe.front()==old && stripe[1+rows*240]==old);
        std::copy_n(stripe.data()+1,rows*240,pixels.data()+240*y);
    }
}

static int failures;
static void check(uint32_t ms) {
    int y0=0,y1=320;
    bool draw=badge_tick(ms,&y0,&y1);
    if(!draw)return;
    assert(y0>=0 && y0<y1 && y1<=320);
    Frame device={},reference={};
    paint(device,y0,y1,20,0xffff);
    paint(reference,y0,y1,13,0);
    auto diff=std::mismatch(device.begin(),device.end(),reference.begin());
    if(diff.first!=device.end()){
        auto pos=diff.first-device.begin();
        if(failures++<8)std::fprintf(stderr,"strip mismatch t=%u x=%d y=%d [%04x / %04x]\n",
            ms,int(pos%240),int(pos/240),*diff.first,*diff.second);
    }
}
int main(){
    badge_init(0,0);
    check(0);
    badge_passkey(1234);check(30);
    badge_passkey(-1);badge_link(50,1);
    assert(badge_receive(50,"P2,0,0,0"));
    assert(badge_receive(50,"S2,1800000000,480,0,2,14,1800000000,10080,81,1800400000,300,47,1800013000"));
    for(int i=50;i<1500;i+=183)check(i);
    badge_key(1500,1,1);badge_key(1670,1,0);
    for(int i=1670;i<7500;i+=127)check(i);
    badge_key(7600,2,1);check(8200);
    badge_key(8250,2,0);check(8260);
    badge_key(8300,1,1);check(8900);
    badge_key(8950,1,0);check(8950);
    uint8_t status[18] = {};
    badge_report(status+1);
    assert(status[0]==0 && status[17]==0 && status[1]==0x52 && status[2]==2);
    char command[64];
    unsigned rev=status[3]+256u*status[4];
    snprintf(command,sizeof(command),"C2,1000,%u,2,3",rev);
    assert(badge_receive(9000,command));
    badge_sensors(86,0,0,0);
    check(9000);
    badge_report(status+1);
    assert(status[5]+256u*status[6]==1000 && status[7]==1 && status[8]==86);
    assert(status[9]==3 && status[10]==badge_brightness());
    assert(badge_receive(9100,"P2,2,5,0"));
    check(9100);check(12300);
    badge_report(status+1);
    assert(badge_sleeping() && status[13]==2 && !status[10]);
    assert(badge_receive(12400,"P2,0,0,0"));
    check(12400);check(14200);
    badge_report(status+1);
    assert(!badge_sleeping() && status[13]==0 && status[10]==68);
    if(failures){std::fprintf(stderr,"%d inconsistent frames\n",failures);return EXIT_FAILURE;}
    std::puts("RGB565 strips, prior memory and bounds: PASS");
}
