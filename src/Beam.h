// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "World.h"
#include <windows.h>

namespace beam {
using world::Ptr;
using noise::Vec;
constexpr float range=4200.f;
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
struct Hit { float distance=range; Vec normal{}; bool mesh=false; Ptr shape{}; };

// Gamebryo's NiPick sees rendered triangles without a Havok collision mesh.
// Its constructor, result layout and destructor match the FNV JIP NiPick wrapper.
inline Hit pick(Ptr root,Vec from,Vec axis,Ptr player,Ptr source){
    Hit nearest;
    if(!root)return nearest;
    alignas(16) unsigned char picker[0x34]{};
    using Init=void(__thiscall*)(Ptr,unsigned,unsigned);
    using Cast=bool(__thiscall*)(Ptr,const Vec&,const Vec&,bool);
    using Destroy=void(__thiscall*)(Ptr);
    reinterpret_cast<Init>(0xe98f20)(picker,0,8);
    InterlockedIncrement(reinterpret_cast<volatile LONG*>(root+4));
    std::memcpy(picker+0x14,&root,sizeof(root));
    unsigned options[]={0,1,1,1}; // all intersections, unsorted, triangles, world coordinates
    std::memcpy(picker,options,sizeof(options));
    picker[0x10]=0;picker[0x11]=1;picker[0x31]=1;
    reinterpret_cast<Cast>(0xe98e20)(picker,from,axis,false);
    auto entries=world::ptr(picker,0x1c);
    auto size=std::min(world::field<unsigned>(picker,0x28),unsigned(world::field<unsigned short>(picker,0x20)));
    Ptr first=world::ptr(player,0x694), third=world::root(player);
    for(unsigned j=0;entries && j<size;++j){
        auto record=world::ptr(entries,j*4);
        auto shape=world::ptr(record,0);
        if(!world::as(shape,7))continue;
        auto alpha=world::field<unsigned short>(world::ptr(shape,0x9c),0x18);
        if((alpha&1) && !(alpha&0x200)){
            // Some solid architecture blends two surfaces. Exclude translucent FX,
            // but accept lit opaque material using ordinary surface shaders.
            auto shader=world::ptr(shape,0xa8), material=world::ptr(shape,0xa4);
            auto type=world::field<unsigned>(shader,0x1c);
            if(!(type==1 || type==2 || type==8 || type==12) ||
               !material || world::field<float>(material,0x3c)<.98f ||
               world::field<float>(shader,0x28)<.98f)continue;
        }
        auto point=world::field<Vec>(record,8);
        float dist=dot(point-from,axis);
        if(!point.valid() || !(dist>.05f && dist<nearest.distance))continue;
        bool excluded=false;
        for(Ptr n=shape;n;n=world::ptr(n,0x18)){
            if(n==source || n==first || n==third || (world::field<unsigned>(n,0x30)&1)){excluded=true;break;}
            if(n==root)break;
        }
        if(excluded)continue;
        auto normal=world::field<Vec>(record,0x28);
        float length=normal.length();
        normal=(length>.5f && length<1.5f)?normal*(1.f/length):axis*(-1.f);
        if(dot(normal,axis)>0)normal=normal*(-1.f);
        nearest={dist,normal,true,shape};
    }
    reinterpret_cast<Destroy>(0xe98fa0)(picker);
    return nearest;
}

inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec unit(Vec a){float len=a.length();return len>.0001f?a*(1.f/len):Vec{};}
} // namespace beam
