#ifndef SLOAD_H
#define SLOAD_H

#include "common.h"

//////////////////////////////////////////////////////////////////////////////////////////
// Bumped surface loader                //
//////////////////////////////////////////////////////////////////////////////////////////
struct        surface_bumped
{
        half4         	base;
        half3         	normal;
        half         	gloss;
        half         	height;
};

#ifdef         DBG_TMAPPING
half4   tbase                 (float2 tc)        {
        float2                 tile                 = max(ddx(tc),ddy(tc));
        return                 (1-max(tile.x,tile.y));        //*tex2D        (s_base,         tc);
}
#else
half4   tbase                 (float2 tc)        {
        return                 tex2D                (s_base,         tc);
}
#endif

#ifdef         USE_PARALLAX
surface_bumped                sload_i         ( p_bumped I)        // + texld, mad, nrm(3), mad  = 1+1+3+1 = 6, 15+6=21, OK
{
        surface_bumped      S;
        // POM 2.0: adaptive fixed upper bound for legacy ps_3_0 compatibility.
        // Height is stored in s_bumpX.a; convert it to surface depth.
        float3 view_dir = normalize((float3)I.eye);
        float view_angle = 1.0f - saturate(abs(view_dir.z));
        float step_count = lerp(6.0f, 12.0f, view_angle);

        // Fade the effect with camera distance to avoid distant texture swimming.
        float distance_fade = 1.0f - saturate((length((float3)I.eye) - 8.0f) / 24.0f);
        float pom_scale = PARALLAX_H * distance_fade;

        float2 current_tc = I.tcdh;
        float2 previous_tc = current_tc;
        float current_layer = 0.0f;
        float previous_layer = 0.0f;
        float surface_depth = 1.0f - tex2D(s_bumpX, current_tc).w;
        float previous_surface_depth = surface_depth;
        float2 ray_step = (view_dir.xy / max(abs(view_dir.z), 0.12f)) *
                          (pom_scale / step_count);

        [unroll]
        for (int pom_step = 0; pom_step < 12; ++pom_step)
        {
                if (pom_step < step_count && current_layer < surface_depth)
                {
                        previous_tc = current_tc;
                        previous_layer = current_layer;
                        previous_surface_depth = surface_depth;
                        current_tc += ray_step;
                        current_layer += 1.0f / step_count;
                        surface_depth = 1.0f - tex2D(s_bumpX, current_tc).w;
                }
        }

        // Linear refinement between the last two ray samples.
        float after_depth = surface_depth - current_layer;
        float before_depth = previous_surface_depth - previous_layer;
        float blend_weight = saturate(after_depth / (after_depth - before_depth + 0.0001f));
        float2 new_tc = lerp(current_tc, previous_tc, blend_weight);

        // Low-cost parallax self-shadow: four height samples toward the sun.
        float3 light_ts = float3(dot(-L_sun_dir_e, I.M1),
                                 dot(-L_sun_dir_e, I.M2),
                                 dot(-L_sun_dir_e, I.M3));
        half pom_shadow = 0.0h;
        if (light_ts.z > 0.05f && distance_fade > 0.01f)
        {
                [unroll]
                for (int shadow_step = 1; shadow_step <= 4; ++shadow_step)
                {
                        float shadow_fraction = shadow_step * 0.20f;
                        float2 shadow_tc = new_tc +
                                (light_ts.xy / max(light_ts.z, 0.15f)) *
                                (pom_scale * shadow_fraction);
                        float hit_depth = 1.0f - tex2D(s_bumpX, new_tc).w;
                        float shadow_ray_depth = max(0.0f, hit_depth - shadow_fraction * 0.10f);
                        float shadow_surface_depth = 1.0f - tex2D(s_bumpX, shadow_tc).w;
                        pom_shadow = max(pom_shadow,
                                (half)(shadow_surface_depth + 0.015f < shadow_ray_depth));
                }
        }                //
        half4       Nu      =       tex2D		(s_bump,         new_tc);                // IN:  normal.gloss
        half4       NuE     =       tex2D      	(s_bumpX,       new_tc);                // IN:         normal_error.height
        S.base              =       tbase                (new_tc);                                // IN:  rgb.a
        S.normal            = 		Nu.wzyx + (NuE.xyz - 1.0h);							 // (Nu.wzyx - .5h) + (E-.5)
        S.gloss             =       Nu.x*Nu.x	;
        S.base.rgb          *=      lerp(1.0h, 0.72h, pom_shadow);                                        //        S.gloss             =        Nu.x*Nu.x;
        S.height            =       NuE.z       ;

#ifdef        USE_TDETAIL
        half4       detail  =		tex2D(s_detail,I.tcdbump)        	;
        S.base.rgb          =		S.base.rgb     * detail.rgb*2		;
        S.gloss             =  		S.gloss * detail.w * 2				;
#endif

        return                S;
}
#else
surface_bumped                sload_i         ( p_bumped I)
{
        surface_bumped        S;
          half4 Nu 			=		tex2D                (s_bump, I.tcdh);                        // IN:  normal.gloss
        half4 NuE           =		tex2D                (s_bumpX,I.tcdh);                        // IN:         normal_error.height
        S.base              =		tbase                (I.tcdh)		;                         // IN:  rgb.a
        S.normal            =		Nu.wzyx + (NuE.xyz - 1.0h)			;
        S.gloss             =		Nu.x*Nu.x							;                         //        S.gloss             =        Nu.x*Nu.x;
        S.height            = 		NuE.z;

#ifdef        USE_TDETAIL
        half4 detail		=        tex2D(s_detail,I.tcdbump)    ;
        S.base.rgb          =      	S.base.rgb*detail.rgb        	*2      ;
        S.gloss             =  		S.gloss * detail.w * 2			;
#endif
        return              S;
}
#endif

surface_bumped              sload                 ( p_bumped I)
{
        surface_bumped      S   = sload_i	(I);
		S.normal.z			*=	0.5;		//. make bump twice as contrast (fake, remove me if possible)

        return              S;
}

#endif
