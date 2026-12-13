#pragma once

#include <vector>
#include <array>
#include <type_traits>

#include "dsp_declarations.hpp"

namespace dsp {
enum class CapacityType : bool {
	dynamic = false,
	fixed   = true
};

template<typename _sample_t, size_t _capacity = static_cast<size_t>(CapacityType::dynamic)>
struct Signal {
	using sample_type = _sample_t;
	static constexpr CapacityType capacity_type = (_capacity == 0) ? CapacityType::dynamic : CapacityType::fixed;
	using container_type = std::conditional_t<capacity_type == CapacityType::fixed, std::array<sample_type, _capacity>, std::vector<sample_type>>;

	sample_rate_t sample_rate = DEFAULT_SAMPLE_RATE;
	container_type samples = {};
};
} // namespace dsp
