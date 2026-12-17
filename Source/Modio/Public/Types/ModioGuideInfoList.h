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

#include "Types/ModioList.h"
#include "Types/ModioGuideInfo.h"
#include "Types/ModioPagedResult.h"

#include "ModioGuideInfoList.generated.h"

namespace Modio
{
	class GuideInfoList;
}

#if CPP
/**
 * @docpublic
 * @brief Struct to bring forward a native version of FModioGuideInfoList
 */
struct MODIO_API FModioGuideInfoList : public FModioPagedResult, public FModioList<TArray, FModioGuideInfo>
{
	/**
	 * @docpublic
	 * @brief Default constructor without parameters
	 */
	FModioGuideInfoList() = default;

	/**
	 * @docpublic
	 * @brief Constructor that takes an array of Guide info and an index of paged results
	 * @param PagedResult A paged result object
	 * @param GuideInfoList A list of Guide info to store
	 */
	FModioGuideInfoList(const FModioPagedResult& PagedResult, TArray<FModioGuideInfo>&& GuideInfoList);

	/**
	 * @docpublic
	 * @brief Constructor that takes a Guide info list to store in this struct
	 * @param GuideInfoList A Modio::GuideInfoList object to wrap
	 */
	FModioGuideInfoList(const class Modio::GuideInfoList& GuideInfoList);
};

#else
/**
 * @docpublic
 * @brief Strong type struct to wrap multiple GuideInfo indexed by a paged result
 */
USTRUCT(NoExport, BlueprintType)
struct MODIO_API FModioGuideInfoList
{
	GENERATED_BODY()

	/**
	 * @brief A paged result property
	 */
	UPROPERTY()
	FModioPagedResult PagedResult;

	/**
	 * @brief Array of Guide info
	 */
	UPROPERTY()
	TArray<FModioGuideInfo> InternalList;
};

#endif

/**
 * @docpublic
 * @brief Struct to wrap GuideInfoList into an optional parameter
 */
USTRUCT(BlueprintType)
struct MODIO_API FModioOptionalGuideInfoList
{
	GENERATED_BODY()

	/**
	 * @brief Default constructor without parameters
	 */
	FModioOptionalGuideInfoList() = default;

	/**
	 * @docpublic
	 * @brief Constructor with a Guide info list parameter to initialize an instance
	 * @param GuideInfoList An optional value of a FModioGuideInfoList
	 */
	FModioOptionalGuideInfoList(TOptional<FModioGuideInfoList>&& GuideInfoList);

	/**
	 * @brief Stored optional ModioGuideInfoList
	 */
	TOptional<FModioGuideInfoList> Internal;
};