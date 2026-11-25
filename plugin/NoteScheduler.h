#pragma once

// «Кривость игры» (хуманизация, 0.3.3): MIDI-ноты хоста чуть запаздывают и меняют velocity. Очередь отложенных событий фиксированного
// размера, без аллокаций и блокировок: можно вызывать из audio thread. Класс не знает про JUCE и звук, только про время.
// Время абсолютное, в сэмплах от старта обработки (processor ведёт счётчик). Только запаздывание: задержка добавляется к ноте,
// никакой латентности плагин не объявляет.

#include <array>
#include <cstdint>

namespace samplit
{
    class NoteScheduler
    {
    public:
        enum class Kind : uint8_t { NoteOn, NoteOff, AllOff };

        struct Event
        {
            int64_t due = 0;            // абсолютный сэмпл начала
            uint32_t seq = 0;           // порядок создания: при равном due раньше созданное (Note On перед своим Note Off)
            int64_t seedPos = 0;        // позиция в песне для повторяемого выбора (исходная, без задержки)
            int note = 0, velocity = 0, channel = 1;
            Kind kind = Kind::NoteOn;
            bool seedValid = false;
        };

        static constexpr int kCapacity = 512;
        static constexpr float kMaxDelayMs = 10.0f;     // при кривости 100 %
        static constexpr int kMaxVelocityShift = 8;     // при кривости 100 %

        void setSampleRate (double sr) noexcept { sampleRate = sr > 0.0 ? sr : 44100.0; }
        void setSeed (uint32_t s) noexcept { rng = s != 0 ? s : 0x2545f491u; }

        // Всё забыть: ожидающие события и запомненное время нот
        void reset() noexcept;

        // Задержка Note On: возвращает абсолютный сэмпл, когда нота должна начаться (>= at), и запоминает его.
        // amount 0..1; при 0 возвращает at без случайности
        int64_t scheduleOn (int channel, int note, int64_t at, float amount) noexcept;

        // Note Off не раньше своего Note On (если тот отложен): max(at, время последнего Note On этой ноты)
        int64_t scheduleOff (int channel, int note, int64_t at) noexcept;

        // Сдвиг velocity: целое в -kMaxVelocityShift*amount .. +kMaxVelocityShift*amount (округление), 0 при amount 0
        int velocityShift (float amount) noexcept;

        uint32_t nextSeq() noexcept { return ++seqCounter; }

        // Отложить событие. false: очередь полна (вызывающий играет событие сразу)
        bool push (const Event& e) noexcept;

        // Вынимает события с due < limit (абсолютный сэмпл конца блока) в out (до cap штук). Возвращает их число
        int collect (int64_t limit, Event* out, int cap) noexcept;

        // CC120 / CC123: ожидающие ноты отменяются
        void clearPending() noexcept { count = 0; }

        int pendingCount() const noexcept { return count; }

    private:
        uint32_t nextRandom() noexcept;

        double sampleRate = 44100.0;
        uint32_t rng = 0x2545f491u;
        uint32_t seqCounter = 0;
        std::array<Event, kCapacity> pending {};
        int count = 0;
        std::array<std::array<int64_t, 128>, 16> lastOnDue {};     // [канал-1][нота]
        bool lastOnInit = false;
    };
}
