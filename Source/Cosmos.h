#pragma once
// OMEGA · Cosmos — photographic sky objects rendered once into images (no per-frame cost):
// a spiral galaxy with real light accumulation (bulge, arms, dust lanes, star clusters), the Sun
// (limb darkening, granulation, sunspots, faculae, corona streamers, prominences) and the Moon
// (maria, craters with rim light, terminator, earthshine). Drawn by the editor with transforms.
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <vector>

namespace om::cosmos
{
// ── noise ──
inline float hash2 (int x, int y, int seed)
{
    uint32_t h = (uint32_t) x * 374761393u + (uint32_t) y * 668265263u + (uint32_t) seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    return (float) (h & 0xffffff) / (float) 0xffffff;
}
inline float vnoise (float x, float y, int seed)
{
    const int xi = (int) std::floor (x), yi = (int) std::floor (y);
    const float fx = x - (float) xi, fy = y - (float) yi;
    const float ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy);
    const float a = hash2 (xi, yi, seed), b = hash2 (xi + 1, yi, seed), c = hash2 (xi, yi + 1, seed), d = hash2 (xi + 1, yi + 1, seed);
    return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
}
inline float gauss (juce::Random& r) { const float u = juce::jmax (1e-6f, r.nextFloat()), v = r.nextFloat(); return std::sqrt (-2.0f * std::log (u)) * std::cos (6.2831853f * v); }
inline float fbm (float x, float y, int seed, int oct = 5)
{
    float s = 0, a = 0.5f, f = 1;
    for (int i = 0; i < oct; ++i) { s += a * vnoise (x * f, y * f, seed + i * 17); f *= 2.03f; a *= 0.5f; }
    return s;
}

// colour of a black body (approximation, 1000–12000 K), 0..1 floats
struct RGB { float r, g, b; };
inline RGB kelvin (float K)
{
    const float t = K / 100.0f;
    float r, g, b;
    if (t <= 66) { r = 1; g = juce::jlimit (0.0f, 1.0f, (99.4708f * std::log (t) - 161.1196f) / 255.0f); }
    else { r = juce::jlimit (0.0f, 1.0f, 329.699f * std::pow (t - 60, -0.1332f) / 255.0f); g = juce::jlimit (0.0f, 1.0f, 288.122f * std::pow (t - 60, -0.0755f) / 255.0f); }
    if (t >= 66) b = 1; else if (t <= 19) b = 0; else b = juce::jlimit (0.0f, 1.0f, (138.5177f * std::log (t - 10) - 305.0448f) / 255.0f);
    return { r, g, b };
}

// accumulate linear light, then tone-map into a premultiplied ARGB image (alpha = light, so it glows over any dark sky)
struct Film
{
    int w, h; std::vector<float> r, g, b;
    Film (int W, int H) : w (W), h (H), r ((size_t) (W * H)), g ((size_t) (W * H)), b ((size_t) (W * H)) {}
    void splat (float x, float y, float rad, RGB c, float e)
    {
        const int x0 = juce::jmax (0, (int) (x - rad * 2.5f)), x1 = juce::jmin (w - 1, (int) (x + rad * 2.5f));
        const int y0 = juce::jmax (0, (int) (y - rad * 2.5f)), y1 = juce::jmin (h - 1, (int) (y + rad * 2.5f));
        const float k = 1.0f / (2 * rad * rad);
        for (int yy = y0; yy <= y1; ++yy)
            for (int xx = x0; xx <= x1; ++xx)
            {
                const float dx = (float) xx - x, dy = (float) yy - y, f = e * std::exp (-(dx * dx + dy * dy) * k);
                const size_t i = (size_t) (yy * w + xx); r[i] += c.r * f; g[i] += c.g * f; b[i] += c.b * f;
            }
    }
    juce::Image develop (float exposure, float gamma = 0.85f) const
    {
        juce::Image im (juce::Image::ARGB, w, h, true, juce::SoftwareImageType());   // CPU image: written pixel by pixel
        juce::Image::BitmapData bd (im, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const size_t i = (size_t) (y * w + x);
                auto tm = [&] (float v) { return std::pow (1.0f - std::exp (-v * exposure), gamma); };
                const float R = tm (r[i]), G = tm (g[i]), B = tm (b[i]);
                const float A = juce::jmin (1.0f, juce::jmax (R, juce::jmax (G, B)) * 1.15f);
                bd.setPixelColour (x, y, juce::Colour::fromFloatRGBA (A > 0 ? R / A : 0, A > 0 ? G / A : 0, A > 0 ? B / A : 0, A));
            }
        return im;
    }
};

// ── a spiral galaxy, face-on, S×S (the editor tilts and turns it) ──
inline juce::Image galaxy (int S, juce::Colour tint, int arms, float twist, int seed)
{
    Film f (S, S);
    juce::Random rnd (seed);
    const float c = S * 0.5f, R = S * 0.46f;
    const RGB tc { tint.getFloatRed(), tint.getFloatGreen(), tint.getFloatBlue() };
    const RGB warm = kelvin (4200), white = kelvin (6800), blue = kelvin (11000);
    // smooth disc + bulge light
    for (int y = 0; y < S; ++y)
        for (int x = 0; x < S; ++x)
        {
            const float dx = (x - c) / R, dy = (y - c) / R, rr = std::sqrt (dx * dx + dy * dy);
            const float a = std::atan2 (dy, dx);
            const float bulge = 2.4f * std::exp (-std::pow (rr / 0.075f, 0.9f));
            float arm = 0;
            for (int k = 0; k < arms; ++k)
            {
                const float th = a - twist * std::log (rr + 0.04f) + juce::MathConstants<float>::twoPi * (float) k / (float) arms;
                arm = juce::jmax (arm, std::pow (0.5f + 0.5f * std::cos (th), 6.0f));
            }
            const float disc = std::exp (-rr / 0.28f) * (0.18f + 0.9f * arm);
            const float n = fbm (dx * 4 + 7, dy * 4 + 3, seed, 4);
            // dust lanes trail the arms
            float lane = 0;
            for (int k = 0; k < arms; ++k)
            {
                const float th = a - twist * std::log (rr + 0.04f) + juce::MathConstants<float>::twoPi * (float) k / (float) arms - 0.45f;
                lane = juce::jmax (lane, std::pow (0.5f + 0.5f * std::cos (th), 14.0f));
            }
            const float dust = 1.0f - 0.75f * lane * juce::jlimit (0.0f, 1.0f, (rr - 0.08f) * 4) * (0.6f + 0.8f * n);
            const size_t i = (size_t) (y * S + x);
            const float fade = juce::jlimit (0.0f, 1.0f, (1.02f - rr) * 5.0f);
            const float d = disc * dust * (0.75f + 0.5f * n) * fade;
            f.r[i] += (bulge * warm.r + d * (0.55f * white.r + 0.45f * tc.r)) * fade;
            f.g[i] += (bulge * warm.g + d * (0.55f * white.g + 0.45f * tc.g)) * fade;
            f.b[i] += (bulge * warm.b + d * (0.55f * white.b + 0.45f * tc.b)) * fade;
        }
    // stars and young blue clusters along the arms
    for (int s = 0; s < 9000; ++s)
    {
        const int k = rnd.nextInt (arms);
        const float rr = 0.06f + std::pow (rnd.nextFloat(), 1.4f) * 0.95f;
        const float th0 = twist * std::log (rr + 0.04f) - juce::MathConstants<float>::twoPi * (float) k / (float) arms;
        const float sc = (float) (gauss (rnd) * (0.18f + 0.25f * rr));
        const float a = th0 + sc;
        const float x = c + std::cos (a) * rr * R, y = c + std::sin (a) * rr * R;
        const float e = rnd.nextFloat();
        if (rr > 0.98f) continue;
        if (e > 0.992f) f.splat (x, y, 1.2f, blue, 1.4f);                         // bright young star
        else if (e > 0.95f) f.splat (x, y, 0.9f, std::abs (sc) < 0.12f ? tc : white, 0.55f);
        else f.splat (x, y, 0.6f, rr < 0.25f ? warm : white, 0.16f);
    }
    for (int s = 0; s < 36; ++s)                                                  // HII regions: pink knots
    {
        const int k = rnd.nextInt (arms); const float rr = 0.2f + rnd.nextFloat() * 0.7f;
        const float a = twist * std::log (rr + 0.04f) - juce::MathConstants<float>::twoPi * (float) k / (float) arms + (float) gauss (rnd) * 0.08f;
        f.splat (c + std::cos (a) * rr * R, c + std::sin (a) * rr * R, 1.4f + rnd.nextFloat() * 1.4f, { 1.0f, 0.45f, 0.7f }, 0.22f);
    }
    return f.develop (1.7f, 0.85f);
}

// ── the Sun ── disc of diameter D (in an image D×D); warmth 0..1 sets the colour temperature
inline juce::Image sunDisc (int D, float warmth, int seed = 3)
{
    juce::Image im (juce::Image::ARGB, D, D, true, juce::SoftwareImageType());
    juce::Image::BitmapData bd (im, juce::Image::BitmapData::writeOnly);
    const RGB col = kelvin (6200.0f - 3600.0f * warmth);
    const float c = D * 0.5f, R = D * 0.5f - 0.5f;
    struct Spot { float x, y, r; } spots[3] = { { -0.32f, 0.12f, 0.045f }, { -0.22f, 0.18f, 0.025f }, { 0.38f, -0.30f, 0.03f } };
    for (int y = 0; y < D; ++y)
        for (int x = 0; x < D; ++x)
        {
            const float dx = (x + 0.5f - c) / R, dy = (y + 0.5f - c) / R, r2 = dx * dx + dy * dy;
            if (r2 > 1.0f) { const float edge = juce::jlimit (0.0f, 1.0f, 1.0f - (std::sqrt (r2) - 1.0f) * R); if (edge <= 0) continue; }
            const float mu = std::sqrt (juce::jmax (0.0f, 1.0f - r2));
            float I = 1.0f - 0.45f * (1.0f - mu) - 0.12f * (1.0f - mu * mu);              // limb darkening
            const float gran = fbm (dx * 26 + 3, dy * 26 + 9, seed, 3);                    // granulation
            I *= 0.94f + 0.12f * gran;
            const float fac = fbm (dx * 6, dy * 6, seed + 5, 3);                            // faculae near the limb
            if (mu < 0.45f && fac > 0.62f) I *= 1.0f + 0.35f * (fac - 0.62f) * (0.45f - mu) * 8;
            for (auto& s : spots)
            {
                const float d = std::hypot (dx - s.x, dy - s.y) / s.r;
                if (d < 1.0f) I *= d < 0.5f ? 0.28f : 0.28f + 0.6f * (d - 0.5f) * 2.0f;   // umbra + penumbra
            }
            // vivid photographic palette: white-gold centre → amber limb; warmer = deeper orange
            const RGB core = { 1.0f, 0.97f - 0.20f * warmth, 0.82f - 0.55f * warmth };
            const RGB limb = { 1.0f, 0.62f - 0.30f * warmth, 0.16f - 0.12f * warmth };
            const float m = std::pow (mu, 0.55f);
            float rr = juce::jmin (1.0f, I * (limb.r + (core.r - limb.r) * m) * 1.08f);
            float gg = juce::jmin (1.0f, I * (limb.g + (core.g - limb.g) * m) * 1.08f);
            float bb = juce::jmin (1.0f, I * (limb.b + (core.b - limb.b) * m) * 1.08f);
            (void) col;
            float a = 1.0f;
            if (r2 > 1.0f) a = juce::jlimit (0.0f, 1.0f, 1.0f - (std::sqrt (r2) - 1.0f) * R);
            else if (r2 > 0.98f) a = 1.0f;
            bd.setPixelColour (x, y, juce::Colour::fromFloatRGBA (rr, gg, bb, a));
        }
    return im;
}

// corona + streamers + prominences around a disc of radius r inside an S×S image
inline juce::Image corona (int S, float r, float warmth, int seed = 7)
{
    Film f (S, S);
    const float c = S * 0.5f;
    const RGB col = { 1.0f, 0.86f - 0.3f * warmth, 0.62f - 0.45f * warmth }, red { 1.0f, 0.22f, 0.10f };
    for (int y = 0; y < S; ++y)
        for (int x = 0; x < S; ++x)
        {
            const float dx = x + 0.5f - c, dy = y + 0.5f - c, d = std::sqrt (dx * dx + dy * dy) / r;
            if (d < 0.97f) continue;
            const float a = std::atan2 (dy, dx);
            const float str = 0.55f + 0.9f * std::pow (fbm (std::cos (a) * 2.2f + 5, std::sin (a) * 2.2f + 5, seed, 4), 2.0f);   // streamers
            const float fine = 0.85f + 0.3f * vnoise (a * 22.0f, d * 2.0f, seed + 3);
            const float I = std::pow (d, -(4.2f - 1.4f * warmth)) * str * fine * (0.35f + 0.9f * warmth);
            const size_t i = (size_t) (y * S + x);
            f.r[i] += I * col.r; f.g[i] += I * col.g; f.b[i] += I * col.b;
        }
    // prominences: small arcs of hydrogen light on the limb
    juce::Random rnd (seed);
    const int np = 1 + (int) (warmth * 4);
    for (int k = 0; k < np; ++k)
    {
        const float a0 = rnd.nextFloat() * juce::MathConstants<float>::twoPi, span = 0.12f + 0.15f * rnd.nextFloat(), hgt = 0.08f + 0.14f * rnd.nextFloat() * (0.5f + warmth);
        for (int t = 0; t <= 60; ++t)
        {
            const float u = (float) t / 60.0f, a = a0 + span * (u - 0.5f), h = 1.0f + hgt * std::sin (u * juce::MathConstants<float>::pi);
            f.splat (c + std::cos (a) * r * h, c + std::sin (a) * r * h, 0.7f + 0.4f * rnd.nextFloat(), red, 0.12f * (0.3f + warmth));
        }
    }
    return f.develop (1.6f, 0.9f);
}

// ── the Moon ── D×D, lit from 'lightAngle' (radians, screen space), with earthshine on the night side
inline juce::Image moon (int D, float lightAngle = -0.6f, int seed = 11)
{
    juce::Image im (juce::Image::ARGB, D, D, true, juce::SoftwareImageType());
    juce::Image::BitmapData bd (im, juce::Image::BitmapData::writeOnly);
    const float c = D * 0.5f, R = D * 0.5f - 0.5f;
    const float lx = std::cos (lightAngle) * 0.92f, ly = std::sin (lightAngle) * 0.92f, lz = 0.39f;
    juce::Random rnd (seed);
    struct Crater { float x, y, r; }; std::vector<Crater> cr;
    for (int i = 0; i < 70; ++i) { const float rr = 0.02f + 0.11f * std::pow (rnd.nextFloat(), 3.0f); cr.push_back ({ rnd.nextFloat() * 2 - 1, rnd.nextFloat() * 2 - 1, rr }); }
    for (int y = 0; y < D; ++y)
        for (int x = 0; x < D; ++x)
        {
            const float dx = (x + 0.5f - c) / R, dy = (y + 0.5f - c) / R, r2 = dx * dx + dy * dy;
            if (r2 > 1.0f + 2.0f / R) continue;
            const float nz = std::sqrt (juce::jmax (0.0f, 1.0f - r2));
            // albedo: highlands bright, maria dark and smooth
            const float m = fbm (dx * 2.2f + 1, dy * 2.2f + 4, seed, 5);
            float alb = 0.78f + 0.12f * fbm (dx * 18, dy * 18, seed + 2, 3);
            { const float u = juce::jlimit (0.0f, 1.0f, (m - 0.46f) / 0.12f); const float sm = u * u * (3 - 2 * u); alb *= 1.0f - 0.36f * sm; }
            // craters: bowl shading (normal tilts) + bright rim
            float nx = dx, ny = dy, nzz = nz;
            for (auto& k : cr)
            {
                const float ex = dx - k.x, ey = dy - k.y, d = std::sqrt (ex * ex + ey * ey) / k.r;
                if (d < 1.15f)
                {
                    const float s = d < 1.0f ? -0.35f * (1.0f - d * d) : 0.22f * (1.15f - d) / 0.15f;   // inside bowl / rim
                    nx += s * ex / (k.r * (d + 0.01f)); ny += s * ey / (k.r * (d + 0.01f));
                    if (d > 0.85f && d < 1.08f) alb *= 1.12f;
                }
            }
            const float nl = 1.0f / std::sqrt (nx * nx + ny * ny + nzz * nzz);
            const float lam = juce::jmax (0.0f, (nx * lx + ny * ly + nzz * lz) * nl);
            const float lit = std::pow (lam, 0.8f);
            const float earth = 0.06f;                                                     // earthshine
            const float I = alb * (earth + 0.98f * lit);
            const RGB tint { 0.93f, 0.95f, 1.0f };
            const float a = r2 > 1.0f ? juce::jlimit (0.0f, 1.0f, 1.0f - (std::sqrt (r2) - 1.0f) * R) : 1.0f;
            bd.setPixelColour (x, y, juce::Colour::fromFloatRGBA (juce::jmin (1.0f, I * tint.r), juce::jmin (1.0f, I * tint.g), juce::jmin (1.0f, I * tint.b), a));
        }
    return im;
}
} // namespace om::cosmos
