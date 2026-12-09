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
        // Parallax Occlusion Mapping: march through the height field in tangent space.
        // Eight fixed steps keep the shader-model-3.0 path predictable on legacy X-Ray R2.
        const int   POM_STEPS = 8;
        const float POM_LAYER_STEP = 1.0f / 8.0f;
        float3      view_dir = normalize(float3(I.eye));
        float2      ray_step = (view_dir.xy / max(abs(view_dir.z), 0.15f)) *
                               (PARALLAX_H / 8.0f);
        float2      current_tc = I.tcdh;
        float2      previous_tc = current_tc;
        float       current_layer = 0.0f;
        float       previous_layer = 0.0f;
        float       surface_depth = 1.0f - tex2D(s_bumpX, current_tc).w;
        float       previous_surface_depth = surface_depth;

        [unroll]
        for (int pom_step = 0; pom_step < POM_STEPS; ++pom_step)
        {
                if (current_layer >= surface_depth)
                        break;

                previous_tc = current_tc;
                previous_layer = current_layer;
                previous_surface_depth = surface_depth;

                current_tc += ray_step;
                current_layer += POM_LAYER_STEP;
                surface_depth = 1.0f - tex2D(s_bumpX, current_tc).w;
        }

        // Refine the last march interval to reduce visible layer stepping.
        float after_depth = surface_depth - current_layer;
        float before_depth = previous_surface_depth - previous_layer;
        float blend_denom = after_depth - before_depth;
        float blend_weight = saturate(after_depth / (blend_denom + 0.0001f));
        float2 new_tc = lerp(current_tc, previous_tc, blend_weight);
        half4       Nu      =       tex2D		(s_bump,         new_tc);                // IN:  normal.gloss
        half4       NuE     =       tex2D      	(s_bumpX,       new_tc);                // IN:         normal_error.height
        S.base              =       tbase                (new_tc);                                // IN:  rgb.a
        S.normal            = 		Nu.wzyx + (NuE.xyz - 1.0h);							 // (Nu.wzyx - .5h) + (E-.5)
        S.gloss             =       Nu.x*Nu.x	;                                        //        S.gloss             =        Nu.x*Nu.x;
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
