/*
 *  Copyright (C) 2024 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Types/ModioGuideInfoList.h"


#include "Internal/Convert/ModTagLocalization.h"
#include "Internal/Convert/ModTagInfo.h"
#include "Internal/Convert/GuideInfo.h"

#include "Internal/Convert/List.h"
#include "ModioSDK.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModioGuideInfoList)

template const TArray<FModioGuideInfo>& FModioList<TArray, FModioGuideInfo>::GetRawList() const;

FModioGuideInfoList::FModioGuideInfoList(const Modio::GuideInfoList& GuideInfoList)
	: FModioPagedResult(GuideInfoList)
{
    TArray<FModioGuideInfo> Result;

    Result.Reserve(size_t(GuideInfoList.Size()));
    for (const Modio::GuideInfo& It : GuideInfoList)
    {
        Result.Emplace(ToUnreal(It));
    }

    InternalList = Result;

}

FModioGuideInfoList::FModioGuideInfoList(const FModioPagedResult& PagedResult, TArray<FModioGuideInfo>&& GuideInfoList)
	: FModioPagedResult(PagedResult),
	  FModioList(MoveTemp(GuideInfoList))
{}

FModioOptionalGuideInfoList::FModioOptionalGuideInfoList(TOptional<FModioGuideInfoList>&& GuideInfoList)
	: Internal(MoveTemp(GuideInfoList))
{}
