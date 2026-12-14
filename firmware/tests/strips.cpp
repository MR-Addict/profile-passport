// Check the exact 20-row DMA traversal against a different split and initial
// memory pattern. A framebuffer simulator alone can conceal stale strip pixels.
#include "badge.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
using Frame = std::array<uint16_t,240*320>;

// Pipe the normal build's explicit MSB-first reference to the DMA build.
// No snapshots or large temporary files. Check the whole screen retained
// across partial updates, not just the bytes of a few selected colours.
static bool compareWire;
static unsigned frames;
static void panelBytes(const Frame &screen, uint32_t ms) {
    std::array<uint8_t,240*320*2> bytes;
#ifdef CAEL_LCD_WIRE_ORDER
    assert(std::fread(bytes.data(), 1, bytes.size(), stdin) == bytes.size());
    if (std::memcmp(screen.data(), bytes.data(), bytes.size())) {
        std::fprintf(stderr, "LCD byte order mismatch at %u ms\n", ms);
        std::exit(EXIT_FAILURE);
    }
#else
    (void)ms;
    for (size_t i = 0; i < screen.size(); ++i) {
        bytes[2*i] = uint8_t(screen[i] >> 8);
        bytes[2*i+1] = uint8_t(screen[i]);
    }
    assert(std::fwrite(bytes.data(), 1, bytes.size(), stdout) == bytes.size());
#endif
    ++frames;
}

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
    static Frame device={},reference={};
    paint(device,y0,y1,20,0xffff);
    paint(reference,y0,y1,13,0);
    auto diff=std::mismatch(device.begin(),device.end(),reference.begin());
    if(diff.first!=device.end()){
        auto pos=diff.first-device.begin();
        if(failures++<8)std::fprintf(stderr,"strip mismatch t=%u x=%d y=%d [%04x / %04x]\n",
            ms,int(pos%240),int(pos/240),*diff.first,*diff.second);
    }
    if(compareWire) panelBytes(device,ms);
}
int main(int argc,char **argv){
    compareWire = argc==2 && !std::strcmp(argv[1],"--wire");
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
    for(int i=12400;i<13900;i+=100)check(i);
    check(14200);
    badge_report(status+1);
    assert(!badge_sleeping() && status[13]==0 && status[10]==68);
    // Vary sky plates, social poses, the award and paper plane, held
    // input, wind and a full fade with blended RGB565 nightfall.
    for(int h : {6, 13, 18, 22}) {
        uint32_t t = 86400u * 21000 + h * 3600;
        uint32_t base = 15000 + 20000 * h;
        char snapshot[128];
        snprintf(snapshot,sizeof snapshot,"S2,%u,0,0,%d,7,%u,10080,41,%u,0,-1,0",
                 t,h%3,t,t+3600);
        assert(badge_receive(base,snapshot));
        check(base);
        assert(badge_receive(base+1300,"E2,1"));
        for(int i=1300;i<=4500;i+=100)check(base+i);
        badge_key(base+4600,0,1);check(base+4600);check(base+5150);
        badge_key(base+5200,0,0);
        badge_sensors(80,12,-10,67);check(base+5400);check(base+7300);
        assert(badge_receive(base+7500,"P2,2,5,0"));
        for(int i=7500;i<=10500;i+=150)check(base+i);
        assert(badge_receive(base+10600,"P2,0,0,0"));
        check(base+10600);check(base+12300);
    }
    badge_key(500000,1,1);check(500000);check(500260);
    badge_key(500300,1,0);
    for(int i=0;i<=400;i+=50) check(500300+i);
    for(int i=0;i<3;++i){
        badge_key(500750+i*200,2,1);check(500750+i*200);
        badge_key(500850+i*200,2,0);check(500850+i*200);
    }
    for (int i=0; i<=8600; i+=50) check(501250+i);
    for(int i=0;i<4;i++) {
        uint32_t start=510000+2400*i;
        badge_key(start,0,1);badge_key(start+60,0,0);
        for(int j=60;j<2400;j+=70)check(start+j);
    }
    if(failures){std::fprintf(stderr,"%d inconsistent frames\n",failures);return EXIT_FAILURE;}
#ifdef CAEL_LCD_WIRE_ORDER
    if(compareWire) {
        assert(frames > 200 && std::fgetc(stdin) == EOF && !std::ferror(stdin));
        std::fprintf(stderr,"Host vs DMA RGB565, %u exact panel frames: PASS\n",frames);
    }
#else
    std::fputs("RGB565 strips, prior memory and bounds: PASS\n",stderr);
#endif
}
