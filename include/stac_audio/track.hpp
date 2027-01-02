#pragma once

#include "dsp_declarations.hpp"

namespace stac {
template<typename _T>
struct Track {
	using data_type = _T;

	Track() = default;

	template<typename ... _Args>
	explicit Track(_Args&& ... args ) :
		data(std::forward<_Args>(args)...)
	{}

	data_type data;
	bool is_enabled = false;
	dsp::amplitude_t left_channel_amplitude = 0.0;
	dsp::amplitude_t right_channel_amplitude = 0.0;
};
}
