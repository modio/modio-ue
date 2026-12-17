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
#include "Types/ModioModFileCookInfo.h"
#include "Types/ModioPagedResult.h"

#include "ModioModFileCookInfoList.generated.h"


namespace Modio
{
	class ModFileCookInfoList;
}

#if CPP
/**
 * @docpublic
 * @brief Struct to bring forward a native version of FModioModFileCookList 
 */
struct MODIO_API FModioModFileCookInfoList : public FModioPagedResult, public FModioList<TArray, FModioModFileCookInfo>
{
	/**
	 * @docpublic
	 * @brief Default constructor without parameters
	 */
	FModioModFileCookInfoList() = default;

	/**
	 * @docpublic
	 * @brief Constructor that takes an array mod file cook info and an index of paged results
	 */
	FModioModFileCookInfoList(const FModioPagedResult& PagedResult, TArray<FModioModFileCookInfo>&& ModFileCookList);

	/**
	 * @docpublic
	 * @brief Constructor that takes a mod file cook info list to store in this struct
	 */
	FModioModFileCookInfoList(const class Modio::ModFileCookInfoList& ModFileCookInfoList);
};

#else
/** 
 * @docpublic
 * @brief Strong type struct to wrap multiple ModFileCook indexed by a paged result 
 */
USTRUCT(NoExport, BlueprintType)
struct MODIO_API FModioModFileCookList
{
	/**
	 * @docpublic
	 * @brief A paged result property
	 */
	UPROPERTY()
	FModioPagedResult PagedResult;

	/**
	 * @docpublic
	 * @brief Array of mod file cook info
	 */
	UPROPERTY()
	TArray<FModioModFileCookInfo> InternalList;
};

#endif

/**
 * @docpublic
 * @brief Struct to wrap ModInfoList into an optional parameter
 */
USTRUCT(BlueprintType)
struct MODIO_API FModioOptionalModFileCookList
{
	GENERATED_BODY()
	
	/**
	 * @docpublic
	 * @brief Default constructor without parameters
	 */
	FModioOptionalModFileCookList() = default;
	
	/**
	 * @docpublic
	 * @brief Constructor with a mod file cook list parameter to initialize an instance
	 * @param ModFileCookList Optional value of a FModioModFileCookList
	 */
	FModioOptionalModFileCookList(TOptional<FModioModFileCookInfoList>&& ModFileCookList);

	/**
	 * @docpublic
	 * @brief Stored optional ModioModFileCookList
	 */
	TOptional<FModioModFileCookInfoList> Internal;
};