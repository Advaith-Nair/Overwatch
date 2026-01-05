#version 330

// Input from Raylib
in vec2 fragTexCoord;
in vec4 fragColor;

// Output to Screen
out vec4 finalColor;

// Variables we send from C++
uniform float time;
uniform vec2 resolution;

void main()
{
    // 1. Calculate the "Beam" position (0.0 to 1.0)
    // It moves back and forth using sine wave
    float beamPos = 0.5 + 0.5 * sin(time * 3.0);

    // 2. Distance of this pixel from the beam center
    float dist = abs(fragTexCoord.x - beamPos);

    // 3. Create the Glow Effect
    // "smoothstep" makes it soft. 0.0 is center, 0.15 is edge width.
    float glow = 1.0 - smoothstep(0.0, 0.15, dist);

    // 4. Color Logic (Cyan/Electric Blue)
    vec3 beamColor = vec3(0.0, 0.8, 1.0);
    
    // 5. Final Pixel Color
    // We only draw the glow. Transparency (alpha) depends on brightness.
    finalColor = vec4(beamColor, glow * 0.6);
}