#pragma once

#include <numbers>
#include <cmath>

#include "dsp_declarations.hpp"

namespace stac {
/*
 * For use later when I add more types of oscillators rather than just sin waves.
 * Note to Grantis: There is an example of how to do sawtooth wave generation
 * within my audio_sandbox directory
 */
enum class OscillatorStrategy : uint8_t {
	SIN = 0,
	SAWTOOTH_ADDITIVE = 1,
	SAWTOOTH_PHASE_ACCUMULATOR = 2,
	SQUARE = 3
};

/*
 * currently I am choosing to just support a sin-wave oscillator
 * but a sawtooth, square, etc. oscillator should be able to follow the same
 * interface
 */
template<typename _sample_t>
struct Oscillator {
	using sample_type = _sample_t;

	Oscillator() = default;

	Oscillator(const dsp::sample_rate_t sample_rate, const dsp::phase_t initial_phase, const dsp::frequency_hz_t fundamental_frequency) :
			sample_rate(sample_rate),
			initial_phase(initial_phase),
			fundamental_frequency(fundamental_frequency),
			fundamental_frequency_radians(2 * std::numbers::pi * this->fundamental_frequency)
	{}

	dsp::sample_rate_t sample_rate = dsp::DEFAULT_SAMPLE_RATE;
	dsp::phase_t initial_phase = 0;
	/*
	 * this is a uint64 so I don't really need to worry about it reaching the maximum
	 * and thus I can safely just increment this without wrapping around at any point
	 * unless the user of this class decides to move the sample_index around manually
	 */
	size_t sample_index = 0;

	sample_type calc_next_sample() {
		const sample_type next_sample = static_cast<sample_type>(std::sin(this->fundamental_frequency_radians * (static_cast<double>(this->sample_index) / this->sample_rate)));

		return next_sample;
	}

	void step() {
		this->sample_index++;
	}

	[[nodiscard]]
	dsp::frequency_hz_t get_fundamental_frequency() const noexcept {
		return this->fundamental_frequency;
	}

	void set_fundamental_frequency(const dsp::frequency_hz_t fundamental_frequency) {
		this->fundamental_frequency = fundamental_frequency;
		this->fundamental_frequency_radians = this->fundamental_frequency * 2 * std::numbers::pi;
	}

private:
	dsp::frequency_hz_t fundamental_frequency = 0.0;
	dsp::radians_t fundamental_frequency_radians = 0;
};
}
