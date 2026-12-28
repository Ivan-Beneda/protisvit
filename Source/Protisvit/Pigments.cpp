#include "Theatre.h"

namespace Film
{
void Stage::Colors()
{
    constexpr auto white=0xffffff;
    auto brushed=[&](const FString& key,uint32 tint,float rough=.36f,float metal=.87f)
    {
        Map(key,"Hairline",tint,rough,metal,4.7f,4.7f,.092f);
    };
    auto enamel=[&](const FString& key,uint32 tint,float rough=.49f,float metal=.27f)
    {
        Map(key,"Stove",tint,rough,metal,3.8f,3.8f,.097f);
    };
    auto luminous=[&](const FString& key,uint32 tint,float value)
    {
        Flat(key,tint,0.f,0.f,value,"Glow");
    };
    auto leaf=[&](const FString& key,uint32 tint)
    {
        Flat(key,tint,.66f,0.f,.062f,"Leaf");
    };

    brushed("Steel",0xd3dbdf,.38f);
    brushed("Titanium",0x9caab5,.48f);
    brushed("Brass",0xfec17d,.37f,.87f);
    brushed("Bronze",0xc0865f,.39f,.89f);
    brushed("Graphite",0x666d6e,.43f,.64f);
    enamel("Coat",0x41494b,.54f,.53f);
    enamel("Enamel",0xede2ca,.35f);
    enamel("Ink",0x24292d,.64f,.35f);
    enamel("Vermilion",0xd94320,.38f,.46f);
    enamel("Signal",0xf24b22,.46f,.23f);
    Map("Canvas","Twill",0x626353,.98f,0.f,10.f,10.f,.05f);
    Map("Thread","Twill",0x9d8d79,1.f,0.f,10.f,10.f,.05f);
    Map("Leather","Tanned",0x303337,.64f,.03f,8.f,8.f,.05f);
    Map("Hide","Tanned",0x453533,.65f,.04f,6.f,6.f,.06f);
    Flat("Black",0x141819,.57f,.14f);
    Flat("Lens",0x346170,.074f,.79f,.24f);
    Flat("Silver",0xe5edf5,.068f,.98f,.025f);
    Flat("Glass",0xc5e0dc,.083f,.26f,.006f,"Glass",.126f);
    Flat("ColdGlass",0x79969d,.112f,.31f,.042f,"Glass",.22f);
    Flat("PoolWater",0x376570,.076f,.41f,.027f,"Glass",.53f);
    Flat("Dusk",0xffcc88,.42f,.27f,night ? .87f : .07f);
    Flat("Cool",0xa1d2ff,.46f,.41f,night ? .55f : .03f);
    Flat("Stripe",0xff5523,.34f,.18f,1.8f);
    Flat("Arc",0xf9431e,.21f,.31f,2.4f);
    Flat("Sensor",0x17606c,.17f,.68f,.18f);
    Flat("Aged",0xc79a61,.22f,.72f,.06f);
    Flat("Charcoal",0x1d272d,.49f,.31f);
    Flat("Diffuser",0xffe6be,.29f,.07f,.45f);
    Flat("Blank",0x909a96,.6f);
    Flat("Milky",0xfbedd4,.74f);
    Flat("Skyline",night ? 0x091621 : rain ? 0x637277 : 0x91857e,.75f,.15f);
    leaf("Twig",0x644c33);leaf("Leaf",0x3f632f);leaf("Olive",0x748337);
    leaf("Sunlit",0xa4a34a);leaf("Ochre",0xbe733d);leaf("Shade",0x233d24);
    leaf("Stem",0x718142);
    luminous("Pilot",0xffa844,3.2f);
    luminous("Lamp",0xffce73,3.1f);
    luminous("Milk",0xffecd0,1.63f);
    luminous("MeterLight",0xfffaeb,4.3f);
    luminous("ArcWhite",0xffedb5,8.5f);
    luminous("Bank",0x56f7ed,7.8f);
    luminous("Hot",0xff4421,6.6f);
    luminous("Safe",0x53e8d6,2.2f);
    luminous("Faint",0xffcf9a,.66f);
    luminous("Bulb",0xffe2b4,4.1f);
    luminous("Azure",0x9cd6f6,2.3f);
    for (int i=0;i<6;++i) luminous(FString::Printf(TEXT("Cell%d"),i),0xd98a36,.35f);
    Flat("ThinRay",0xffc66c,0.f,0.f,1.42f,"Aura",.46f);
    Flat("RimRay",0x5bddf1,0.f,0.f,1.55f,"Aura",.57f);
    Flat("TraceRay",0xf53623,0.f,0.f,1.57f,"Aura",.53f);
    Flat("Mist",0xbed9e4,0.f,0.f,.87f,"Aura",.33f);

    Map("Stone","Stone",0xf6f2e7,.96f,0.f,.43f,.43f,.04f);
    Map("Casting","Casting",0xe0ded4,.79f,.02f,.37f,.37f,.078f);
    Map("River","Casting",0x88939c,.52f,.14f,3.5f,3.5f,.07f);
    Map("Veneer","Veneer",0xe1b183,.54f,.02f,.66f,.66f,.1f);
    Map("Vienna","Vienna",0xf5ebda,.47f,.03f,.64f,.64f,.1f);
    Map("Bark","Bark",0xb69980,.89f,0.f,.8f,.8f,.09f);
    Map("Loam","Ground",0x79614b,1.f,0.f,2.f,2.f,.03f);
    Map("Asphalt","Asphalt",0xabaca8,.81f,.04f,4.f,4.f,.05f);
    Map("Ramp","Plate",0x5e6367,.55f,.71f,2.f,2.f,.13f);
    Map("Plaster","Plaster",0xe9ddd2,.96f,0.f,1.83f,1.83f,.07f);
    Map("PaleWall","Stone",0xe8e5d7,.91f,0.f,1.64f,1.92f,.11f);
    Map("OchreWall","Plaster",0xaa4934,.85f,.04f,1.42f,2.11f,.1f);
    Map("BlueWall","Plaster",0x234453,.92f,.05f,1.41f,1.7f,.08f);
    Map("Noir","Plaster",0x343737,.78f,.11f,1.2f,1.5f,.11f);
    Map("Teak","Veneer",0xd19a6c,.51f,.03f,.49f,1.5f,.11f);
    Map("Terrazzo","Chips",0xf6eee0,.71f,0.f,1.7f,1.7f,.12f);
    Map("Wet","Granite",0x969da4,.17f,.28f,1.31f,1.31f,.075f);
    Map("Parquet","Inlay",0xd6ac8a,.43f,.06f,1.33f,1.33f,.081f);
    Map("Paving","Vienna",0xf4eee2,.38f,.057f,.83f,.83f,.1f);
    Map("NightStone","Vienna",0x4e5e66,.29f,.21f,.77f,.77f,.073f);
    Map("Rose","Granite",0xe6b8a2,.36f,.15f,1.4f,1.4f,.12f);
    Map("PoolTile","Chips",0x286071,.52f,.14f,3.f,2.f,.095f);
    Paper("Label","Label",.08f);
    Paper("Meter","Meter",.51f,.26f);
    Paper("Nameplate","Nameplate",.23f);
    Paper("Entrance","Entrance",.45f);
    Paper("Masthead","Masthead",.37f);
    Paper("Banner",FString::Printf(TEXT("Banner%d"),location),.19f);
    Paper("Film",FString::Printf(TEXT("Film%d"),location),.47f);
    Paper("Number",FString::Printf(TEXT("Batch%d"),location),.39f);
    for (int i=0;i<4;++i)
    {
        const auto label=FString::Printf(TEXT("Print%d"),i);
        Paper(label,label,.12f);
    }
    auto* dome=Unique("Sky",night ? 0x647ba4 : rain ? 0xbcd8fd : 0xfff0d7,
                      night ? .046f : rain ? .68f : 1.18f);
    if (dome) dome->SetTextureParameterValue(TEXT("Color"),Texture(night || rain ? "Storm_Sky" : "Evening_Sky"));
    palette.Add("Sky",dome);
}
}
