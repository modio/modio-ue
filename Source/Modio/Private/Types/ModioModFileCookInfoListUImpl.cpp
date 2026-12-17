/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Types/ModioModFileCookInfoList.h"

#include "Internal/Convert/ModFileCookInfo.h"

#include "Internal/Convert/List.h"
#include "ModioSDK.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModioModFileCookInfoList)

template const TArray<FModioModFileCookInfo>& FModioList<TArray, FModioModFileCookInfo>::GetRawList() const;

FModioModFileCookInfoList::FModioModFileCookInfoList(const Modio::ModFileCookInfoList& ModFileCookInfoList)
	: FModioPagedResult(ModFileCookInfoList)
//    FModioList(ToUnrealList<TArray, FModioModFileCookInfo>(ModFileCookInfoList))
{
    TArray<FModioModFileCookInfo> Result;

    Result.Reserve(size_t(ModFileCookInfoList.Size()));
    for (const Modio::ModFileCookInfo& It : ModFileCookInfoList)
    {
        Result.Emplace(ToUnreal(It));
    }

    InternalList = Result;
}

FModioModFileCookInfoList::FModioModFileCookInfoList(const FModioPagedResult& PagedResult, TArray<FModioModFileCookInfo>&& ModFileCookList)
	: FModioPagedResult(PagedResult),
	  FModioList(MoveTemp(ModFileCookList))
{}

FModioOptionalModFileCookList::FModioOptionalModFileCookList(TOptional<FModioModFileCookInfoList>&& ModFileCookList)
	: Internal(MoveTemp(ModFileCookList))
{}
