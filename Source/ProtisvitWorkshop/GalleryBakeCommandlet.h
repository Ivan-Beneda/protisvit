#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "GalleryBakeCommandlet.generated.h"

UCLASS()
class UGalleryBakeCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UGalleryBakeCommandlet();
    virtual int32 Main(const FString& Params) override;
};
