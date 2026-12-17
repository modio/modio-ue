/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once
#include "Internal/Convert/Logo.h"
#include "Internal/Convert/User.h"

#include "Internal/ModioConvert.h"
#include "ModioSDK.h"
#include "Types/ModioGuideInfo.h"

FORCEINLINE FModioGuideInfo ToUnreal(const Modio::GuideInfo& In)
{
	FModioGuideInfo Out = {};

	Out.GameID = ToUnreal(In.GameID);
	Out.GuideID = ToUnreal(In.GuideID);
	Out.DateAdded = ToUnrealDateTime(In.DateAdded);
	Out.DateUpdated = ToUnrealDateTime(In.DateUpdated);
	Out.DateLive = ToUnrealDateTime(In.DateLive);
	Out.Logo = ToUnreal(In.Logo);
	Out.GuideSubmittedBy = ToUnreal(In.GuideSubmittedBy);
	Out.Name = ToUnreal(In.Name);
	Out.URL = ToUnreal(In.URL);
	Out.Summary = ToUnreal(In.Summary);
	Out.GuideDescription = ToUnreal(In.GuideDescription);

	return Out;
}
