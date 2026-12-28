#pragma once
#include "Optics.h"
#include <string>
namespace V6
{
struct Preferences
{
    Settings controls;
    int quality=2,volume=74,ambience=57,fov=91,sensitivity=48,exposure=0,size=1;
    int resolution=2,limiter=2;
    bool english=false,captions=true,guide=true,contrast=false,timer=false,fullscreen=true;
    bool vSync=false;
};
struct Journal
{
    Archive album;
    Preferences options;
    unsigned issue=0;
    std::string print() const;
    static bool read(const std::string& bytes,Journal& out);
};
}
