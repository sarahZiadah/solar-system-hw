#version 460 core
out vec4 FragColor;

in vec3 fragPos;
in vec3 fragNormal;
in vec2 texCoord;

uniform sampler2D texture_diffuse1;
uniform vec3 objectColor;
uniform vec3 lightPosSun;
uniform vec3 viewPos;
uniform bool blinn;
uniform bool isSun;
uniform bool isMoon;

void main()
{
    vec3 texColor = texture(texture_diffuse1, texCoord).rgb;

    // Moon grayscale fix
    if(texColor.g == 0.0 && texColor.b == 0.0){
        float g = texColor.r;
        texColor = vec3(g, g, g);
    }

    // SUN emission only
    if(isSun){
        FragColor = vec4(texColor * 1.0, 1.0);
        return;
    }

    // MOON emission only
    if(isMoon){
        FragColor = vec4(texColor * 0.7, 1.0);
        return;
    }

    vec3 normal = normalize(fragNormal);
    vec3 color  = texColor * objectColor;
    vec3 ambient = 0.1 * color;
    vec3 result = ambient;

    // ==========================================
    // SUN LIGHT
    // ==========================================
    {
        vec3 lightDir = normalize(lightPosSun - fragPos);
        float diff = max(dot(normal, lightDir), 0.0);
        vec3 diffuse = diff * color;

        vec3 viewDir = normalize(viewPos - fragPos);
        float spec;

        if(blinn){
            vec3 halfwayDir = normalize(lightDir + viewDir);
            spec = pow(max(dot(normal, halfwayDir), 0.0), 32.0);
        } else {
            vec3 reflectDir = reflect(-lightDir, normal);
            spec = pow(max(dot(viewDir, reflectDir), 0.0), 8.0);
        }

        vec3 specular = vec3(0.5) * spec;

        result += diffuse + specular;
    }

    // ==========================================
    // MOON LIGHT
    // ==========================================

    FragColor = vec4(result, 1.0);
}
