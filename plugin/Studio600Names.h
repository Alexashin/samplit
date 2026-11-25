#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <utility>

namespace samplit
{
    // Фиксированные слоты микрофонов Studio600: индекс микрофона в ките, микшере и параметрах хоста не зависит от состава
    // установки. Порядок менять нельзя (идентификаторы параметров и автоматизация в проектах привязаны к id, но индексы
    // микшера и движка к слотам). Незнакомые id (будущие паки) занимают слоты после этих
    struct Studio600MicSlot
    {
        std::string_view id;
        int defaultOut;     // выход по умолчанию в режиме «Мульти-аут» (1..10, как в манифестах)
    };

    inline constexpr int kStudio600MicCount = 16;
    inline constexpr Studio600MicSlot kStudio600Mics[kStudio600MicCount] = {
        { "kick_in", 1 }, { "kick_out", 2 }, { "sn_top", 4 }, { "sn_bot", 5 }, { "hat", 6 }, { "ride", 7 },
        { "tom_a1", 8 }, { "tom_a2", 9 }, { "tom_a3", 10 }, { "tom_a4", 11 },
        { "oh_1", 13 }, { "oh_2", 13 }, { "room_mid", 12 }, { "room_1", 14 }, { "room_2", 14 },
        { "sub_kick", 3 }
    };

    // Роль микрофона для посылов барабана (0.3.3). owner: слот места (Setup.h) барабана, чей это ближний микрофон, -1 у общих
    enum class MicClass { Close, Over, Room, RoomMid };
    struct Studio600MicRole
    {
        MicClass cls;
        int owner;
    };

    // По слоту микрофона 0..kStudio600MicCount-1, порядок как в kStudio600Mics. Слоты мест: kick 0, snare 1, hat 6, ride 7,
    // Флор том 16 = 8, Том 14 = 9, Альт 12 = 10, Альт 10 = 11 (tom_a1 это Альт 10 и т. д.)
    inline constexpr Studio600MicRole kStudio600MicRoles[kStudio600MicCount] = {
        { MicClass::Close, 0 }, { MicClass::Close, 0 },                     // kick_in, kick_out
        { MicClass::Close, 1 }, { MicClass::Close, 1 },                     // sn_top, sn_bot
        { MicClass::Close, 6 }, { MicClass::Close, 7 },                     // hat, ride
        { MicClass::Close, 11 }, { MicClass::Close, 10 },                   // tom_a1 (Альт 10), tom_a2 (Альт 12)
        { MicClass::Close, 9 }, { MicClass::Close, 8 },                     // tom_a3 (Том 14), tom_a4 (Флор том 16)
        { MicClass::Over, -1 }, { MicClass::Over, -1 },                     // oh_1, oh_2
        { MicClass::RoomMid, -1 },                                          // room_mid
        { MicClass::Room, -1 }, { MicClass::Room, -1 },                     // room_1, room_2
        { MicClass::Close, 0 }                                              // sub_kick
    };

    // Слот микрофона по id, -1: id не из Studio600
    inline int studio600MicSlot (std::string_view id) noexcept
    {
        for (int i = 0; i < kStudio600MicCount; ++i)
            if (kStudio600Mics[i].id == id)
                return i;
        return -1;
    }

    // Публичные подписи Studio600. Внутренние id и номера шин остаются прежними.
    inline const char* studio600MicName (std::string_view id) noexcept
    {
        using Pair = std::pair<std::string_view, const char*>;
        static constexpr Pair names[] = {
            { "kick_in", "Kick In" }, { "kick_out", "Kick Out" },
            { "sn_top", "Snare Top" }, { "sn_bot", "Snare Bottom" },
            { "oh_1", "Over Hat" }, { "oh_2", "Over Ride" },
            { "room_1", "Room Hat" }, { "room_2", "Room Ride" },
            { "room_mid", "Room Mid" }, { "hat", "Hi-Hat" }, { "ride", "Ride" }, { "sub_kick", "Sub Kick" },
            { "tom_a1", "Альт 10" }, { "tom_a2", "Альт 12" },
            { "tom_a3", "Том 14" }, { "tom_a4", "Флор том 16" }
        };
        for (const auto& [key, name] : names)
            if (key == id)
                return name;
        return nullptr;
    }

    inline const char* studio600PieceName (std::string_view id) noexcept
    {
        using Pair = std::pair<std::string_view, const char*>;
        static constexpr Pair names[] = {
            { "tom_10", "Альт 10" }, { "tom_14", "Альт 12" },
            { "tom_16m", "Том 14" }, { "tom_16l", "Флор том 16" }
        };
        for (const auto& [key, name] : names)
            if (key == id)
                return name;
        return nullptr;
    }

    inline const char* studio600OutputName (int output) noexcept
    {
        static constexpr const char* names[] = {
            "Kick In", "Kick Out", "Sub Kick", "Snare Top", "Snare Bottom", "Hi-Hat", "Ride",
            "Альт 10", "Альт 12", "Том 14", "Флор том 16", "Room Mid", "Over", "Room"
        };
        return output >= 1 && output <= 14 ? names[output - 1] : nullptr;
    }

    // Стартовая панорама микрофона на стерео-шине (Over, Room, Toms): значения проверены в Cubase 13.11.2026 (Over Hat R80, Over Ride L80, Room Hat R100, Room Ride L100,
    // альты R25/L4, том 14 L24, флор L50). Остальные по центру
    inline float studio600MicPan (std::string_view id) noexcept
    {
        using Pair = std::pair<std::string_view, float>;
        static constexpr Pair pans[] = {
            { "oh_1", 0.80f }, { "oh_2", -0.80f }, { "room_1", 1.0f }, { "room_2", -1.0f },
            { "tom_a1", 0.25f }, { "tom_a2", -0.04f }, { "tom_a3", -0.24f }, { "tom_a4", -0.50f }
        };
        for (const auto& [key, pan] : pans)
            if (key == id)
                return pan;
        return 0.0f;
    }

    // Текст панорамы: C, L25, R80 (доли -1..1; минус влево)
    inline std::string studio600PanText (double v)
    {
        const int amount = (int) std::lround (std::abs (v) * 100.0);
        return amount == 0 ? std::string ("C") : (v < 0.0 ? "L" : "R") + std::to_string (amount);
    }

    // Разбор набранного руками: C/пусто/0, L50, l50, 50L, R25, 25, +25, -50, Л50, П25. Число в процентах, результат обрезается в -1..1.
    // Нераспознанный текст даёт 0 (центр)
    inline double studio600ParsePan (std::string text)
    {
        double sign = 0.0;      // 0: знак не задан буквой
        std::string num;
        for (size_t i = 0; i < text.size(); ++i)
        {
            const unsigned char c = (unsigned char) text[i];
            if (c == 'L' || c == 'l')
                sign = -1.0;
            else if (c == 'R' || c == 'r')
                sign = 1.0;
            else if (c == 0xD0 && i + 1 < text.size())
            {
                const unsigned char d = (unsigned char) text[i + 1];
                if (d == 0x9B || d == 0xBB)        // Л, л
                    sign = -1.0;
                else if (d == 0x9F || d == 0xBF)   // П, п
                    sign = 1.0;
                ++i;
            }
            else if ((c >= '0' && c <= '9') || c == '.' || c == ',' || ((c == '-' || c == '+') && num.empty()))
                num += c == ',' ? '.' : (char) c;
        }
        double value = 0.0;
        try { value = num.empty() ? 0.0 : std::stod (num); } catch (...) { value = 0.0; }
        if (sign != 0.0)
            value = sign * std::abs (value);
        return std::clamp (value / 100.0, -1.0, 1.0);
    }
}
