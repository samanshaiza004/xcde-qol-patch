#pragma once

#include <cstdint>

namespace xcde::qol::offsets {

constexpr std::uint64_t TitleId = 0x0100FF500E34A000ULL;

// Xenoblade Chronicles Definitive Edition v1.1.2
// Build ID: 92C78BB3DCBBC3F7A3CAF601D7B85F7A36C20907
constexpr const char* BuildId = "92C78BB3DCBBC3F7A3CAF601D7B85F7A36C20907";

namespace applet {
constexpr std::uintptr_t GameAppletUpdate = 0x001F7C0;
constexpr std::uintptr_t MeasuredDeltaCall = 0x001F7DC;
constexpr std::uintptr_t GetMeasuredDelta = 0x006E7720;
constexpr std::uintptr_t Flags = 0x204;
constexpr std::uintptr_t UpdateInfo = 0x218;
constexpr std::uintptr_t FixedDelta = 0x21C;
constexpr std::uintptr_t DeltaSeconds = 0x220;
constexpr std::uintptr_t DeltaScale = 0x224;
} // namespace applet

namespace layer {
constexpr std::uintptr_t ManagerCell = 0x013E5530;
constexpr std::uintptr_t ManagerFrameRate = 0x6C;
constexpr std::uintptr_t ManagerInvFrameRate = 0x70;
constexpr std::uintptr_t ManagerActScale = 0x80;
constexpr std::uintptr_t LayerAccManagerSetFrameRate = 0x0089A610;
} // namespace layer

namespace document {
constexpr std::uintptr_t GlobalDocumentCell = 0x013EE040;
constexpr std::uintptr_t GetMovieManager = 0x00020F80;
constexpr std::uintptr_t GameControllerFromRoot = 0x680;
} // namespace document

namespace movie {
constexpr std::uintptr_t MovieManagerIsPlaying = 0x0004F6C0;
constexpr std::uintptr_t InternalPlayer = 0x18;
} // namespace movie

namespace game_controller {
constexpr std::uintptr_t IsEventViewer = 0x0012C8C0;
constexpr std::uintptr_t EventViewerFlag = 0x213;
} // namespace game_controller

namespace dev_graph {
constexpr std::uintptr_t GetVSync = 0x00683010;
constexpr std::uintptr_t SetVSync = 0x00683DF0;
constexpr std::uintptr_t CurrentIntervalPtr = 0x013EFCD0;
constexpr std::uintptr_t PreviousIntervalPtr = 0x013EFD00;
constexpr std::uintptr_t SingletonCell = 0x013EFBA8;
constexpr std::uintptr_t ObjectInterval = 0x314;
} // namespace dev_graph

namespace drs {
constexpr std::uintptr_t SetVariableResolution = 0x000596E0;
constexpr std::uintptr_t IsVariableResolution = 0x00059720;
constexpr std::uintptr_t SetAutoReduction = 0x00761350;
constexpr std::uintptr_t IsAutoReduction = 0x00761360;
} // namespace drs

namespace nvn {
constexpr std::uintptr_t Resolver = 0x00B2B520;
constexpr std::uintptr_t QueuePresentTexture = 0x01B69450;
constexpr std::uintptr_t WindowBuilderSetPresentInterval = 0x01B69480;
constexpr std::uintptr_t WindowInitialize = 0x01B694C0;
constexpr std::uintptr_t WindowAcquireTexture = 0x01B694D8;
constexpr std::uintptr_t WindowGetNativeWindow = 0x01B694E0;
constexpr std::uintptr_t WindowGetPresentInterval = 0x01B694E8;
constexpr std::uintptr_t WindowSetPresentInterval = 0x01B694F0;
} // namespace nvn

} // namespace xcde::qol::offsets
