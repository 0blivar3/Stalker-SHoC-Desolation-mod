#ifndef SLOAD_H
#define SLOAD_H

#include "common.h"

//////////////////////////////////////////////////////////////////////////////////////////
// Bumped surface loader
//////////////////////////////////////////////////////////////////////////////////////////
struct surface_bumped
{
        half4 base;
        half3 normal;
        half gloss;
        half height;
};

#ifdef DBG_TMAPPING
half4 tbase(float2 tc)
{
        float2 tile = max(ddx(tc), ddy(tc));
        return (1 - max(tile.x, tile.y));
}
#else
half4 tbase(float2 tc)
{
        return tex2D(s_base, tc);
}
#endif

surface_bumped sload_i(p_bumped I)
{
        surface_bumped S;
        float2 tc = I.tcdh;
        half4 NuE = tex2D(s_bumpX, tc);

#ifdef USE_PARALLAX
        // The rows of M are the tangent basis transformed into eye space.
        // Project the eye-space view vector back into tangent space.
        float3 view_eye = -I.position.xyz;
        float3 view_ts = float3(dot((float3)I.M1, view_eye),
                                dot((float3)I.M2, view_eye),
                                dot((float3)I.M3, view_eye));
        view_ts = normalize(view_ts);

        // Keep a restrained amount of depth when viewed head-on and
        // increase it smoothly toward grazing angles.
        float grazing = 1.0f - saturate(abs(view_ts.z));
        float angle_scale = 0.35f + 0.65f * grazing;
        float distance_fade = 1.0f - saturate((length(I.position.xyz) - 6.0f) / 26.0f);
        float view_z = max(abs(view_ts.z), 0.35f);

        // NuE.z is the height component already used by the original bump loader.
        float height_delta = (float)NuE.z - 0.5f;
        float2 parallax_offset = (view_ts.xy / view_z) *
                                 (height_delta * PARALLAX_H * angle_scale * distance_fade);

        // Limit extreme offsets to reduce UV swimming and edge artifacts.
        parallax_offset = clamp(parallax_offset, -0.025f, 0.025f);
        tc += parallax_offset;

        // Re-sample the packed bump data at the displaced coordinates.
        NuE = tex2D(s_bumpX, tc);
#endif

        half4 Nu = tex2D(s_bump, tc);
        S.base = tbase(tc);
        S.normal = Nu.wzyx + (NuE.xyz - 1.0h);
        S.gloss = Nu.x * Nu.x;
        S.height = NuE.z;

#ifdef USE_TDETAIL
        half4 detail = tex2D(s_detail, I.tcdbump);
        S.base.rgb = S.base.rgb * detail.rgb * 2;
        S.gloss = S.gloss * detail.w * 2;
#endif
        return S;
}

surface_bumped sload(p_bumped I)
{
        surface_bumped S = sload_i(I);
        S.normal.z *= 0.5;
        return S;
}

#endif
