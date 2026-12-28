#include "Journal.h"
#include <sstream>
#include <iomanip>
#include <locale>

namespace V6
{
namespace
{
// CRC detects interrupted local writes. It is not a security or anti-cheat feature.
unsigned Thumbprint(const std::string& data)
{
    unsigned v=0xffffffffu;
    for (unsigned char c : data)
    {
        v^=c;
        for (int j=0;j<8;++j) v=(v>>1)^((v&1u)?0xedb88320u:0u);
    }
    return ~v;
}
bool Bounded(int v,int a,int b) { return v>=a && v<=b; }
bool Time(double v) { return v>=0. && v<99999999. && std::isfinite(v); }
}
std::string Journal::print() const
{
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    const auto& o=options;
    const auto& c=o.controls;
    const auto& a=album;
    const auto& r=a.resume;
    stream << "PROTISVIT 1 " << issue << '\n'
        << int(c.mode) << ' ' << c.steadyAim << ' ' << c.toggleFocus << ' '
        << c.reduceMotion << ' ' << c.invert << '\n'
        << o.quality << ' ' << o.volume << ' ' << o.ambience << ' ' << o.fov << ' '
        << o.sensitivity << ' ' << o.exposure << ' ' << o.size << ' '
        << o.resolution << ' ' << o.limiter << '\n'
        << o.english << ' ' << o.captions << ' ' << o.guide << ' ' << o.contrast << ' '
        << o.timer << ' ' << o.fullscreen << ' ' << o.vSync << '\n'
        << a.plates << ' ' << a.finishes << ' ' << a.alternate << ' ' << a.exists << '\n'
        << std::setprecision(16) << a.records[0] << ' ' << a.records[1] << ' ' << a.records[2] << '\n'
        << r.room << ' ' << r.film << ' ' << r.flawless << ' ' << r.falls << ' '
        << r.kills << ' ' << r.banks << ' ' << r.shots << ' ' << r.time << ' ' << int(r.mode) << '\n';
    const auto body=stream.str();
    return body+"#"+std::to_string(Thumbprint(body));
}
bool Journal::read(const std::string& bytes,Journal& out)
{
    if (bytes.size()>2048 || bytes.size()<43) return false;
    const auto marker=bytes.find('#');
    if (marker==std::string::npos) return false;
    const auto head=bytes.substr(0,marker),footer=bytes.substr(marker+1);
    if (footer!=std::to_string(Thumbprint(head))) return false;
    Journal v;
    std::istringstream input(head);
    input.imbue(std::locale::classic());
    auto& o=v.options;
    auto& c=o.controls;
    auto& a=v.album;
    auto& r=a.resume;
    std::string title;
    int version=0,mode=0,difficulty=0;
    if (!(input>>title>>version>>v.issue>>mode>>c.steadyAim>>c.toggleFocus>>c.reduceMotion>>c.invert
            >>o.quality>>o.volume>>o.ambience>>o.fov>>o.sensitivity>>o.exposure>>o.size
            >>o.resolution>>o.limiter>>o.english>>o.captions>>o.guide>>o.contrast
            >>o.timer>>o.fullscreen>>o.vSync>>a.plates>>a.finishes>>a.alternate>>a.exists
            >>a.records[0]>>a.records[1]>>a.records[2]
            >>r.room>>r.film>>r.flawless>>r.falls>>r.kills>>r.banks>>r.shots>>r.time>>difficulty))
        return false;
    if (title!="PROTISVIT" || version!=1 || v.issue>2000000000u || (!input.eof() && !(input>>std::ws).eof()))
        return false;
    if (!Bounded(mode,0,2) || !Bounded(difficulty,0,2) ||
        !Bounded(o.quality,0,3) || !Bounded(o.volume,0,100) || !Bounded(o.ambience,0,100) ||
        !Bounded(o.fov,74,112) || !Bounded(o.sensitivity,5,120) || !Bounded(o.exposure,-6,6) ||
        !Bounded(o.size,0,2) || !Bounded(o.resolution,0,3) || !Bounded(o.limiter,0,4))
        return false;
    if (!Bounded(a.plates,0,FullFilm) || !Bounded(a.finishes,0,999999) ||
        !Bounded(a.alternate,0,a.finishes) || !Time(a.records[0]) || !Time(a.records[1]) ||
        !Time(a.records[2]) || !Time(r.time) || !Bounded(r.room,0,LastRoom) ||
        !Bounded(r.film,0,FullFilm) || !Bounded(r.flawless,0,FullFilm) || !Bounded(r.falls,0,10000000) ||
        !Bounded(r.kills,0,999) || !Bounded(r.banks,0,1000000) || !Bounded(r.shots,0,100000000))
        return false;
    c.mode=Difficulty(mode);
    r.mode=Difficulty(difficulty);
    out=v;
    return true;
}
}
