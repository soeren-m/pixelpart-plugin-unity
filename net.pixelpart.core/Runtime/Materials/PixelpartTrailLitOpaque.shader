Shader "Pixelpart/PixelpartTrailLitOpaque"
{
	Properties
	{
		_MainTexture ("Main Texture", 2D) = "white" {}

		_Emission ("Emission", Vector) = (0, 0, 0, 0)
		_Roughness ("Roughness", Float) = 0.5
		_Metallic ("Metallic", Float) = 0.0

		_ColorBlendMode ("Color Blend Mode", Int) = 0
		_AlphaThreshold ("Alpha Threshold", Range(0,1)) = 0.5
	}

	SubShader
	{
		Tags
		{
			"RenderType" = "TransparentCutout"
			"Queue" = "AlphaTest"
			"IgnoreProjector" = "True"
			"PreviewType" = "Plane"
		}

		Cull Off
		ZWrite On
		Blend Off

		CGPROGRAM
		#pragma target 3.0
		#pragma surface surf Standard alpha:blend vertex:vert

		#include "PixelpartCommon.cginc"

		struct Input
		{
			float4 color : COLOR;
			float2 uv_MainTexture;
		};

		void vert(inout appdata_full IN, out Input OUT)
		{
			UNITY_INITIALIZE_OUTPUT(Input, OUT);

			OUT.color = IN.color;
		}

		sampler2D _MainTexture;

		float3 _Emission;
		float _Roughness;
		float _Metallic;

		int _ColorBlendMode;
		float _AlphaThreshold;

		void surf(Input IN, inout SurfaceOutputStandard OUT)
		{
			fixed4 color = tex2D(_MainTexture, IN.uv_MainTexture);
			color = Pixelpart_Blend(color, IN.color, _ColorBlendMode);

			clip(color.a - _AlphaThreshold);

			OUT.Albedo = color.rgb;
			OUT.Alpha = color.a;
			OUT.Emission = _Emission;
			OUT.Smoothness = 1.0 - _Roughness;
			OUT.Metallic = _Metallic;
		}
		ENDCG
	}
}
