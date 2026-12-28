#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace bfk
{
inline float flushDenormal (float x) noexcept
{
    return std::abs (x) < 1.0e-15f ? 0.0f : x;
}

inline float dbToGain (float db) noexcept
{
    return std::pow (10.0f, db * 0.05f);
}

inline float gainToDb (float g) noexcept
{
    return 20.0f * std::log10 (std::max (g, 1.0e-12f));
}

inline float fastTanh (float x) noexcept
{
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float midiToHz (float semisFromA4) noexcept
{
    return 440.0f * std::pow (2.0f, semisFromA4 / 12.0f);
}

struct OnePole
{
    float z = 0.0f;
    float a = 0.0f;

    void setCutoff (float hz, float sampleRate) noexcept
    {
        const float x = std::exp (-2.0f * 3.14159265358979323846f * std::max (hz, 1.0f) / sampleRate);
        a = x;
    }

    float lp (float x) noexcept
    {
        z = flushDenormal (x + a * (z - x));
        return z;
    }

    float hp (float x) noexcept
    {
        return x - lp (x);
    }

    void reset() noexcept { z = 0.0f; }
};

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;

    void reset() noexcept { z1 = z2 = 0.0f; }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = flushDenormal (b1 * x - a1 * y + z2);
        z2 = flushDenormal (b2 * x - a2 * y);
        return y;
    }

    void setPeaking (float freq, float q, float gainDb, float sr) noexcept
    {
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = 2.0f * 3.14159265358979323846f * freq / sr;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float a0 = 1.0f + alpha / A;
        b0 = (1.0f + alpha * A) / a0;
        b1 = (-2.0f * cosw) / a0;
        b2 = (1.0f - alpha * A) / a0;
        a1 = (-2.0f * cosw) / a0;
        a2 = (1.0f - alpha / A) / a0;
    }

    void setLowpass (float freq, float q, float sr) noexcept
    {
        const float w0 = 2.0f * 3.14159265358979323846f * std::clamp (freq, 20.0f, sr * 0.45f) / sr;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float a0 = 1.0f + alpha;
        b0 = ((1.0f - cosw) * 0.5f) / a0;
        b1 = (1.0f - cosw) / a0;
        b2 = b0;
        a1 = (-2.0f * cosw) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setBandpass (float freq, float q, float sr) noexcept
    {
        const float w0 = 2.0f * 3.14159265358979323846f * std::clamp (freq, 20.0f, sr * 0.45f) / sr;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float a0 = 1.0f + alpha;
        b0 = alpha / a0;
        b1 = 0.0f;
        b2 = -alpha / a0;
        a1 = (-2.0f * cosw) / a0;
        a2 = (1.0f - alpha) / a0;
    }
};

struct DelayLine
{
    std::vector<float> buf;
    int mask = 0;
    int writePos = 0;

    void prepare (int minSize)
    {
        int size = 1;
        while (size < std::max (minSize, 4))
            size <<= 1;
        buf.assign (static_cast<size_t> (size), 0.0f);
        mask = size - 1;
        writePos = 0;
    }

    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        writePos = 0;
    }

    void write (float x) noexcept
    {
        buf[static_cast<size_t> (writePos)] = x;
        writePos = (writePos + 1) & mask;
    }

    float read (float delaySamples) const noexcept
    {
        const float maxDelay = static_cast<float> (mask - 2);
        const float d = std::clamp (delaySamples, 1.0f, maxDelay);
        float readPos = static_cast<float> (writePos) - d;
        while (readPos < 0.0f)
            readPos += static_cast<float> (mask + 1);
        const int i0 = static_cast<int> (readPos) & mask;
        const int i1 = (i0 + 1) & mask;
        const float frac = readPos - std::floor (readPos);
        return buf[static_cast<size_t> (i0)] + frac * (buf[static_cast<size_t> (i1)] - buf[static_cast<size_t> (i0)]);
    }
};

struct LadderFilter
{
    float z[4] {};
    float cutoff = 1000.0f;
    float resonance = 0.2f;
    float sampleRate = 44100.0f;

    void setSampleRate (float sr) noexcept { sampleRate = sr; }
    void reset() noexcept { z[0] = z[1] = z[2] = z[3] = 0.0f; }

    void set (float hz, float reso) noexcept
    {
        cutoff = std::clamp (hz, 20.0f, sampleRate * 0.42f);
        resonance = std::clamp (reso, 0.0f, 0.88f);
    }

    float processLP (float x) noexcept
    {
        const float f = std::min (1.15f, 2.0f * std::sin (3.14159265358979323846f * cutoff / sampleRate));
        const float k = 3.6f * resonance;
        x = fastTanh (x - k * z[3]);
        z[0] = flushDenormal (z[0] + f * (x - fastTanh (z[0])));
        z[1] = flushDenormal (z[1] + f * (fastTanh (z[0]) - fastTanh (z[1])));
        z[2] = flushDenormal (z[2] + f * (fastTanh (z[1]) - fastTanh (z[2])));
        z[3] = flushDenormal (z[3] + f * (fastTanh (z[2]) - fastTanh (z[3])));
        return z[3];
    }

    float processHP (float x) noexcept
    {
        return x - processLP (x);
    }
};

struct Svf
{
    float ic1 = 0, ic2 = 0;
    float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0;

    void reset() noexcept { ic1 = ic2 = 0.0f; }

    void set (float hz, float q, float sr) noexcept
    {
        const float f = std::clamp (hz, 20.0f, sr * 0.45f);
        g = std::tan (3.14159265358979323846f * f / sr);
        k = 1.0f / std::max (q, 0.05f);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void process (float x, float& lp, float& bp, float& hp) noexcept
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = flushDenormal (2.0f * v1 - ic1);
        ic2 = flushDenormal (2.0f * v2 - ic2);
        lp = v2;
        bp = v1;
        hp = x - k * v1 - v2;
    }
};

struct Hilbert
{
    // Olli Niemitalo / polyphase IIR allpass Hilbert pair
    static constexpr float kA[4] { 0.6923877778065f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f };
    static constexpr float kB[4] { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f };
    float xa[4] {}, ya[4] {};
    float xb[4] {}, yb[4] {};
    float xDelay = 0.0f;

    void reset() noexcept
    {
        for (int i = 0; i < 4; ++i)
            xa[i] = ya[i] = xb[i] = yb[i] = 0.0f;
        xDelay = 0.0f;
    }

    void process (float x, float& iOut, float& qOut) noexcept
    {
        float inA = x;
        for (int i = 0; i < 4; ++i)
        {
            const float y = kA[i] * (inA - ya[i]) + xa[i];
            xa[i] = inA;
            ya[i] = flushDenormal (y);
            inA = y;
        }

        float inB = x;
        for (int i = 0; i < 4; ++i)
        {
            const float y = kB[i] * (inB - yb[i]) + xb[i];
            xb[i] = inB;
            yb[i] = flushDenormal (y);
            inB = y;
        }

        iOut = xDelay;
        qOut = inB;
        xDelay = inA;
    }
};

struct Noise
{
    uint32_t state = 0xA341316Cu;

    float next() noexcept
    {
        state = state * 1664525u + 1013904223u;
        return (static_cast<int> (state >> 8) / 8388608.0f) - 1.0f;
    }
};
} // namespace bfk
