// Copyright (C) 2026 Tamás Péter
// This file is part of SynapseEngine.
//
// SynapseEngine is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// SynapseEngine is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with SynapseEngine. If not, see <https://www.gnu.org/licenses/>.

#include "UiFormat.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <numeric>

namespace Syn::UI
{
    std::string FormatBytes(uint64_t bytes) {
        constexpr double kilobyte = 1024.0;
        constexpr double megabyte = 1024.0 * 1024.0;
        constexpr double gigabyte = 1024.0 * 1024.0 * 1024.0;

        if (bytes >= static_cast<uint64_t>(gigabyte)) return std::format("{:.2f} GB", static_cast<double>(bytes) / gigabyte);
        if (bytes >= static_cast<uint64_t>(megabyte)) return std::format("{:.1f} MB", static_cast<double>(bytes) / megabyte);
        if (bytes >= static_cast<uint64_t>(kilobyte)) return std::format("{:.1f} KB", static_cast<double>(bytes) / kilobyte);
        return std::format("{} B", bytes);
    }

    std::string FormatBytesOrDash(uint64_t bytes) {
        if (bytes == 0) return "-";
        return FormatBytes(bytes);
    }

    std::string FormatExactBytes(uint64_t bytes) {
        return FormatExactCount(bytes) + " B";
    }

    std::string FormatCompactCount(uint64_t value) {
        if (value >= 1'000'000'000ull) return std::format("{:.2f}B", static_cast<double>(value) / 1'000'000'000.0);
        if (value >= 1'000'000ull) return std::format("{:.2f}M", static_cast<double>(value) / 1'000'000.0);
        if (value >= 10'000ull) return std::format("{:.1f}K", static_cast<double>(value) / 1'000.0);
        return std::to_string(value);
    }

    std::string FormatExactCount(uint64_t value) {
        const std::string digits = std::to_string(value);
        std::string out;
        out.reserve(digits.size() + digits.size() / 3);
        const size_t len = digits.size();

        for (size_t i = 0; i < len; ++i) {
            if (i > 0 && ((len - i) % 3 == 0)) out.push_back(',');
            out.push_back(digits[i]);
        }

        return out;
    }

    std::string FormatPercent(uint64_t part, uint64_t whole) {
        if (whole == 0 || part == 0) return "0.0%";
        if (part >= whole) return "100.0%";

        const double pct = (static_cast<double>(part) / static_cast<double>(whole)) * 100.0;
        if (pct >= 99.95) return "99.9%";
        if (pct < 0.05) return "<0.1%";
        return std::format("{:.1f}%", pct);
    }

    std::string FormatPercent(double pct) {
        if (pct <= 0.0) return "0.0%";
        if (pct < 0.05) return "<0.1%";
        return std::format("{:.1f}%", pct);
    }

    std::string FormatMs(double ms, int precision) {
        switch (precision) {
            case 1: return std::format("{:.1f} ms", ms);
            case 2: return std::format("{:.2f} ms", ms);
            default: return std::format("{:.3f} ms", ms);
        }
    }

    std::string FormatDuration(float seconds) {
        if (seconds < 0.0f) seconds = 0.0f;
        if (seconds >= 60.0f) {
            const int mins = static_cast<int>(seconds / 60.0f);
            const float secs = seconds - static_cast<float>(mins) * 60.0f;
            return std::format("{}:{:04.1f}", mins, secs);
        }
        if (seconds < 1.0f) return std::format("{:.0f} ms", seconds * 1000.0f);
        return std::format("{:.2f} s", seconds);
    }

    std::string FormatTimecode(float seconds, bool showMs) {
        if (seconds <= 0.0f) return showMs ? "00:00.000" : "00:00.00";
        if (showMs) {
            const int totalMs = static_cast<int>(std::lround(seconds * 1000.0f));
            const int mins = totalMs / 60000;
            const int secs = (totalMs / 1000) % 60;
            const int ms = totalMs % 1000;
            return std::format("{:02d}:{:02d}.{:03d}", mins, secs, ms);
        }
        const int totalCs = static_cast<int>(std::lround(seconds * 100.0f));
        const int mins = totalCs / 6000;
        const int secs = (totalCs / 100) % 60;
        const int cs = totalCs % 100;
        return std::format("{:02d}:{:02d}.{:02d}", mins, secs, cs);
    }

    std::string FormatSampleRate(uint32_t hz) {
        if (hz == 0u) return "-";
        if (hz >= 1000u) return std::format("{:.1f} kHz", static_cast<double>(hz) / 1000.0);
        return std::format("{} Hz", hz);
    }

    std::string FormatChannels(uint32_t channels, bool verbose) {
        if (channels == 0u) return "-";
        if (verbose) {
            if (channels == 1u) return "Mono (1 ch)";
            if (channels == 2u) return "Stereo (2 ch)";
            if (channels == 6u) return "5.1 Surround (6 ch)";
            if (channels == 8u) return "7.1 Surround (8 ch)";
            return std::format("{} channels", channels);
        }

        if (channels == 1u) return "Mono";
        if (channels == 2u) return "Stereo";
        if (channels == 6u) return "5.1";
        if (channels == 8u) return "7.1";
        return std::format("{} ch", channels);
    }

    float LinearToDb(float amplitude) {
        if (amplitude <= 1e-6f) return -120.0f;
        return 20.0f * std::log10(amplitude);
    }

    std::string FormatDb(float amplitude, bool dbfs) {
        if (amplitude <= 1e-6f) return dbfs ? "-inf dBFS" : "-inf dB";
        const float db = LinearToDb(amplitude);
        return dbfs ? std::format("{:+.1f} dBFS", db) : std::format("{:.1f} dB", db);
    }

    std::string FormatAspectRatio(uint32_t width, uint32_t height) {
        if (width == 0u || height == 0u) return {};
        const uint32_t g = std::gcd(width, height);
        return std::format("{}:{}", width / g, height / g);
    }

    std::string FormatBitrate(int64_t bps) {
        if (bps <= 0) return "-";
        if (bps >= 1'000'000) return std::format("{:.2f} Mbps", static_cast<double>(bps) / 1'000'000.0);
        if (bps >= 1'000) return std::format("{:.0f} kbps", static_cast<double>(bps) / 1'000.0);
        return std::format("{} bps", bps);
    }

    std::string FormatVec3Extent(const glm::vec3& min, const glm::vec3& max) {
        const glm::vec3 ext = glm::max(max - min, glm::vec3(0.0f));
        return std::format("{:.2f} x {:.2f} x {:.2f} m", ext.x, ext.y, ext.z);
    }
}
