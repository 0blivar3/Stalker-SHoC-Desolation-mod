#ifndef	LMODEL_H
#define LMODEL_H

#include "common.h"
	#ifndef USE_F32
//////////////////////////////////////////////////////////////////////////////////////////
// Legacy X-Ray material-LUT lighting. Kept unchanged for maximum compatibility.
half4 plight_infinity(half m, half3 point, half3 normal, half3 light_direction)
{
    half3 N = normal;
    half3 V = -normalize(point);
    half3 L = -light_direction;
    half3 H = normalize(L + V);
    return tex3D(s_material, half3(dot(L, N), dot(H, N), m));
}

half4 plight_infinity2(half m, half3 point, half3 normal, half3 light_direction)
{
    half3 N = normal;
    half3 V = -normalize(point);
    half3 L = -light_direction;
    half3 H = normalize(L + V);
    half3 R = reflect(-V, N);
    half specular = saturate(dot(H, N));
    specular *= saturate(dot(-V, R));
    half4 result = tex3D(s_material, half3(dot(L, N), specular, m));
    result.w = pow(saturate(specular), 4);
    return result;
}

half4 plight_local(half m, half3 point, half3 normal, half3 light_position,
                   half light_range_rsq, out float rsqr)
{
    half3 N = normal;
    half3 L2P = point - light_position;
    half3 V = -normalize(point);
    half3 L = -normalize(L2P);
    half3 H = normalize(L + V);
    rsqr = dot(L2P, L2P);
    half attenuation = saturate(1.0h - rsqr * light_range_rsq);
    half4 light = tex3D(s_material, half3(dot(L, N), dot(H, N), m));
    return attenuation * light;
}
#else
//////////////////////////////////////////////////////////////////////////////////////////
// Desolation Float32-compatible path.
// This intentionally uses the engine's existing material LUT instead of the
// previously bundled third-party Cook-Torrance implementation.
half4 plight_infinity(half m, half3 point, half3 normal, half4 light_dir)
{
    half3 N = normalize(normal);
    half3 V = -normalize(point);
    half3 L = -normalize(light_dir.xyz);
    half3 H = normalize(L + V);
    return tex3D(s_material, half3(dot(L, N), dot(H, N), m));
}

half4 plight_infinity2(half m, half3 point, half3 normal, half4 light_dir,
                       float3 X, float4 C0)
{
    half3 N = normalize(normal);
    half3 V = -normalize(point);
    half3 L = -normalize(light_dir.xyz);
    half3 H = normalize(L + V);
    return tex3D(s_material, half3(dot(L, N), dot(H, N), m));
}

half4 plight_local(half m, half3 point, half3 normal, half4 light_position,
                   half light_range_rsq, out float rsqr)
{
    half3 N = normalize(normal);
    half3 L2P = point - light_position.xyz;
    half3 V = -normalize(point);
    half3 L = -normalize(L2P);
    half3 H = normalize(L + V);
    rsqr = dot(L2P, L2P);
    half attenuation = saturate(1.0h - rsqr * light_range_rsq);
    half4 light = tex3D(s_material, half3(dot(L, N), dot(H, N), m));
    return attenuation * light;
}

half4 plight_local2(half m, half3 point, half3 normal, half4 light_position,
                    half light_range_rsq, out float rsqr, float3 X, float4 C0)
{
    return plight_local(m, point, normal, light_position, light_range_rsq, rsqr);
}
half4	blendp	(half4	value, float4 	tcp)    		{
	#ifndef FP16_BLEND  
		value 	+= (half4)tex2Dproj 	(s_accumulator, tcp); 	// emulate blend
	#endif
	return 	value	;
}
half4	blend	(half4	value, float2 	tc)			{
	#ifndef FP16_BLEND  
		value 	+= (half4)tex2D 	(s_accumulator, tc); 	// emulate blend
	#endif
	return 	value	;
}

#endif
