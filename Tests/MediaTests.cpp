#include "Journal.h"
#include "Foley.h"
#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <stdexcept>
using namespace V6;
void Require(bool ok,const char* why)
{
    if (!ok) throw std::runtime_error(why);
}
int main()
{
    Journal sample;
    sample.album.exists=true;
    sample.album.resume.room=4;
    sample.album.resume.time=123.817927;
    sample.album.resume.mode=Difficulty::Inverted;
    sample.album.resume.film=11;
    sample.album.plates=31;
    sample.album.records={123.4817,91.776,68.815283};
    sample.options.controls.toggleFocus=true;
    sample.options.controls.reduceMotion=true;
    sample.options.english=true;
    sample.options.volume=0;
    sample.options.exposure=-4;
    sample.issue=9;
    const auto text=sample.print();
    Journal copy;
    Require(Journal::read(text,copy),"round trip");
    Require(copy.print()==text && copy.issue==9,"save stable");
    int corrupt=0;
    for (size_t i=0;i<text.size();++i)
    {
        auto wrong=text;
        wrong[i]^=1;
        Require(!Journal::read(wrong,copy),"bit error");
        Require(!Journal::read(text.substr(0,i),copy),"file cut");
        ++corrupt;
    }
    sample.options.fov=1000;
    Require(!Journal::read(sample.print(),copy),"FOV validation");
    sample.options.fov=82;
    sample.album.resume.room=99;
    Require(!Journal::read(sample.print(),copy),"level validation");
    std::cout << "Journal " << corrupt << " mutations plus truncations, FOV and room bounds OK\n";

    Foley a,b;
    std::vector<std::int16_t> pcm(4800*2),duplicate(pcm.size());
    long long squares=0;
    int peak=0,stereo=0,total=0;
    for (int step=0;step<120;++step)
    {
        a.level((step/20)%6,.74,.57,false);
        b.level((step/20)%6,.74,.57,false);
        if (step%3==0)
        {
            Event cue{Response((step/3)%(int(Response::Victory)+1)),{310,410,50},0,1.};
            a.event(cue,{},Vec(1,0));b.event(cue,{},Vec(1,0));
        }
        a.render(pcm.data(),4800);
        b.render(duplicate.data(),2754);
        b.render(duplicate.data()+5508,2046);
        Require(pcm==duplicate,"packet dependent sound");
        for (int i=0;i<9600;++i)
        {
            int v=pcm[i];
            peak=std::max(peak,std::abs(v));
            squares+=v*v;
            stereo+=(v!=pcm[i^1]);
            ++total;
        }
    }
    const double rms=std::sqrt(double(squares)/total)/32768.;
    Require(stereo>total/4,"stereo");
    Require(rms>.001 && rms<.28 && peak<32500,"mix envelope");
    std::cout << "Audio " << total/2 << " stereo frames, RMS " << rms << ", peak " << peak << "\n";
    a.level(3,0.,1.,false);
    a.render(pcm.data(),4800);
    Require(std::all_of(pcm.begin()+128,pcm.end(),[](int16_t v){return v==0;}),"mute leakage");
    std::cout << "Muted transport OK\n";
}
