Shader "Pixelpart/PixelpartSpriteUnlitOpaque"
{
	Properties
	{
		_MainTexture ("Main Texture", 2D) = "white" {}

		_Emission ("Emission", Vector) = (0, 0, 0, 0)

		_ColorBlendMode ("Color Blend Mode", Int) = 0
		_AlphaThreshold ("Alpha Threshold", Range(0,1)) = 0.5

		_SpriteSheetRowNumber ("Sprite Sheet Row Number", Int) = 1
		_SpriteSheetColumnNumber ("Sprite Sheet Column Number", Int) = 1
		_SpriteSheetOrigin ("Sprite Sheet Origin", Int) = 0

		_SpriteAnimationNumFrames ("Sprite Animation Num Frames", Int) = 1
		_SpriteAnimationStartFrame ("Sprite Animation Start Frame", Int) = 0
		_SpriteAnimationDuration ("Sprite Animation Duration", Float) = 1.0
		_SpriteAnimationLoop ("Sprite Animation Loop", Int) = 0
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
				float life : TEXCOORD1;
			};

			v2f vert(appdata_t IN)
			{
				v2f OUT;
				OUT.vertex = UnityObjectToClipPos(IN.vertex);
				OUT.color = IN.color;
				OUT.uv = IN.uv;
				OUT.life = IN.additional.x;

				return OUT;
			}

			sampler2D _MainTexture;

			float3 _Emission;

			int _ColorBlendMode;
			float _AlphaThreshold;

			int _SpriteSheetRowNumber;
			int _SpriteSheetColumnNumber;
			int _SpriteSheetOrigin;

			int _SpriteAnimationNumFrames;
			int _SpriteAnimationStartFrame;
			float _SpriteAnimationDuration;
			bool _SpriteAnimationLoop;

			fixed4 frag(v2f IN) : SV_Target
			{
				float2 textureCoord = Pixelpart_SpriteSheetAnimation(IN.uv, IN.life,
					_SpriteSheetOrigin, uint(_SpriteAnimationStartFrame), uint(_SpriteAnimationNumFrames),
					uint(_SpriteSheetRowNumber), uint(_SpriteSheetColumnNumber),
					_SpriteAnimationDuration, _SpriteAnimationLoop);

				fixed4 color = tex2D(_MainTexture, textureCoord);
				color = Pixelpart_Blend(color, IN.color, _ColorBlendMode);
				color.rgb += _Emission;

				clip(color.a - _AlphaThreshold);

				return color;
			}
			ENDCG
		}
	}
}
