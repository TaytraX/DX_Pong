struct VS_INPUT
{
    float4 trnaformation_0 : TRANSFORM_MATRIX0;
    float4 trnaformation_1 : TRANSFORM_MATRIX1;
    float4 trnaformation_2 : TRANSFORM_MATRIX2;
    float4 trnaformation_3 : TRANSFORM_MATRIX3;
    float4 color           : COLOR;
};

struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
};

VS_OUTPUT VSMain(unsigned int vertexID : SV_VertexID, VS_INPUT instance)
{
    VS_OUTPUT output;
    
    static float2 positions[6] = {
        float2( 0.2f,  0.2f),
        float2(-0.2f, -0.2f),
        float2( 0.2f, -0.2f),
        
        float2(-0.2f, -0.2f),
        float2( 0.2f,  0.2f),
        float2(-0.2f,  0.2f)
    };
    
    float4x4 transformation = float4x4(
        instance.trnaformation_0,
        instance.trnaformation_1,
        instance.trnaformation_2,
        instance.trnaformation_3
    );
    // In a real application, you would use the vertexID to fetch vertex data from a buffer
    // For this example, we'll just return a default triangle
    output.position = mul(float4(positions[vertexID], 0.0f, 1.0f), transformation);
    output.color = instance.color;
    return output;
}