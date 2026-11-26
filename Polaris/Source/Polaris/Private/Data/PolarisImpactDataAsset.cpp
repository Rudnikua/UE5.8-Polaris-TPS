// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/PolarisImpactDataAsset.h"

const FPolarisSurfaceImpact& UPolarisImpactDataAsset::GetImpactForSurface(EPhysicalSurface SurfaceType) const
{
	if (const FPolarisSurfaceImpact* Found = SurfaceImpacts.Find(SurfaceType))
	{
		return *Found;
	}
	return DefaultImpact;
}
