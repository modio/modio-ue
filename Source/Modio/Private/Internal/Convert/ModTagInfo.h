/*
 *  Copyright (C) 2024-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once

/// @brief `Modio::ModTagInfo` is an alias for `Modio::TagInfo`, so a second `ToUnreal` overload cannot exist for it.
/// This header is retained so existing includes keep working. The conversion itself lives in Convert/TagInfo.h and
/// produces an `FModioTagInfo`.
#include "Internal/Convert/TagInfo.h"
#include "Types/ModioModTagInfo.h"
