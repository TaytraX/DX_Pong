struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
};

float4 PSMain(in VS_OUTPUT IN) : SV_TARGET
{
    return IN.color;
};