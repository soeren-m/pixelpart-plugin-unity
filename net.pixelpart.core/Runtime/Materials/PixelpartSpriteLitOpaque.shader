Shader "Pixelpart/PixelpartSpriteLitOpaque"
{
	Properties
	{
		_MainTexture ("Main Texture", 2D) = "white" {}

		_Emission ("Emission", Vector) = (0, 0, 0, 0)
		_Roughness ("Roughness", Float) = 0.5
		_Metallic ("Metallic", Float) = 0.0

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
			float life;
		};

		void vert(inout appdata_full IN, out Input OUT)
		{
			UNITY_INITIALIZE_OUTPUT(Input, OUT);

			OUT.color = IN.color;
			OUT.life = IN.texcoord2.x;
		}

		sampler2D _MainTexture;

		float3 _Emission;
		float _Roughness;
		float _Metallic;

		int _ColorBlendMode;
		float _AlphaThreshold;

		int _SpriteSheetRowNumber;
		int _SpriteSheetColumnNumber;
		int _SpriteSheetOrigin;

		int _SpriteAnimationNumFrames;
		int _SpriteAnimationStartFrame;
		float _SpriteAnimationDuration;
		bool _SpriteAnimationLoop;

		void surf(Input IN, inout SurfaceOutputStandard OUT)
		{
			float2 textureCoord = Pixelpart_SpriteSheetAnimation(IN.uv_MainTexture, IN.life,
				_SpriteSheetOrigin, uint(_SpriteAnimationStartFrame), uint(_SpriteAnimationNumFrames),
				uint(_SpriteSheetRowNumber), uint(_SpriteSheetColumnNumber),
				_SpriteAnimationDuration, _SpriteAnimationLoop);

			fixed4 color = tex2D(_MainTexture, textureCoord);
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
