Shader "Pixelpart/PixelpartTrailUnlitOpaque"
{
	Properties
	{
		_MainTexture ("Main Texture", 2D) = "white" {}

		_Emission ("Emission", Vector) = (0, 0, 0, 0)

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

		Lighting Off
		Cull Off
		ZWrite On
		Blend Off

		Pass
		{
			CGPROGRAM
			#pragma vertex vert
			#pragma fragment frag

			#include "PixelpartCommon.cginc"

			struct appdata_t
			{
				float4 vertex : POSITION;
				float4 color : COLOR;
				float2 uv : TEXCOORD0;
				float4 velocity : TEXCOORD1;
				float4 additional : TEXCOORD2;
			};

			struct v2f
			{
				float4 vertex : SV_POSITION;
				fixed4 color : COLOR;
				float2 uv : TEXCOORD0;
			};

			v2f vert(appdata_t IN)
			{
				v2f OUT;
				OUT.vertex = UnityObjectToClipPos(IN.vertex);
				OUT.color = IN.color;
				OUT.uv = IN.uv;

				return OUT;
			}

			sampler2D _MainTexture;

			float3 _Emission;

			int _ColorBlendMode;
			float _AlphaThreshold;

			fixed4 frag(v2f IN) : SV_Target
			{
				fixed4 color = tex2D(_MainTexture, IN.uv);
				color = Pixelpart_Blend(color, IN.color, _ColorBlendMode);
				color.rgb += _Emission;

				clip(color.a - _AlphaThreshold);

				return color;
			}
			ENDCG
		}
	}
}
