#pragma once
#include "Optics.h"
#include <array>
namespace V6
{
// A deterministic, dry-plus-room stereo foley bench. No samples, backing track,
// platform audio APIs or file handles are required to exercise the mixer.
class Foley
{
    static constexpr int Rate=48000;
    static constexpr int Taps=12631;
    static constexpr int Voices=42;
    struct Voice
    {
        double age=-1.,end=0.,pitch=0.,gain=0.,position=0.,memory=0.;
        double resonance=0.,tap=0.;
        int recipe=0;
    };
    std::array<Voice,Voices> bank{};
    std::array<float,Taps> echoL{},echoR{};
    unsigned seed=0x6ab67d31;
    int head=0,scene=0;
    double wind=0.,rainL=0.,rainR=0.,swell=0.,left=0.,right=0.,hydrant=0.;
    double wet=0.,effects=.64,ambience=.37,duck=1.;
    double random();
    void source(int recipe,double delay,double pitch,double time,double power,double pan);
    double sample(Voice& voice);
public:
    void level(int salon,double overall,double background,bool reading);
    void event(const Event& e,Vec eye,Vec facing);
    void switchButton(bool enter);
    void render(std::int16_t* stereo,int frames);
};
}
