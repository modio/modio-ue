/*
 *  Copyright (C) 2024-2025 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Types/ModioCommonTypes.h"
#include "ModioSDK.h"

#include "Internal/ModioConvert.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModioCommonTypes)

FModioModID::FModioModID() : ModID(INDEX_NONE) {}

uint32 GetTypeHash(FModioModID ModioModId)
{
	return FCrc::MemCrc32(&ModioModId.ModID, sizeof(Modio::ModID));
}

FModioGameID::FModioGameID() : GameId(INDEX_NONE) {}

FModioGameID FModioGameID::InvalidGameID()
{
	return FModioGameID(Modio::GameID::InvalidGameID());
}

uint32 GetTypeHash(FModioGameID ModioGameId)
{
	return FCrc::MemCrc32(&ModioGameId.GameId, sizeof(Modio::GameID));
}

FModioModCollectionID::FModioModCollectionID() : ModCollectionID(INDEX_NONE) {}

uint32 GetTypeHash(FModioModCollectionID ModioModCollectionId)
{
	return FCrc::MemCrc32(&ModioModCollectionId.ModCollectionID, sizeof(Modio::ModCollectionID));
}

FModioFileMetadataID::FModioFileMetadataID() : FileMetadataID(INDEX_NONE) {}

uint32 GetTypeHash(FModioFileMetadataID FileMetadataID)
{
	return FCrc::MemCrc32(&FileMetadataID.FileMetadataID, sizeof(Modio::FileMetadataID));
}

FModioUserID::FModioUserID() : UserID(INDEX_NONE) {}

uint32 GetTypeHash(FModioUserID UserID)
{
	return FCrc::MemCrc32(&UserID.UserID, sizeof(Modio::UserID));
}

FModioApiKey::FModioApiKey(const FString& InApiKey) : ApiKey(TCHAR_TO_UTF8(*InApiKey)) {}

FModioApiKey FModioApiKey::InvalidAPIKey()
{
	return FModioApiKey(ToUnreal(*Modio::ApiKey::InvalidAPIKey()));
}

FModioEmailAddress::FModioEmailAddress(const FString& InEmailAddress, bool bInURLEncode)
	: EmailAddress(InEmailAddress.TrimStartAndEnd()), bURLEncode(bInURLEncode)
{}

FModioEmailAuthCode::FModioEmailAuthCode(const FString& InEmailAuthCode)
	: EmailAuthCode(InEmailAuthCode.TrimStartAndEnd())
{}

FModioGuid::FModioGuid(const FString& InGuid) : InternalGuid(TCHAR_TO_UTF8(*InGuid)) {}

FModioGuid FModioGuid::InvalidGuid()
{
	return FModioGuid(ToUnreal(*Modio::Guid::InvalidGuid()));
}

FModioGuid FModioGuid::GenerateGuid()
{
	return FModioGuid(ToUnreal(*Modio::Guid::GenerateGuid()));
}

FModioTokenPackID::FModioTokenPackID() {}

uint32 GetTypeHash(FModioTokenPackID ModioTokenPackId)
{
	return FCrc::MemCrc32(&ModioTokenPackId, sizeof(FModioTokenPackID));
}

uint32 GetTypeHash(FModioResourceID ModioResourceId)
{
	return FCrc::MemCrc32(&ModioResourceId.ResourceID, sizeof(int64));
}

FModioGuideID::FModioGuideID() : GuideId(INDEX_NONE) {}

FModioGuideID FModioGuideID::InvalidGuideID()
{
	return FModioGuideID(Modio::GuideID::InvalidGuideID());
}

uint32 GetTypeHash(FModioGuideID ModioGuideId)
{
	return FCrc::MemCrc32(&ModioGuideId.GuideId, sizeof(Modio::GuideID));
}