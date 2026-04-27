#pragma once

#include "CoreMinimal.h"

// ============================================================
// Global log category for the UE4Shooter module.
// Use UE_LOG(LogShooter, ...) instead of LogTemp everywhere.
// ============================================================
DECLARE_LOG_CATEGORY_EXTERN(LogShooter, Log, All);

// Physical surface type aliases — mirrors the entries in DefaultEngine.ini.
#define EPS_Metal EPhysicalSurface::SurfaceType1
#define EPS_Stone EPhysicalSurface::SurfaceType2
#define EPS_Tile  EPhysicalSurface::SurfaceType3
#define EPS_Grass EPhysicalSurface::SurfaceType4
#define EPS_Water EPhysicalSurface::SurfaceType5
