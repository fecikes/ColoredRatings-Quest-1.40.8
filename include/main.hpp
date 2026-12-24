#pragma once

#include "scotland2/shared/loader.hpp"

#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-functions.hpp"
#include "beatsaber-hook/shared/utils/logging.hpp"

#include "paper2_scotland2/shared/logger.hpp"

#include "_config.hpp"

// Logger context for INSTALL_HOOK
constexpr auto PaperLogger = Paper::ConstLoggerContext("ColoredRatings");

#define CR_TAG "ColoredRatings"
#define INFO(str, ...) Paper::Logger::fmtLogTag<Paper::LogLevel::INF>(str, CR_TAG __VA_OPT__(, __VA_ARGS__))
#define ERROR(str, ...) Paper::Logger::fmtLogTag<Paper::LogLevel::ERR>(str, CR_TAG __VA_OPT__(, __VA_ARGS__))
#define DEBUG(str, ...) Paper::Logger::fmtLogTag<Paper::LogLevel::DBG>(str, CR_TAG __VA_OPT__(, __VA_ARGS__))
#define WARNING(str, ...) Paper::Logger::fmtLogTag<Paper::LogLevel::WRN>(str, CR_TAG __VA_OPT__(, __VA_ARGS__))
