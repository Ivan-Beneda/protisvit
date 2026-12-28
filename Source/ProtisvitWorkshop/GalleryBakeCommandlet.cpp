#include "GalleryBakeCommandlet.h"
#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionAppendVector.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Serialization/MemoryReader.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"

namespace GalleryBake
{
const TCHAR* Root = TEXT("/Game/Optics/");

FString PackageName(const FString& Label)
{
    return FString(Root) + Label;
}
FString Destination(const FString& Label)
{
    return FPackageName::LongPackageNameToFilename(PackageName(Label), FPackageName::GetAssetPackageExtension());
}
bool Valid(const FString& Value)
{
    if (Value.IsEmpty() || Value.Len() > 62) return false;
    for (auto C : Value) if (!(FChar::IsAlnum(C) || C == TEXT('_'))) return false;
    return true;
}
template<class T> T* Begin(const FString& Label)
{
    UPackage* Package = CreatePackage(*PackageName(Label));
    Package->FullyLoad();
    auto* Result = NewObject<T>(Package, *FPaths::GetCleanFilename(Label), RF_Public | RF_Standalone);
    Result->PreEditChange(nullptr);
    return Result;
}
template<class T> T* Read(const FString& Label)
{
    const FString Path = PackageName(Label) + TEXT(".") + FPaths::GetCleanFilename(Label);
    return LoadObject<T>(nullptr, *Path);
}
bool Write(UObject* Object)
{
    if (!Object) return false;
    auto* Package = Object->GetOutermost();
    FAssetRegistryModule::AssetCreated(Object);
    Object->MarkPackageDirty();
    FAssetCompilingManager::Get().FinishAllCompilation();
    auto File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
    FSavePackageArgs Save;
    Save.TopLevelFlags = RF_Public | RF_Standalone;
    Save.SaveFlags = SAVE_NoError;
    const bool bSaved = UPackage::SavePackage(Package, Object, *File, Save);
    return bSaved && IFileManager::Get().FileSize(*File) > 1024;
}

bool Texture(const FString& File, const FString& Label)
{
    FImage Source;
    if (!FImageUtils::LoadImage(*File, Source) || Source.SizeX < 1 || Source.SizeX > 4096 ||
        Source.SizeY < 1 || Source.SizeY > 4096 || Source.NumSlices != 1) return false;
    const bool bHDR = File.EndsWith(TEXT(".hdr"));
    const bool bNormal = Label.EndsWith(TEXT("_Normal"));
    const bool bMask = Label.EndsWith(TEXT("_Mask"));
    const bool bUI = Label.EndsWith(TEXT("_Type")) || Label.EndsWith(TEXT("_Ink"));
    if (bHDR) Source.ChangeFormat(ERawImageFormat::RGBA16F, EGammaSpace::Linear);
    else Source.ChangeFormat(ERawImageFormat::BGRA8, Source.GammaSpace);
    if (bMask || bNormal) Source.GammaSpace = EGammaSpace::Linear;
    auto* Data = Begin<UTexture2D>(Label);
    Data->Source.Init(Source);
    Data->SRGB = !(bMask || bNormal || bHDR);
    Data->CompressionSettings = bUI ? TC_EditorIcon : bNormal ? TC_Normalmap : bMask ? TC_Masks :
        bHDR ? TC_HDR_Compressed : TC_Default;
    if (bUI)
    {
        Data->LODGroup = TEXTUREGROUP_UI;
        Data->MipGenSettings = TMGS_NoMipmaps;
        Data->Filter = TF_Bilinear;
        Data->AddressX = TA_Clamp;
        Data->AddressY = TA_Clamp;
        Data->NeverStream = true;
    }
    else if (File.EndsWith(TEXT(".png")) && !bNormal && !bMask && !Label.EndsWith(TEXT("_Color")))
    {
        // The chapter banners double as 3D signs and paper in the finder.
        // Canvas access does not request the full mip chain from the streamer.
        Data->NeverStream = true;
    }
    else if (bHDR)
    {
        Data->LODGroup = TEXTUREGROUP_Skybox;
        Data->AddressY = TA_Clamp;
    }
    Data->PostEditChange();
    return Write(Data);
}

// Construct editable, parameterized PBR graphs. Every material uses source
// coordinates so the same panel can be instanced at multiple physical scales.
class Graph
{
    UMaterial* M;
    int32 Y = -710;
    int32 MathY = -620;
    UMaterialExpression* Coordinates = nullptr;

    template<class T> T* Expression(int X, int InY)
    {
        auto* Node = NewObject<T>(M);
        M->GetExpressionCollection().AddExpression(Node);
        Node->MaterialExpressionEditorX = X;
        Node->MaterialExpressionEditorY = InY;
        return Node;
    }
    UMaterialExpression* Amount(const TCHAR* Name, float Value)
    {
        auto* Number = Expression<UMaterialExpressionScalarParameter>(-1500, Y);
        Number->ParameterName = Name;
        Number->DefaultValue = Value;
        Y += 140;
        return Number;
    }
    UMaterialExpression* Tint()
    {
        auto* Color = Expression<UMaterialExpressionVectorParameter>(-1500, Y);
        Color->ParameterName = TEXT("Tint");
        Color->DefaultValue = FLinearColor::White;
        Y += 210;
        return Color;
    }
    UMaterialExpression* Multiply(UMaterialExpression* A, UMaterialExpression* B,
        int X = -520, int Output = 0)
    {
        auto* Product = Expression<UMaterialExpressionMultiply>(X, MathY);
        Product->A.Connect(Output, A);
        Product->B.Connect(0, B);
        MathY += 170;
        return Product;
    }
    UMaterialExpression* Add(UMaterialExpression* A, UMaterialExpression* B)
    {
        auto* Sum = Expression<UMaterialExpressionAdd>(-275, MathY - 170);
        Sum->A.Connect(0, A);
        Sum->B.Connect(0, B);
        return Sum;
    }
    UMaterialExpression* Sample(const TCHAR* Name, const TCHAR* Default, EMaterialSamplerType Type, int Index)
    {
        if (!Coordinates)
        {
            auto* UV = Expression<UMaterialExpressionTextureCoordinate>(-1810, -1170);
            auto* Pair = Expression<UMaterialExpressionAppendVector>(-1510, -895);
            Pair->A.Connect(0, Amount(TEXT("TileU"), 1));
            Pair->B.Connect(0, Amount(TEXT("TileV"), 1));
            Coordinates = Multiply(UV, Pair, -1230);
        }
        auto* Texture = Expression<UMaterialExpressionTextureSampleParameter2D>(-950, -730 + Index * 410);
        Texture->Texture = Read<UTexture2D>(FString(TEXT("Textures/T_")) + Default);
        Texture->ParameterName = Name;
        Texture->SamplerType = Type;
        Texture->Coordinates.Connect(0, Coordinates);
        return Texture;
    }
public:
    bool Create(const FString& Kind)
    {
        M = Begin<UMaterial>(FString(TEXT("Materials/M_")) + Kind);
        auto* Properties = M->GetEditorOnlyData();
        const bool bSurface = Kind == TEXT("Surface");
        const bool bPrint = Kind == TEXT("Print");
        const bool bSky = Kind == TEXT("Sky");
        const bool bGlass = Kind == TEXT("Glass");
        const bool bGlow = Kind == TEXT("Glow");
        const bool bAura = Kind == TEXT("Aura");
        const bool bLinear = Kind == TEXT("Reflection");
        const bool bLeaf = Kind == TEXT("Leaf");
        const bool bMask = Kind == TEXT("Mark");
        const bool bMist = Kind == TEXT("Mist");
        bool bUnlit = bSky || bAura || bGlow || bMask || bLinear || bMist;

        M->TwoSided = bGlass || bLeaf || bSky || bAura || bGlow || bMask || bMist;
        if (bGlass || bMist)
        {
            M->BlendMode = BLEND_Translucent;
            if (bGlass)
            {
                M->TranslucencyLightingMode = TLM_SurfacePerPixelLighting;
                M->bScreenSpaceReflections = true;
            }
        }
        if (bAura) M->BlendMode = BLEND_Additive;
        if (bMask) M->BlendMode = BLEND_Masked;
        if (bSky) M->bIsSky = true;
        M->SetShadingModel(bUnlit ? MSM_Unlit : MSM_DefaultLit);

        auto* Color = Tint();
        if (bSurface || bPrint || bSky || bLinear || bMask || bMist)
        {
            const bool bRadiant = bSky || bLinear;
            auto* Map = Sample(TEXT("Color"), bRadiant ? TEXT("Evening_Sky") : TEXT("Vienna_Color"),
                bRadiant ? SAMPLERTYPE_LinearColor : SAMPLERTYPE_Color, 0);
            Color = Multiply(Map, Color);
            if (bMask) Properties->OpacityMask.Connect(4, Map);
            if (bMist) Properties->Opacity.Connect(0, Multiply(Map, Amount(TEXT("Opacity"), .4f), -520, 4));
        }
        if (bSurface)
        {
            auto* Normals = Sample(TEXT("Normals"), TEXT("Vienna_Normal"), SAMPLERTYPE_Normal, 1);
            auto* Mask = Sample(TEXT("ARM"), TEXT("Vienna_Mask"), SAMPLERTYPE_Masks, 2);
            Properties->Normal.Connect(0, Normals);
            Properties->AmbientOcclusion.Connect(1, Mask);
            auto* Rough = Multiply(Mask, Amount(TEXT("Rough"), 1), -520, 2);
            Properties->Roughness.Connect(0, Add(Rough, Amount(TEXT("MinRough"), 0)));
        }
        else if (!bUnlit) Properties->Roughness.Connect(0, Amount(TEXT("Rough"), .45f));
        if (!bUnlit)
        {
            Properties->BaseColor.Connect(0, Color);
            Properties->Metallic.Connect(0, Amount(TEXT("Metal"), 0));
        }
        if (bGlass || bAura) Properties->Opacity.Connect(0, Amount(TEXT("Opacity"), .25f));
        Properties->EmissiveColor.Connect(0, Multiply(Color, Amount(TEXT("Power"), bUnlit ? 1.f : 0.f), -260));
        M->SetMaterialUsage(MATUSAGE_InstancedStaticMeshes);
        if (bSurface || bLeaf || bGlow || Kind==TEXT("Bare")) M->SetMaterialUsage(MATUSAGE_Nanite);
        M->PostEditChange();
        return Write(M);
    }
};

// Blender writes indexed positions, a slot table, and per-corner normals and
// UVs. Keep both hard edges and authored normal interpolation at UV seams.
bool Mesh(const FString& File, const FString& Label)
{
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *File)) return false;
    FMemoryReader Stream(Bytes);
    uint32 Magic = 0, NV = 0, NT = 0, NS = 0, Flags = 0;
    Stream << Magic << NV << NT << NS << Flags;
    if (Stream.IsError() || Magic != 0x31474250 || !NV || NV > 2000000 || !NT || NT > 1000000 ||
        !NS || NS > 48 || Bytes.Num() != static_cast<int32>(20 + NS * 32 + NV * 12 + NT * 76)) return false;

    FMeshDescription Geometry;
    FStaticMeshAttributes Attributes(Geometry);
    Attributes.Register();
    auto Coordinates = Attributes.GetVertexInstanceUVs();
    Coordinates.SetNumChannels(1);
    auto Positions = Attributes.GetVertexPositions();
    auto Normals = Attributes.GetVertexInstanceNormals();
    auto Colors = Attributes.GetVertexInstanceColors();
    auto Names = Attributes.GetPolygonGroupMaterialSlotNames();
    auto* Model = Begin<UStaticMesh>(Label);
    auto* Default = Read<UMaterial>(TEXT("Materials/M_Bare"));
    if (!Default) return false;
    TArray<FPolygonGroupID> Groups;
    for (uint32 I = 0; I < NS; ++I)
    {
        ANSICHAR Text[33] = {};
        Stream.Serialize(Text, 32);
        const FString Name = ANSI_TO_TCHAR(Text);
        if (!Valid(Name)) return false;
        const FName Slot(*Name);
        auto Group = Geometry.CreatePolygonGroup();
        Groups.Add(Group);
        Names[Group] = Slot;
        Model->GetStaticMaterials().Emplace(Default, Slot, Slot);
    }
    Geometry.ReserveNewVertices(NV);
    Geometry.ReserveNewVertexInstances(NT*3);
    Geometry.ReserveNewTriangles(NT);
    TArray<FVertexID> Points;
    Points.Reserve(NV);
    for (uint32 I = 0; I < NV; ++I)
    {
        FVector3f P;
        Stream << P.X << P.Y << P.Z;
        if (P.ContainsNaN() || P.GetAbsMax() > 200000) return false;
        auto Id = Geometry.CreateVertex();
        Points.Add(Id);
        Positions[Id] = P;
    }
    for (uint32 I = 0; I < NT; ++I)
    {
        uint32 Slot = 0, Vertex[3] = {};
        Stream << Slot << Vertex[0] << Vertex[1] << Vertex[2];
        if (Slot >= NS || Vertex[0] >= NV || Vertex[1] >= NV || Vertex[2] >= NV) return false;
        FVertexInstanceID Wedge[3];
        for (int32 J = 0; J < 3; ++J)
        {
            FVector3f N;
            Stream << N.X << N.Y << N.Z;
            if (N.ContainsNaN() || N.IsNearlyZero()) return false;
            Wedge[J] = Geometry.CreateVertexInstance(Points[Vertex[J]]);
            Normals[Wedge[J]] = N.GetSafeNormal();
            Colors[Wedge[J]] = FVector4f(1,1,1,1);
        }
        for (auto Id : Wedge)
        {
            FVector2f UV;
            Stream << UV.X << UV.Y;
            if (UV.ContainsNaN()) return false;
            Coordinates.Set(Id, 0, UV);
        }
        Geometry.CreateTriangle(Groups[Slot], Wedge);
    }
    if (Stream.IsError() || Stream.Tell() != Bytes.Num()) return false;

    auto& Settings = Model->AddSourceModel().BuildSettings;
    Settings.bRecomputeNormals = false;
    Settings.bRecomputeTangents = true;
    Settings.bUseMikkTSpace = true;
    Settings.bGenerateLightmapUVs = false;
    Settings.bRemoveDegenerates = true;
    Settings.bUseFullPrecisionUVs = true;
    Settings.bUseHighPrecisionTangentBasis = true;
    Settings.DistanceFieldResolutionScale = (Flags & 2) ? 0.f : 1.f;
    Model->GetNaniteSettings().bEnabled = (Flags & 1) != 0;
    Model->SetLightMapCoordinateIndex(0);
    Model->CreateMeshDescription(0, MoveTemp(Geometry));
    Model->CommitMeshDescription(0);
    Model->Build(true);
    Model->PostEditChange();
    FAssetCompilingManager::Get().FinishAllCompilation();
    if (Model->GetNumLODs() < 1 || Model->GetNumVertices(0) < 3) return false;
    return Write(Model);
}
}

UGalleryBakeCommandlet::UGalleryBakeCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
    ShowErrorCount = true;
}

int32 UGalleryBakeCommandlet::Main(const FString& Params)
{
    using namespace GalleryBake;
    FString Work, Pass, Only;
    if (!FParse::Value(*Params, TEXT("Work="), Work)) return 2;
    FParse::Value(*Params, TEXT("Pass="), Pass);
    FParse::Value(*Params, TEXT("Only="), Only);
    const bool bReplace = FParse::Param(*Params, TEXT("RebuildGenerated"));
    int32 Written = 0, Kept = 0;
    auto Bake = [&](const FString& Label, auto Create)
    {
        if (!Only.IsEmpty() && !FPaths::GetCleanFilename(Label).MatchesWildcard(Only)) return true;
        if (!bReplace && FPaths::FileExists(Destination(Label))) { ++Kept; return true; }
        if (!Create())
        {
            UE_LOG(LogTemp, Error, TEXT("PROTISVIT_BAKE failed %s"), *Label);
            return false;
        }
        ++Written;
        UE_LOG(LogTemp, Display, TEXT("PROTISVIT_BAKE %s"), *Label);
        return true;
    };
    for (FString Kind : {TEXT("Textures"), TEXT("Materials"), TEXT("Meshes")})
    {
        if (!Pass.IsEmpty() && Pass != Kind) continue;
        if (Kind == TEXT("Materials"))
        {
            for (FString Style : {TEXT("Bare"), TEXT("Surface"), TEXT("Print"), TEXT("Glass"), TEXT("Sky"),
                TEXT("Glow"), TEXT("Aura"), TEXT("Leaf"), TEXT("Mark"), TEXT("Mist"), TEXT("Reflection")})
            {
                if (!Bake(TEXT("Materials/M_") + Style, [&] { return Graph().Create(Style); })) return 1;
            }
            continue;
        }
        TArray<FString> Sources;
        IFileManager::Get().FindFiles(Sources, *(Work / Kind / TEXT("*")), true, false);
        Sources.Sort();
        for (const auto& Name : Sources)
        {
            const bool bMesh = Kind == TEXT("Meshes");
            const auto Ext = FPaths::GetExtension(Name).ToLower();
            if (bMesh ? Ext != TEXT("pbg") : !(Ext == TEXT("jpg") || Ext == TEXT("png") || Ext == TEXT("hdr"))) continue;
            const auto Stem = FPaths::GetBaseFilename(Name);
            if (!Valid(Stem)) return 2;
            auto Label = Kind + (bMesh ? TEXT("/SM_") : TEXT("/T_")) + Stem;
            auto Source = Work / Kind / Name;
            if (!Bake(Label, [&] { return bMesh ? Mesh(Source, Label) : Texture(Source, Label); })) return 1;
        }
    }
    UE_LOG(LogTemp, Display, TEXT("PROTISVIT_BAKE complete. Created %d, retained %d."), Written, Kept);
    return Written + Kept > 0 ? 0 : 1;
}
