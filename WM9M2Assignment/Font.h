// ============================================================================
// Font.h - tiny 5x7 pixel font drawn with HUD rectangles
// No textures or font files: each character is stored as a 5x7 grid of cells
// ('#' = filled), like old arcade and console fonts. Each horizontal run of
// filled cells in a row becomes ONE rectangle, which keeps the rectangle count low.
// All text ends up in the HUD's single instanced draw call.
// ============================================================================
#pragma once
#include "HUD.h"
#include <string>
#include <cctype>

// Returns the 35-character grid for a character (7 rows of 5, read left to right,
// top to bottom), or NULL for space / unsupported characters (drawn as a gap)
inline const char* fontGlyph(char c)
{
    switch (c)
    {
    case 'A': return ".###.#...##...#######...##...##...#";
    case 'B': return "####.#...##...#####.#...##...#####.";
    case 'C': return ".###.#...##....#....#....#...#.###.";
    case 'D': return "####.#...##...##...##...##...#####.";
    case 'E': return "######....#....####.#....#....#####";
    case 'F': return "######....#....####.#....#....#....";
    case 'G': return ".###.#...##....#.####...##...#.###.";
    case 'H': return "#...##...##...#######...##...##...#";
    case 'I': return ".###...#....#....#....#....#...###.";
    case 'J': return "..###...#....#....#....#.#..#..##..";
    case 'K': return "#...##..#.#.#..##...#.#..#..#.#...#";
    case 'L': return "#....#....#....#....#....#....#####";
    case 'M': return "#...###.###.#.##.#.##...##...##...#";
    case 'N': return "#...##...###..##.#.##..###...##...#";
    case 'O': return ".###.#...##...##...##...##...#.###.";
    case 'P': return "####.#...##...#####.#....#....#....";
    case 'Q': return ".###.#...##...##...##.#.##..#..##.#";
    case 'R': return "####.#...##...#####.#.#..#..#.#...#";
    case 'S': return ".#####....#.....###.....#....#####.";
    case 'T': return "#####..#....#....#....#....#....#..";
    case 'U': return "#...##...##...##...##...##...#.###.";
    case 'V': return "#...##...##...##...##...#.#.#...#..";
    case 'W': return "#...##...##...##.#.##.#.##.#.#.#.#.";
    case 'X': return "#...##...#.#.#...#...#.#.#...##...#";
    case 'Y': return "#...##...#.#.#...#....#....#....#..";
    case 'Z': return "#####....#...#...#...#...#....#####";
    case '0': return ".###.#...##..###.#.###..##...#.###.";
    case '1': return "..#...##....#....#....#....#...###.";
    case '2': return ".###.#...#....#...#...#...#...#####";
    case '3': return "####.....#....#.###.....#....#####.";
    case '4': return "...#...##..#.#.#..#.#####...#....#.";
    case '5': return "######....####.....#....##...#.###.";
    case '6': return ".###.#....#....####.#...##...#.###.";
    case '7': return "#####....#...#...#...#....#....#...";
    case '8': return ".###.#...##...#.###.#...##...#.###.";
    case '9': return ".###.#...##...#.####....#....#.###.";
    case ':': return ".......#....#.........#....#.......";
    case '-': return "...............#####...............";
    case '!': return "..#....#....#....#....#.........#..";
    case '.': return "..........................##...##..";
    case '/': return "....#....#...#...#...#...#....#....";
    default:  return NULL;   // space and unknown characters draw nothing
    }
}

// Width of a string in pixels: each letter is 5 cells plus a 1-cell gap,
// minus the gap after the last letter
inline float textWidth(const std::string& text, float cell)
{
    if (text.empty()) return 0.0f;
    return text.size() * 6.0f * cell - cell;
}

// Draw text with its top-left corner at (x, y).
// cell = the on-screen size of one font pixel, so cell 4 makes letters 20 x 28 pixels.
inline void drawText(HUD& hud, const std::string& text, float x, float y, float cell,
    float r, float g, float b, float a, bool shadow = true)
{
    for (int pass = shadow ? 0 : 1; pass < 2; pass++)
    {
        // Pass 0 draws a dark drop shadow, slightly offset, so text stays readable on the bright sky.
        // Pass 1 draws the text itself on top.
        float ox = (pass == 0) ? cell * 0.6f : 0.0f;
        float cr = (pass == 0) ? 0.0f : r;
        float cg = (pass == 0) ? 0.0f : g;
        float cb = (pass == 0) ? 0.0f : b;
        float ca = (pass == 0) ? a * 0.6f : a;

        float penX = x;   // left edge of the current letter
        for (int i = 0; i < (int)text.size(); i++)
        {
            const char* glyph = fontGlyph((char)toupper((unsigned char)text[i]));   // lowercase draws as capitals
            if (glyph)
            {
                for (int row = 0; row < 7; row++)
                {
                    int col = 0;
                    while (col < 5)
                    {
                        if (glyph[row * 5 + col] != '#') { col++; continue; }
                        // Found a filled cell: extend to the end of this run of filled cells
                        int start = col;
                        while (col < 5 && glyph[row * 5 + col] == '#') col++;
                        // One rectangle for the whole run
                        hud.rect(penX + start * cell + ox, y + row * cell + ox,
                            (col - start) * cell, cell, cr, cg, cb, ca);
                    }
                }
            }
            penX += 6.0f * cell;   // move to the next letter (5 cells + 1 gap)
        }
    }
}

// Draw text horizontally centred on centreX
inline void drawTextCentred(HUD& hud, const std::string& text, float centreX, float y, float cell,
    float r, float g, float b, float a, bool shadow = true)
{
    drawText(hud, text, centreX - textWidth(text, cell) * 0.5f, y, cell, r, g, b, a, shadow);
}