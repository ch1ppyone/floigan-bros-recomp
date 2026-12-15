#pragma once
#include <cstdint>
#include <cstring>
#include <span>

namespace floigan {
// US GLOBALS.IFF script instance. Locate it by its resource identifiers and
// relocated self/array pointers, since allocation addresses can change.
class MonthlyDLC {
    static constexpr unsigned base = 0x0c000000, flags = 0x16c, end = flags + 12*4;
    unsigned offset = 0;
    unsigned retry = 0;

    static unsigned word(const std::uint8_t* p) {
        std::uint32_t v;
        std::memcpy(&v,p,4);
        return v;
    }
    static bool matches(const std::uint8_t* p, unsigned addr) {
        return word(p)==0xd7d4db41 && word(p+4)==0x196f0a4f &&
               word(p+0x38)==addr && word(p+0x3c)==addr+flags &&
               word(p+0x40)==addr+end+8;
    }
public:
    // D01 has a 640-byte VMS header and four bytes before the 12 booleans.
    // Follow the FAT link even when the two blocks aren't contiguous.
    static unsigned original(std::span<const std::uint8_t> card, unsigned index) {
        if (card.size()!=256*512 || index>=12) return 0;
        auto half=[&](unsigned pos) { return unsigned(card[pos]) | (unsigned(card[pos+1])<<8); };
        for (unsigned pos=241*512;pos<254*512;pos+=32) {
            if (card[pos]!=0x33 || std::memcmp(card.data()+pos+4,"FLOIGAN_.D01",12)) continue;
            unsigned first=half(pos+2);
            if (first>=200 || half(pos+24)!=2) return 0;
            unsigned second=half(254*512+2*first);
            if (second>=200 || half(254*512+2*second)!=0xfffa) return 0;
            return card[second*512+132+index]==1;
        }
        return 0;
    }

    void apply(std::span<std::uint8_t> ram) {
        if (retry) { --retry; return; }
        if (!offset || !matches(ram.data()+offset,base+offset)) {
            offset=0;
            for (unsigned i=4; i+end<=ram.size(); i+=4) {
                if (matches(ram.data()+i,base+i)) { offset=i; break; }
            }
            if (!offset) { retry=3; return; }
        }
        auto* p=ram.data()+offset;
        for (unsigned i=flags;i<end;i+=4)
            if (word(p+i)>1) return;
        for (unsigned i=flags;i<end;i+=4) p[i]=1;
    }
};
}
