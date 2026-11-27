// SPDX-License-Identifier: GPL-3.0-only
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <mutex>
#include "Input.h"
#include "ControllerInput.h"
namespace input {
using noise::Vec;
namespace {
controller::Host host;
std::atomic<DWORD> buttons{}, stamp{}, mask{}, maskTime{};
std::mutex lock;
std::atomic<bool> watch{};
Vec centers[8]{};
ULONGLONG lastCenters{};
using Basis=bool(__cdecl*)(world::Ptr,Vec*,Vec*);
using Center=Vec*(__cdecl*)(Vec*,const float*,const Vec*,const Vec*,float);
Basis nativeBasis;
const unsigned char* rtHelperReady=nullptr;
// Observe the already computed body origin and axes at a different call site
// from Physical Lockpicking. No holster inputs or anchor records are changed here.
bool __cdecl basis(world::Ptr pc,Vec* origin,Vec* angles) {
    bool ok=nativeBasis(pc,origin,angles);
    if (!watch.load(std::memory_order_relaxed) || !origin || !angles || !origin->valid() || !angles->valid()) return ok;
    float scale=world::field<float>(host.base,0x12f6f78);
    if (!(scale>=10 && scale<=200)) return ok;
    Vec fresh[8]{};
    auto center=reinterpret_cast<Center>(host.base+0x238420);
    for(int i=0;i<8;++i)
        center(&fresh[i],reinterpret_cast<float*>(host.base+0x182fe48+16*i),origin,angles,scale);
    std::lock_guard guard(lock);std::copy(fresh,fresh+8,centers);lastCenters=GetTickCount64();
    return ok;
}
template<int B> struct Poll {
    static inline controller::Poll next;
    static bool __fastcall hook(void* self,void*,unsigned char* f) {
        bool ok=next(self,f);unsigned v=controller::buttons(ok,f);
        if(ok && f && f[0x12c]){
            for(int h=0;h<2;++h)if(f[0x120+5*h])v|=1u<<(8+h);
            unsigned m=GetTickCount()-maskTime.load()<100 ? mask.load():0;
            for(int h=0;h<2;++h){
                if(m&(1u<<h))std::memset(f+0x118+4*h,0,4);
                if(m&(4u<<h))std::memset(f+0x110+4*h,0,4);
                if(m&(16u<<h))f[0x120+5*h]=0;
            }
        }
        buttons.store(v);stamp.store(GetTickCount());return ok;
    }
};
}
bool install(){
    host=controller::host();
    if(!host || std::strcmp(host.layout->version,"1.1.8"))return false;
    // TTWVR 1.1.8 sets this byte after the DXR helper's ready message. Read
    // the relocated operand of the host's readiness check, without changing it.
    const auto check=host.base+0x5e0fec;
    if(check[0]!=0x80 || check[1]!=0x3d || check[6]!=0 || check[7]!=0x0f || check[8]!=0x84)return false;
    rtHelperReady=world::field<unsigned char*>(check,2);
    if(rtHelperReady!=host.base+0x1d5c671)return false;
    auto site=host.base+0x23b428;nativeBasis=reinterpret_cast<Basis>(host.base+0x23c300);
    if(site[0]!=0xe8 || site+5+world::field<int>(site,1)!=reinterpret_cast<unsigned char*>(nativeBasis))return false;
    DWORD old,temp;
    if(!VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&old))return false;
    auto displacement=static_cast<int32_t>(reinterpret_cast<uintptr_t>(&basis)-reinterpret_cast<uintptr_t>(site+5));
    std::memcpy(site+1,&displacement,4);FlushInstructionCache(GetCurrentProcess(),site,5);VirtualProtect(site,5,old,&temp);
    bool a=controller::attach(reinterpret_cast<void**>(host.base+host.layout->xr.table)+6,Poll<0>::next,reinterpret_cast<void*>(Poll<0>::hook));
    bool b=controller::attach(reinterpret_cast<void**>(host.base+host.layout->vr.table)+6,Poll<1>::next,reinterpret_cast<void*>(Poll<1>::hook));
    return a||b;
}
void watchHolsters(bool active){watch.store(active,std::memory_order_relaxed);}
bool rtReady(){return rtHelperReady && *rtHelperReady==1;}
bool editing(){return host && (host.base[0x1244008] || host.base[0x1244018]);}
void consume(unsigned g,unsigned t,unsigned a){mask.store(g|(t<<2)|(a<<4));maskTime.store(GetTickCount());}
Hand read(int h){
    Hand v; if(!host || GetTickCount()-stamp.load()>240)return v;
    unsigned bits=buttons.load()>>h;if(!(bits&4))return v;
    using Pose=bool(__thiscall*)(world::Ptr,int,int,Vec*,float*);
    float r[9]{}; auto fn=reinterpret_cast<Pose>(host.base+host.layout->physicalPose);
    if(!fn(host.base+host.layout->manager,h,0,&v.pos,r)||!v.pos.valid())return v;
    constexpr float deg=57.2957795f;
    v.angle={std::atan2(r[5],r[8])*deg,std::asin(std::clamp(-r[2],-1.f,1.f))*deg,std::atan2(r[1],r[0])*deg};
    if(!v.angle.valid())return {};
    v.tracked=true;v.grip=bits&1;v.trigger=bits&64;v.action=bits&256;
    v.held=controller::heldObject(host,h);
    auto glove=host.base+0x1240ee8+0x88*h; // 1.1.8 pull state, independent of the caught-object slots
    if(glove[0])v.pulling=world::ptr(glove,4);
    float units=world::field<float>(host.base,0x12f6f78), best=1e9f;
    std::lock_guard guard(lock);
    if(GetTickCount64()-lastCenters>250)return v;
    for(int i=0;i<8;++i){
        float radius=world::field<float>(host.base,0x182fe48+16*i+12)*units;
        float distance=(v.pos-centers[i]).length();
        if(host.base[0x182fec8+i] && radius>=.049f*units && radius<=.451f*units && distance<radius && distance<best){
            best=distance;v.slot=i;
        }
    }
    return v;
}
}
