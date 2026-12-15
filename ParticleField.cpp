#include <FFGLSDK.h>
#include <chrono>
using namespace ffglex;

enum { P_DENSITY, P_SPEED, P_SCALE, P_TRAIL, P_HUE, P_COUNT };

static const char vertexShaderCode[] = R"(#version 410 core
uniform vec2 MaxUV;
layout( location = 0 ) in vec4 vPosition;
layout( location = 1 ) in vec2 vUV;
out vec2 uv;
void main()
{
	gl_Position = vPosition;
	uv = vUV * MaxUV;
}
)";

static const char fragmentShaderCode[] = R"(#version 410 core
uniform float Time;
uniform vec2 Res;
uniform float Density;
uniform float Speed;
uniform float Scale;
uniform float Trail;
uniform float Hue;
in vec2 uv;
out vec4 fragColor;

float h21( vec2 p )
{
	p = fract( p * vec2( 123.34, 456.21 ) );
	p += dot( p, p + 45.32 );
	return fract( p.x * p.y );
}

vec2 flowDir( vec2 p, float t )
{
	float s = 0.5 + Scale * 3.0;
	float a = sin( p.x * s + t * 0.6 ) + sin( p.y * 1.3 * s - t * 0.4 )
	        + 0.7 * sin( ( p.x + p.y ) * 0.7 * s + t * 0.3 )
	        + 0.5 * cos( p.x * 1.7 * s - p.y * 1.1 * s + t * 0.2 );
	a *= 1.6;
	return vec2( cos( a ), sin( a ) );
}

vec3 hsv( float h, float s, float v )
{
	vec3 k = clamp( abs( mod( h * 6.0 + vec3( 0, 4, 2 ), 6.0 ) - 3.0 ) - 1.0, 0.0, 1.0 );
	return v * mix( vec3( 1.0 ), k, s );
}

void main()
{
	vec2 p = ( uv - 0.5 ) * vec2( Res.x / Res.y, 1.0 );
	float cells = mix( 12.0, 70.0, Density );
	vec2 gp = p * cells;
	vec2 id = floor( gp );
	vec3 col = vec3( 0.0 );
	for( int j = -2; j <= 2; j++ )
	{
		for( int i = -2; i <= 2; i++ )
		{
			vec2 c = id + vec2( float( i ), float( j ) );
			float h = h21( c );
			vec2 o = c + vec2( h21( c + 7.1 ), h21( c + 3.7 ) );
			float ph = fract( Time * ( 0.1 + Speed * 0.9 ) * 0.25 + h );
			vec2 f = flowDir( o / cells, Time );
			vec2 head = o + f * ph * 0.9;
			vec2 tail = head - f * ( 0.1 + Trail * 1.2 );
			vec2 pa = gp - tail;
			vec2 ba = head - tail;
			float k = clamp( dot( pa, ba ) / max( dot( ba, ba ), 1e-4 ), 0.0, 1.0 );
			float d = length( pa - ba * k );
			float w = 0.10 + 0.12 * k;
			float a = smoothstep( w, 0.0, d ) * sin( ph * 3.14159 ) * ( 0.3 + 0.7 * k );
			float ang = atan( f.y, f.x );
			col += hsv( fract( ang / 6.28318 + Hue ), 0.8, 1.0 ) * a;
		}
	}
	float alpha = clamp( max( col.r, max( col.g, col.b ) ), 0.0, 1.0 );
	fragColor = vec4( col, alpha );
}
)";

class ParticleField : public CFFGLPlugin
{
public:
	ParticleField()
	{
		SetMinInputs( 0 );
		SetMaxInputs( 0 );
		SetParamInfof( P_DENSITY, "Density", FF_TYPE_STANDARD );
		SetParamInfof( P_SPEED, "Speed", FF_TYPE_STANDARD );
		SetParamInfof( P_SCALE, "Noise Scale", FF_TYPE_STANDARD );
		SetParamInfof( P_TRAIL, "Trail", FF_TYPE_STANDARD );
		SetParamInfof( P_HUE, "Hue Shift", FF_TYPE_STANDARD );
		v[P_DENSITY] = 0.5f;
		v[P_SPEED]   = 0.5f;
		v[P_SCALE]   = 0.3f;
		v[P_TRAIL]   = 0.5f;
		v[P_HUE]     = 0.0f;
		start = std::chrono::steady_clock::now();
	}

	FFResult InitGL( const FFGLViewportStruct* vp ) override
	{
		if( !shader.Compile( vertexShaderCode, fragmentShaderCode ) )
		{
			DeInitGL();
			return FF_FAIL;
		}
		if( !quad.Initialise() )
		{
			DeInitGL();
			return FF_FAIL;
		}
		return CFFGLPlugin::InitGL( vp );
	}

	FFResult ProcessOpenGL( ProcessOpenGLStruct* pGL ) override
	{
		float t = std::chrono::duration<float>( std::chrono::steady_clock::now() - start ).count();
		ScopedShaderBinding binding( shader.GetGLID() );
		glUniform2f( shader.FindUniform( "MaxUV" ), 1.0f, 1.0f );
		glUniform1f( shader.FindUniform( "Time" ), t );
		glUniform2f( shader.FindUniform( "Res" ), 1920.0f, 1080.0f );
		glUniform1f( shader.FindUniform( "Density" ), v[P_DENSITY] );
		glUniform1f( shader.FindUniform( "Speed" ), v[P_SPEED] );
		glUniform1f( shader.FindUniform( "Scale" ), v[P_SCALE] );
		glUniform1f( shader.FindUniform( "Trail" ), v[P_TRAIL] );
		glUniform1f( shader.FindUniform( "Hue" ), v[P_HUE] );
		quad.Draw();
		return FF_SUCCESS;
	}

	FFResult DeInitGL() override
	{
		shader.FreeGLResources();
		quad.Release();
		return FF_SUCCESS;
	}

	FFResult SetFloatParameter( unsigned int index, float value ) override
	{
		if( index >= P_COUNT )
			return FF_FAIL;
		v[index] = value;
		return FF_SUCCESS;
	}

	float GetFloatParameter( unsigned int index ) override
	{
		return index < P_COUNT ? v[index] : 0.0f;
	}

private:
	FFGLShader shader;
	FFGLScreenQuad quad;
	float v[P_COUNT];
	std::chrono::steady_clock::time_point start;
};

static CFFGLPluginInfo PluginInfo(
	PluginFactory< ParticleField >,
	"PFLD",
	"Particle Field",
	2, 1,
	1, 0,
	FF_SOURCE,
	"GPU particle flow field",
	"Custom"
);
