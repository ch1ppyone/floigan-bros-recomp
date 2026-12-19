#pragma once

#include "save_art.h"
#include "dream/runtime/host_ext.h"

namespace floigan {
struct SavePicker {
    bool enabled = false, interactive = false;
    bool visible = false, held = true, failed = false;
    unsigned ticks = 0;
    std::size_t selected = 0;

    static std::string label(const char* english, const char* russian) {
#ifdef FLOIGAN_RU_FONT
        (void)english;
        // Cyrillic uses the same slots as localization/ru.py.
        constexpr std::string_view slots="abcdefghijklmnopqrstuvwxyz[]^~{}|";
        std::string result;
        for (auto p=reinterpret_cast<const unsigned char*>(russian); *p; ++p) {
            unsigned c=*p;
            if ((c==0xd0 || c==0xd1) && p[1]) {
                c=((c&31)<<6)|( *++p&63 );
                if (c>=0x430 && c<=0x44f) c-=32;
                result+=c>=0x410 && c<=0x42f ? slots[c-0x410] :
                        (c==0x401 || c==0x451 ? '|' : '?');
            } else if (c>=32 && c<127) result+=char(c>='a' && c<='z'?c-32:c);
            else if ((c&0xc0)!=0x80) result+='?';
        }
        return result;
#else
        (void)russian;
        return english;
#endif
    }

    void draw(SaveArt art) const {
        const auto& files=dream::host::host_controls().save_names;
        constexpr unsigned yellow=0xffffff3f;
        art.text(label("Select Save File","Выбор файла"),320,20,190,1,yellow);
        art.sprite(false,157,226,194);
        art.text(label("Local Storage","Хранилище"),157,325,197,1.05f,yellow);
        auto first=selected/3*3;
        const auto rows=std::min(std::size_t(3),files.size()-first);
        for (auto i=first;i<first+rows;++i) {
            float y=246.f+(float(i-first)-float(rows-1)/2)*96;
            bool active=i==selected;
            art.sprite(true,313,y,active?88:66,active?0xffffffff:0xaaffffff);
            std::string name;
            for (unsigned char c:files[i]) {
                if ((c&0xc0)==0x80) continue;
                name+=c>=32 && c<127 ? char(c) : '-';
            }
#ifdef FLOIGAN_RU_FONT
            name=files[i]=="preview.vmu" ? label("", "Файл 1") : label("",files[i].c_str());
#endif
            if (name.size()>26) name=name.substr(0,17)+"..."+name.substr(name.size()-6);
            art.text(name,461,y-20,195,active?1.12f:.91f,active?yellow:0xffdddddd);
        }
        if (failed) art.text(label("Cannot open file","Ошибка чтения"),320,400,320,1,0xffff8060);
        else if (ticks) art.text(label("Opening...","Открываю..."),320,400,320,1,yellow);
        else if (files.size()>1)
            art.text(label("File ","Файл ")+std::to_string(selected+1)+label(" of "," из ")+std::to_string(files.size()),
                     320,400,260,1,0xffffffff);
    }

    void decorate(Frame& frame) {
        if (!enabled) return;
        unsigned slots=0, pads=0;
        bool title=false;
        for (const auto& list:frame.lists)
            for (const auto& p:list) {
                title |= p.tcw==0xd00dc488u;
                slots += p.tcw==0x400c4460u && p.count==4;
                pads += p.tcw==0xd00c6b94u && p.count==4;
            }
        visible=title && slots==8 && pads==4;
        if (!visible || (!interactive && ticks>=180)) return;
        SaveArt art{frame,{},{}};
        for (auto& list:frame.lists) {
            frame.strips-=std::erase_if(list,[&](const auto& p) {
                if (!p.count) return false;
                const auto& v=frame.vertices[p.first];
                if (interactive) {
                    if (p.tcw==0x880c6f40u || button_side(p,v)) return false;
                    if (p.tcw==0xd00c6b94u && p.count==4) art.icon=p;
                    if (p.tcw==0x100edb5cu && p.count==4) {
                        if (v.y>100 && v.y<135 && v.x>420) return false;
                        if (v.y<65) art.font=p;
                    }
                }
                return v.z>=.1f;
            });
        }
        if (interactive && art.icon.count && art.font.count) draw(art);
    }

    void tick() {
        auto& host=dream::host::host_controls();
        host.confirm_save=false;
        host.selecting_save=visible && (interactive || ticks<180);
        if (!visible) {
            ticks=0;
            held=true;
            failed=false;
            return;
        }
        if (!host.selecting_save) return;
        if (interactive && ticks==0) {
            // Require a release after entering, including when A dismissed the intro.
            bool pressed=host.save_up || host.save_down || host.save_accept;
            if (pressed && !held) {
                failed=false;
                const auto n=host.save_names.size();
                if (host.save_up) selected=(selected+n-1)%n;
                else if (host.save_down) selected=(selected+1)%n;
                else if (host.mount_save(selected)) ticks=1;
                else failed=true;
            }
            held=pressed;
            return;
        }
        // Confirm only the original A1 selection. Never press through a later dialog.
        // Wait for the VMU menu fade before confirming the default slot.
        unsigned start=interactive ? 95 : 45;
        host.confirm_save=ticks>=start && ticks<start+8;
        if (++ticks>=180 && interactive) { ticks=0; held=true; failed=true; }
    }
};
}
