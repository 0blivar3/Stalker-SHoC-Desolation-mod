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
        half4 Nu = tex2D(s_bump, I.tcdh);
        half4 NuE = tex2D(s_bumpX, I.tcdh);
        S.base = tbase(I.tcdh);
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
