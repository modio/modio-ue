/*
 *  Copyright (C) 2024-2025 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once

#include "Types/ModioAuthenticationParams.h"
#include "Types/ModioCommonTypes.h"
#include "Types/ModioFilterParams.h"
#include "Types/ModioInitializeOptions.h"

#include "ModioSettings.generated.h"

/**
 * @docpublic
 * @brief Settings that can be configured per project that generally don't change during the run of a game
 */
UCLASS(Config = Game, defaultconfig)
class MODIO_API UModioSettings : public UObject
{
	GENERATED_BODY()

public:
	UModioSettings();

	/** Game id that can be found in your game configuration page on the mod.io site. Unique per environment  */
	UPROPERTY(EditDefaultsOnly, config, Category = "Project")
	int64 GameId;

	/** ApiKey that can be found in your game configuration page on the mod.io site. Unique per environment  */
	UPROPERTY(EditDefaultsOnly, config, Category = "Project")
	FString ApiKey;

	/** If your game is configured to be running on either mod.io or test.mod.io. Recommended is to first create your
	 * game on test.mod.io as only you and your team can see it there */
	UPROPERTY(EditDefaultsOnly, config, Category = "Project")
	EModioEnvironment Environment = EModioEnvironment::Test;

	/** What's the default log level you are interested in */
	UPROPERTY(EditDefaultsOnly, config, Category = "Project")
	EModioLogLevel LogLevel;

	/** The default portal to use.*/
	UPROPERTY(EditDefaultsOnly, config, Category = "Project")
	EModioPortal DefaultPortal = EModioPortal::None;

	/** Run the mod.io plugin on a managed background thread. Enabling this will spin up a new thread which
	 * automatically calls RunPendingHandlers for you. Refer to the documentation for more information about this
	 * option. */
	UPROPERTY(EditDefaultsOnly, config, Category = "Project")
	bool bUseBackgroundThread = false;

	// TODO: These properties probably should go into ModioUISettings instead

	/**
	 * The maximum number of reattempts the Mod Menu will make on any network operation
	 */
	UPROPERTY(EditDefaultsOnly, config, Category = "Network")
	int32 GlobalRetryLimit = 3;

	/**
	 * The string table asset which stores localization data for the plugin (user-facing strings for enums, etc)
	 */
	UPROPERTY(EditDefaultsOnly, config, Category = "Localization", meta = (MetaClass = "/Script/Engine.StringTable"))
	FSoftObjectPath LocalizationStringTable;

	/**
	 * If enabled, default implementations of Monetization-related UI components will be visible and interactable in
	 * mod.io UI templates
	 */
	UPROPERTY(EditDefaultsOnly, config, Category = "Feature Flags",
			  meta = (DisplayName = "Enable Monetization widgets in UI"))
	bool bEnableMonetizationFeature;

	/**
	 * If enabled, default implementations of Monetization-related UI components will display prices in fiat currency
	 * instead of virtual currencies
	 */
	UPROPERTY(EditDefaultsOnly, config, Category = "Feature Flags",
			  meta = (DisplayName = "Display fiat pricing in UI", EditCondition = "bEnableMonetizationFeature",
					  EditConditionHides = "true"))
	bool bEnableFiatCurrencyFeature;

	/**
	 * If enabled, the UUGCSubsystem can manage mod enabled/disable state, if a valid IModEnabledStateProvider has been
	 * set via SetUGCEnabledStateProvider so you can persist the state appropriately If this is disabled, enable/disable
	 * widgets in the UI will be hidden
	 */
	UPROPERTY(EditDefaultsOnly, config, Category = "Feature Flags",
			  meta = (DisplayName = "Enable Mod Enable/Disable support"))
	bool bEnableModEnableDisableFeature;

	/**
	 * If enabled, widgets in mod.io UI templates will allow users to attempt to downvote mods. If downvoting is not
	 * enabled on the mod.io dashboards such votes will not be recorded
	 */
	UPROPERTY(EditDefaultsOnly, config, Category = "Feature Flags",
			  meta = (DisplayName = "Enable Mod Downvoting in UI"))
	bool bEnableModDownvoteFeature;

	/**
	 * If enabled, widgets in mod.io UI templates will show mod collection relevant widgets and content.
	 */
	UPROPERTY(EditDefaultsOnly, config, Category = "Feature Flags",
		meta = (DisplayName = "Enable Mod Collections in UI"))
	bool bEnableModCollectionsFeature;

	/**
	 * If you intend to sell Premium Currency through the relevant platform store, this Map is used to invoke the platform-native storefront on the given platform(s).
	 * See the monetization documentation for more info.
	 */
	UPROPERTY(EditDefaultsOnly, config, Category = "Monetization",
			  meta = (EditCondition = "bEnableMonetizationFeature", EditConditionHides = "true"))
	TMap<EModioPortal, FString> PlatformIdentifiers;


	/** Override GameId. */
	TOptional<int32> OverrideGameId;

	/** Override API Key. */
	TOptional<FString> OverrideApiKey;

	/** Override Metrics Secret Key. */
	TOptional<FString> OverrideMetricsSecretKey;

	/** Override game environment. */
	TOptional<EModioEnvironment> OverrideGameEnvironment;

	/** Override portal. */
	TOptional<EModioPortal> OverridePortal;

	/** Override URL. */
	TOptional<FString> OverrideUrl;

	/** Override Session ID. */
	TOptional<FString> OverrideSessionID;

	/** Override for mod storage quota in megabytes (minimum 25 MB). */
	TOptional<int32> OverrideModStorageQuotaMB;

	/** Override for cache storage quota in megabytes (minimum 25 MB). */
	TOptional<int32> OverrideCacheStorageQuotaMB;

	/** Override the minimum cache storage index to use.  */
	TOptional<int32> OverrideMinCacheIndex;

	/** Override the maximum cache storage index to use.  */
	TOptional<int32> OverrideMaxCacheIndex;

	/** Override the size of the maximum size of a cache storage index area */
	TOptional<int32> OverrideMaxCacheStorageIndexSizeBytes;

	/** Override override the size of the maximum size of a cache storage index area. */
	TOptional<int32> OverrideMaxJournalAllocationSizeBytes;

	/** Override to enable or disable throttling of writes */
	TOptional<int32> OverrideThrottleWrites;

	/** Override the number of bytes allowed to be written within a one minute period, averaged over OverrideWriteLimitDurationMinutes */
	TOptional<int32> OverrideWriteSizeLimitPerMinute;

	/** Override the number of writes allowed within a one minute period, averaged over OverrideWriteLimitDurationMinutes */
	TOptional<int32> OverrideWriteCountLimitPerMinute;

	/** Override how many minutes over which the write limit allowance is calculated. */
	TOptional<int32> OverrideWriteLimitDurationMinutes;

	/** Override override the write limit allowance percentage allowance */
	TOptional<double> OverrideWriteAllowanceThreshold;

private:
	#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	#endif
};