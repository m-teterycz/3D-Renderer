#version 330 core

out vec4 FragColor;

uniform vec4 triangle_col;

void main()
{
    FragColor = triangle_col;
}