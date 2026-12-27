#version 330 core

in vec3 vertexColor;
in vec3 Normal;
in vec3 FragPos;

out vec4 FragColor;

uniform vec3 lightDir;
uniform float ambient;
uniform vec3 cameraPos;

void main()
{
    // Make normal a unit vector, for now assume -0.5,1,1 for the light dir, automatically set 0.25 of total brightness
    // Based off dot product of the surface to the light dir get the diffuse value which is also a scalar. clamp min to 0.0
    // make diffuse have a 75 percent influence of the light and add together with ambient alter the color with the light.

    vec3 normal = normalize(Normal);
    vec3 normalizedLightDir = normalize(lightDir);
    float diffuse = max(dot(normal, normalizedLightDir), 0.0);
    float lighting = ambient + diffuse * 0.75;
    vec3 viewDir = normalize(cameraPos - FragPos);
    float reflection = pow(max(dot(reflect(-normalizedLightDir, normal), viewDir), 0.0), 32.0);
    FragColor = vec4((vertexColor + reflection) * lighting, 1.0);
}