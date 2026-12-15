#pragma once

#include <RE/Skyrim.h>

#include <cstdint>
#include <string>
#include <vector>

namespace MTFPulse::skee_bridge {

    // Handshake with SKEE/NiOverride. Call from the SKSE kPostLoad
    // messaging callback — SKEE registers its InterfaceExchange listener
    // on its own kPostLoad, and SKSE delivers kPostLoad to plugins in
    // registration order, so by the time our handler runs SKEE is ready
    // to respond.
    //
    // Returns true if the IOverrideInterface was acquired. Logs to spdlog
    // either way.
    bool Init();

    bool IsReady();

    // Write a single emissive-multiple value to one body overlay node.
    // No-op (returns false) if the bridge isn't initialized or actor is
    // null. `nodeName` example: "ovl0", "ovl1", ... mirroring NiOverride's
    // body overlay slot naming used by the Papyrus path.
    //
    // Internally maps to:
    //   IOverrideInterface::SetNodeProperty(refr, firstPerson=false,
    //       nodeName, key=kParam_ShaderEmissiveMultiple, index=0xFF,
    //       SetVariant{float}, immediate=true)
    bool WriteEmissiveMult(RE::Actor* actor, bool isFemale, const char* nodeName, float mult);

    // Write the per-shader alpha value [0..1]. Same SetNodeProperty path as
    // WriteEmissiveMult but with key = kParam_ShaderAlpha. Used by the
    // pulse roster's transition lerp to cross-fade overlay visibility.
    bool WriteAlpha(RE::Actor* actor, bool isFemale, const char* nodeName, float alpha);

    // Write the per-shader tint color (packed 0x00RRGGBB). Used by the
    // transition lerp to cross-fade between tier tints (e.g. black → white
    // over the transition duration).
    bool WriteTint(RE::Actor* actor, bool isFemale, const char* nodeName, std::int32_t rgb);

    // Write the per-shader emissive color (packed 0x00RRGGBB). Same path
    // as WriteTint with key = kParam_ShaderEmissiveColor. Cross-fading
    // this avoids the "snap to white" artifact when transitioning from a
    // colored emissive (red/green/blue) to a tier with a neutral emissive
    // color (which gets multiplied by the still-fading em_mult on the
    // first frames of the lerp).
    bool WriteEmissiveColor(RE::Actor* actor, bool isFemale, const char* nodeName, std::int32_t rgb);

    // Glossiness (kParam_ShaderGlossiness) and specular strength
    // (kParam_ShaderSpecularStrength). MTF previously toggled these from
    // Papyrus via _applyOverlayDeferred: gloss=5/spec=1 for emissive tiers,
    // gloss=0/spec=0 for matte tiers. With V4 cross-fade, that store-based
    // toggle fired INSTANTLY on tier change while C++ Tick was still
    // lerping em_mult from high → 0, leaving the shader in a "high
    // emissive + zero glossiness" combo that rendered black for the whole
    // transition window. Tick now derives both from the current frame's
    // em_no_flash, so they stay synced with em throughout the lerp.
    bool WriteGlossiness(RE::Actor* actor, bool isFemale, const char* nodeName, float gloss);
    bool WriteSpecular(RE::Actor* actor, bool isFemale, const char* nodeName, float spec);


    // v0.7.3: batched overlay stamp for Papyrus' _drawOverlayForActorAt.
    // Writes into the SKEE override STORE (AddNodeOverride, like Papyrus'
    // NiOverride.AddNodeOverride*(..., persist=true)); the caller still runs
    // one NiOverride.ApplyNodeOverrides afterwards. For layer i < textures:
    // texture (key 9 / index 0) plus gloss / spec sheen keyed off alpha. For
    // the rest of [baseSlot, baseSlot + reserved): the same "off" values as
    // Papyrus' _clearOverlayDeferred, skipped when the stored texture is
    // already the blank default. Returns 1 when handled, or -1 when the
    // store API isn't available (legacy v1 SKEE) so the caller can fall back
    // to the per-call Papyrus path. (A DLL without this native returns the
    // Papyrus default 0, which callers also treat as "fall back".)
    std::int32_t StampOverlayLayers(RE::Actor* actor, bool isFemale, const std::string& area,
                                    std::int32_t baseSlot, std::int32_t reserved,
                                    const std::vector<std::string>& textures,
                                    const std::vector<float>& alphas);

}  // namespace MTFPulse::skee_bridge
