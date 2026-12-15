#include "../src/monthly_dlc.h"
#include <cassert>
#include <vector>

int main() {
    floigan::MonthlyDLC dlc;
    std::vector<std::uint8_t> ram(0x800);
    auto put = [&](unsigned index, std::uint32_t val) { std::memcpy(&ram[index], &val, 4); };
    const unsigned start = 0x100;
    put(start,0xd7d4db41);
    put(start+4,0x196f0a4f);
    put(start+0x38,0xc000100);
    put(start+0x3c,0xc00026c);
    auto before = ram;
    dlc.apply(ram);
    assert(ram==before);
    put(start+0x40,0xc0002a4);
    before = ram;
    for (int i=0;i<4;i++) dlc.apply(ram);
    for (unsigned i=0;i<12;i++) before[start+0x16c+i*4]=1;
    assert(ram==before);
    put(start,0);
    put(start+0x16c,0);
    before=ram;
    dlc.apply(ram);
    assert(ram==before);

    std::vector<std::uint8_t> card(131072);
    const int entry=253*512, fat=254*512;
    card[entry]=0x33;
    std::memcpy(&card[entry+4],"FLOIGAN_.D01",12);
    card[entry+2]=199;
    card[entry+24]=2;
    card[fat+398]=91;
    card[fat+182]=0xfa;
    card[fat+183]=0xff;
    for (unsigned i=0;i<12;i++) card[91*512+132+i]=i%2;
    for (unsigned i=0;i<12;i++) assert(dlc.original(card,i)==i%2);
    card[fat+398]=255;
    assert(!dlc.original(card,1));
    assert(!dlc.original({},1));
}
