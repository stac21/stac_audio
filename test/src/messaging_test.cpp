#include <iostream>
#include <chrono>
#include <format>
#include <expected>
#include <charconv>
#include <future>
#include <optional>

#include <portaudio.h>
#include <sndfile.h>

#include <GLFW/glfw3.h>
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

#include <stac_audio/dsp_declarations.hpp>
#include <stac_audio/signals.hpp>
#include <stac_audio/audio_thread_data.hpp>
#include <stac_audio/dsp_utils.hpp>
#include <stac_audio/tone.hpp>
#include <stac_audio/oscillators.hpp>
#include <stac_audio/file_utils.hpp>
#include <stac_audio/interpolator.hpp>
#include <stac_audio/message.hpp>
#include <stac_audio/lock_free_queue.hpp>

#define CHECK_PA_ERROR(err)\
	if (err != paNoError) {\
		std::cout << "PaError #: " << err << ", Message: " << Pa_GetErrorText(err) << "\n";\
	}\

void glfw_error_callback(int error, const char* description) {
	std::cerr << "GLFW Error " << error << ": " << description;
}

void frame_buffer_size_callback(GLFWwindow* window, int width, int height) {
	(void)window;
	glViewport(0, 0, width, height);
}

// TODO look into using ImGui for keyboard inputs. Though I don't think
// I want to use ImGui for that since it sort of ties me into using
// ImGui as opposed to other gui libraries
void process_keyboard_input(GLFWwindow* window) {
	// TODO account for the case when these keys are released as well

	if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
		// octave up
	}
	if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
		// octave down
	}
	if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)  {

	}
	if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_7) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_8) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_9) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS) {

	}
	if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS) {

	}
}

int32_t audio_thread(dsp::Signal<dsp::frame_real_t> signal);
int32_t audio_thread_callback(const void* input_buffer, void* output_buffer,
	unsigned long frames_per_buffer, const PaStreamCallbackTimeInfo* time_info,
	PaStreamCallbackFlags status_flags, void* user_data);
// returns the number of messages processed
size_t process_messages(AudioThreadData& atd, const size_t num_messages);
bool process_message(AudioThreadData& atd, const stac::lfmq::Message<>& msg);
bool process_play_message(AudioThreadData& atd, const dsp::time_ms_discrete_t time);
bool process_pause_message(AudioThreadData& atd);
bool process_volume_message(AudioThreadData& atd);
bool process_stop_message(AudioThreadData& atd);
bool process_toggle_oscillator_track(AudioThreadData& atd, dsp::frequency_hz_t tone_frequency);
bool process_toggle_signal_track(AudioThreadData& atd);
bool process_record_debug_samples(AudioThreadData& atd);
void display_options();
stac::lfmq::MessageType process_user_input();
stac::lfmq::SpscQueue<stac::lfmq::Message<>, 10> g_message_queue;

int main() {
	glfwSetErrorCallback(glfw_error_callback);
	if (glfwInit() == 0) {
		std::cout << "Unable to initialize glfw\n";
		return 1;
	}

#if defined(__APPLE__)
	const char* glsl_version = "#version 150";
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#else
	const char* glsl_version = "#version 130";
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#endif

	const float main_scale = ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor());
	GLFWwindow* const glfw_window = glfwCreateWindow(static_cast<int>(1280 * main_scale),
	                                                 static_cast<int>(800 * main_scale),
	                                                 "Stac Audio",
	                                                 nullptr,
	                                                 nullptr);
	if (glfw_window == nullptr) {
		std::cout << "Unable to create window\n";
		glfwTerminate();
		return 1;
	}

	glfwSetFramebufferSizeCallback(glfw_window, frame_buffer_size_callback);
	glfwMakeContextCurrent(glfw_window);
	glfwSwapInterval(1); // enable vsync

	// setup Dear ImGui context
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& imgui_io = ImGui::GetIO();
	imgui_io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

	// setup Dear ImGui style
	ImGui::StyleColorsDark();

	// setup scaling
	{
		ImGuiStyle& imgui_style = ImGui::GetStyle();
		imgui_style.ScaleAllSizes(main_scale);
		imgui_style.FontScaleDpi = main_scale;
	}

	// setup Dear ImGui platform/renderer backends
	ImGui_ImplGlfw_InitForOpenGL(glfw_window, true);
	ImGui_ImplOpenGL3_Init(glsl_version);

	ImGuiWindowFlags main_window_flags = ImGuiWindowFlags_NoResize |
	                                     ImGuiWindowFlags_NoTitleBar |
	                                     ImGuiWindowFlags_NoMove |
	                                     ImGuiWindowFlags_NoCollapse |
	                                     ImGuiWindowFlags_NoDecoration |
	                                     ImGuiWindowFlags_NoBringToFrontOnFocus; // prevent other windows from being rendered behind this window when it is brought to focus
	{
		const std::filesystem::path log_output_file_path = stac::file_utils::get_executable_path().value() / "log_file.log";
		if (!stac::Logger::set_and_open_file_path(log_output_file_path)) {
			std::cout << "Unable to open log file for writing: " << log_output_file_path << "\n";
		}
	}
	static constexpr char FILE_PATH[] = "C:/Users/MyNam/source/repos/audio_lib/test/file.wav";
	// static constexpr char FILE_PATH[] = "/home/grant/projects/git/audio_lib/test/file.wav";
	// std::optional<dsp::Signal<dsp::frame_real_t>> signal;
	// signal = read_snd_file(&FILE_PATH[0]);
	std::expected<dsp::Signal<dsp::frame_real_t>, int> signal = stac::file_utils::read_snd_file(&FILE_PATH[0]);

	if (!signal.has_value()) {
		stac::Logger::log(stac::Logger::Level::warning, "Unable to open file for reading: ", &FILE_PATH[0], ", error", signal.error(), ", error string: ", sf_error_number(signal.error()));
		// std::cout << "Unable to open file for reading: " << &FILE_PATH[0] << ", error: " << signal.error() << ", error string: " << sf_error_number(signal.error()) << "\n";
		return signal.error();
	}

	std::future<int32_t> audio_t = std::async(std::launch::async, audio_thread, signal.value());
	stac::lfmq::MessageType msg_type = stac::lfmq::MessageType::UNKNOWN;

	while (glfwWindowShouldClose(glfw_window) == 0) {
		// display_options();
		// msg_type = process_user_input();

		glfwPollEvents();

		if (glfwGetWindowAttrib(glfw_window, GLFW_ICONIFIED) != 0) {
			// sleep for 10 ms if the window is minimized.
			// This should be reevaluated if this loop does anything besides handling
			// user input and drawing the gui state
			ImGui_ImplGlfw_Sleep(10);

			continue;
		}

		process_keyboard_input(glfw_window);

		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		ImGui::SetNextWindowPos(ImVec2(0, 0));
		ImGui::SetNextWindowSize(imgui_io.DisplaySize);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

		ImGui::PopStyleVar(1);

		// Draw the main window
		ImGui::Begin("Hello World", nullptr, main_window_flags);

		if (ImGui::Button("Play Audio File From Beginning")) {
			std::cout << "Play Audio File From Beginning Clicked\n";
		}

		if (ImGui::BeginMenuBar()) {
			if (ImGui::BeginMenu("File")) {
				if (ImGui::MenuItem("Open Audio File", "Ctrl+O")) {
					std::cout << "Clicked Open\n";
				}

				ImGui::EndMenu();
			}

			ImGui::EndMenuBar();
		}

		ImGui::End();

		ImGui::EndFrame();
		ImGui::Render();

		static constexpr ImVec4 clear_color(0.45f, 0.55f, 0.60f, 1.00f);
		glClearColor(clear_color.x * clear_color.w, clear_color.y * clear_color.w, clear_color.z * clear_color.w, clear_color.w);
		glClear(GL_COLOR_BUFFER_BIT);

		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		glfwSwapBuffers(glfw_window);
	}

	std::cout << "Exited loop\n";

	{
		// tell the audio thread to stop before cleaning up the window
		stac::lfmq::Message msg;
		msg.metadata.type = stac::lfmq::MessageType::STOP;

		g_message_queue.push(msg);

		audio_t.wait();
	}

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glfwDestroyWindow(glfw_window);
	glfwTerminate();

	return 0;
}

int32_t audio_thread(dsp::Signal<dsp::frame_real_t> signal) {
	std::cout << "Starting audio thread\n";
	PaStreamParameters stream_params;
	PaError err;

	err = Pa_Initialize();
	CHECK_PA_ERROR(err);

	stream_params.device = Pa_GetDefaultOutputDevice();
	const PaDeviceInfo* device_info = Pa_GetDeviceInfo(stream_params.device);
	if (device_info == nullptr) {
		std::cout << "Error fetching device_info\n";
		return -1;
	}
	stream_params.suggestedLatency = device_info->defaultLowOutputLatency;
	stream_params.channelCount = dsp::NUM_CHANNELS;
	stream_params.sampleFormat = paFloat32;
	stream_params.hostApiSpecificStreamInfo = nullptr;

	std::cout << "device_name: " << device_info->name << "\n";

	AudioThreadData atd;

	atd.state = AudioThreadState::PAUSED;

	atd.signal_track.data = &signal;

	// ramp-up and ramp-down within one call of the audio thread callback
	{
		static constexpr stac::Tone lowest_possible_tone = {stac::Note::C, stac::Octave::ZERO};
		static constexpr size_t num_samples_in_lowest_possible_tone_cycle = dsp::utils::get_num_samples_in_frequency_cycle(dsp::DEFAULT_SAMPLE_RATE, lowest_possible_tone.frequency());
		static constexpr uint32_t minimum_num_steps_to_gracefully_transition_volume = num_samples_in_lowest_possible_tone_cycle / 2;

		atd.amplitude_interpolator.set_num_steps_to_reach_target(minimum_num_steps_to_gracefully_transition_volume);
	}
	atd.amplitude_interpolator.set_values(atd.amplitude_scalar, atd.amplitude_scalar);

	dsp::Signal<dsp::frame_real_t> debug_signal;
	atd.debug_buffer = &debug_signal;
	atd.debug_buffer->sample_rate = atd.signal_track.data->sample_rate;
	atd.debug_buffer->samples.reserve(dsp::FRAMES_PER_BUFFER * 1000);

	PaStream* stream = nullptr;

	err = Pa_OpenStream(&stream, nullptr, &stream_params, atd.signal_track.data->sample_rate, dsp::FRAMES_PER_BUFFER,
		paClipOff, audio_thread_callback, &atd);
	CHECK_PA_ERROR(err);

	err = Pa_StartStream(stream);
	CHECK_PA_ERROR(err);

	while (Pa_IsStreamActive(stream) != 0) {
		static constexpr std::chrono::milliseconds SLEEP_TIME(500);

		std::this_thread::sleep_for(SLEEP_TIME);
	}

	std::cout << "Past while loop\n";

	err = Pa_StopStream(stream);
	CHECK_PA_ERROR(err);

	std::cout << "Stopped stream\n";

	err = Pa_CloseStream(stream);
	CHECK_PA_ERROR(err);

	std::cout << "Closed stream\n";

	err = Pa_Terminate();
	CHECK_PA_ERROR(err);

	if (!atd.debug_buffer->samples.empty()) {
		std::cout << "Writing debug samples to disk\n";

		const auto now = std::chrono::system_clock::now();
		const auto local_time_seconds = std::chrono::floor<std::chrono::seconds>(std::chrono::current_zone()->to_local(now));

		std::stringstream file_name_str_stream;
		file_name_str_stream << "debug_buffer" << std::format("{:%Y-%m-%d_%H-%M-%S}", local_time_seconds) << ".sig";

		const std::filesystem::path path(stac::file_utils::get_executable_path().value() / file_name_str_stream.str());

		const stac::file_utils::WriteResult write_result = stac::file_utils::write_signal_to_file(*atd.debug_buffer, path.string());

		if (write_result != stac::file_utils::WriteResult::SUCCESS) {
			std::cout << "Failed to write debug buffer to " << path << ", error: " << static_cast<uint32_t>(write_result) << "\n";
		}
	}

	std::cout << "Audio thread finished execution\n";

	return err;
}

int32_t audio_thread_callback(const void* input_buffer, void* output_buffer,
		unsigned long frames_per_buffer, const PaStreamCallbackTimeInfo* time_info,
		PaStreamCallbackFlags status_flags, void* user_data) {
	PaStreamCallbackResult ret = paContinue;

	if (user_data == nullptr) {
		std::cout << "user_data is null\n";
		return paComplete;
	}
	if (output_buffer == nullptr) {
		std::cout << "output_buffer is null\n";
		return paComplete;
	}

	AudioThreadData& atd = *static_cast<AudioThreadData*>(user_data);
	dsp::sample_real_t* const out_buf = static_cast<dsp::sample_real_t*>(output_buffer);
	const size_t out_buf_len = frames_per_buffer * dsp::NUM_CHANNELS;
	// size in bytes of out_buf
	const size_t out_buf_size = sizeof(dsp::sample_real_t) * out_buf_len;
	/*
	 * silence (zero-out) the wave for future processing. This way, every time this callback
	 * is called we don't need to worry about what the previous values of the outputted samples
	 * were as far as out_buf and wave are concerned
	 */
	memset(atd.wave.samples.data(), static_cast<int>(dsp::SAMPLE_SILENCE), sizeof(atd.wave.samples));

	process_messages(atd, 1);

	// to measure the time it takes to complete this function, there could be a message sent
	// to the controller thread to signal when the function begins and when the function ends
	// then the controller thread could record the timstamps of each

	switch (atd.state) {
	case AudioThreadState::PLAYING:
	{
		/*
		 * even if audio playback is muted, we still want to do all of this work within
		 * the PLAYING state since there is logic involved with advancing the sample index of signals,
		 * ensuring oscillators are stepped through, etc. which will not occur if we just memset
		 * outbuf to 0 then break early
		 */

		if (atd.oscillator_track.is_enabled) {
			// oscillate the signal then add the samples to out_buf
			for (dsp::frame_real_t& curr_frame : atd.wave.samples) {
				const dsp::sample_real_t sample = atd.oscillator_track.data.calc_next_sample();

				atd.oscillator_track.data.step();

				curr_frame.left_sample += sample;
				curr_frame.right_sample += sample;
			}
		}

		if (atd.signal_track.is_enabled) {
			// go through the signal then add the samples to out_buf
			for (dsp::frame_real_t& curr_frame : atd.wave.samples) {
				if (atd.sample_index >= atd.signal_track.data->samples.size()) {
					atd.sample_index = 0;
				}

				curr_frame += atd.signal_track.data->samples.at(atd.sample_index);

				// TODO this should probably be stored in the signal_track somewhere rather than
				// in the AudioThreadData
				atd.sample_index++;
			}
		}

		for (size_t i = 0; i < atd.wave.samples.size(); i++) {
			dsp::frame_real_t& curr_frame = atd.wave.samples.at(i);

			curr_frame *= atd.amplitude_interpolator.get_current_val();
			atd.amplitude_interpolator.step();

			// copy wave into output buffer
			//
			// I can almost certainly omit this step by assinging wave the address of out_buf in
			// a view class of sorts (or via std::array's data() function) then manipulating
			// out_buf in-place rather than atd.wave being a separate buffer. So in the future
			// I should make this optimization to skip this step and thus save time in the hot loop
			out_buf[i * dsp::NUM_CHANNELS]     = curr_frame.left_sample;
			out_buf[i * dsp::NUM_CHANNELS + 1] = curr_frame.right_sample;
		}

		break;
	}
	case AudioThreadState::PAUSED:
		memset(out_buf, static_cast<int>(dsp::SAMPLE_SILENCE), out_buf_size);
		break;
	case AudioThreadState::IDLE:
		// ensure final frames before exiting are muted and do not glitch
		memset(out_buf, static_cast<int>(dsp::SAMPLE_SILENCE), out_buf_size);
		ret = paComplete;
		break;
	}

	if (atd.state_transition.has_value() && atd.state_transition->transition_condition(atd)) {
		// TODO add real-time-safe logging for state transitions similar to below
		// std::cout << "Condition reached. Moving from " << static_cast<uint32_t>(atd.state) << " to " << static_cast<uint32_t>(atd.state_transition->next_state) << "\n";
		atd.state = atd.state_transition->next_state;

		// reset the transition state so that we aren't continuously trying to transition to next_state
		atd.state_transition = std::nullopt;
	}

	if (atd.record_debug_samples) {
		for (size_t i = 0; i < out_buf_len && atd.debug_buffer->samples.size() < atd.debug_buffer->samples.capacity(); i += dsp::NUM_CHANNELS) {
			atd.debug_buffer->samples.emplace_back(out_buf[i], out_buf[i + 1]);
		}

		if (atd.debug_buffer->samples.size() == atd.debug_buffer->samples.capacity()) {
			atd.record_debug_samples = false;
		}
	}

	return ret;
}

size_t process_messages(AudioThreadData& atd, const size_t num_messages) {
	stac::lfmq::Message msg;
	size_t num_messages_processed = 0;

	for (size_t i = 0; i < num_messages && g_message_queue.pop(&msg); i++) {
		process_message(atd, msg);

		num_messages_processed++;
	}

	return num_messages_processed;
}

bool process_message(AudioThreadData& atd, const stac::lfmq::Message<>& msg) {
	bool successfully_processed;

	switch (msg.metadata.type) {
	case stac::lfmq::MessageType::PLAY_AT:
	{
		const dsp::time_ms_discrete_t play_time = msg.get_payload<dsp::time_ms_discrete_t>();
		successfully_processed = process_play_message(atd, play_time);
		break;
	}
	case stac::lfmq::MessageType::PAUSE:
		successfully_processed = process_pause_message(atd);
		break;
	case stac::lfmq::MessageType::VOLUME:
		successfully_processed = process_volume_message(atd);
		break;
	case stac::lfmq::MessageType::STOP:
		successfully_processed = process_stop_message(atd);
		break;
	case stac::lfmq::MessageType::TOGGLE_OSCILLATOR_TRACK:
	{
		const dsp::frequency_hz_t tone_frequency = msg.get_payload<dsp::frequency_hz_t>();
		successfully_processed = process_toggle_oscillator_track(atd, tone_frequency);
		break;
	}
	case stac::lfmq::MessageType::TOGGLE_SIGNAL_TRACK:
		successfully_processed = process_toggle_signal_track(atd);
		break;
	case stac::lfmq::MessageType::RECORD_DEBUG_SAMPLES:
		successfully_processed = process_record_debug_samples(atd);
		break;
	default:
		successfully_processed = false;
		break;
	}

	return successfully_processed;
}

/*
 * TODO: this should really fade between the audio at the current sample index and the
 * one at the requested time so that audio glitches are avoided
 */
bool process_play_message(AudioThreadData& atd, const dsp::time_ms_discrete_t time) {
	const size_t sample_index = dsp::utils::sample_index_from_time(atd.signal_track.data->sample_rate, time);

	if (sample_index >= atd.signal_track.data->samples.size()) {
		return false;
	}

	atd.state = AudioThreadState::PLAYING;
	atd.sample_index = sample_index;

	return true;
}

bool process_pause_message(AudioThreadData& atd) {
	if (atd.state == AudioThreadState::PAUSED) {
		atd.state = AudioThreadState::PLAYING;

		atd.amplitude_interpolator.set_values(atd.amplitude_interpolator.get_current_val(), atd.amplitude_scalar);
	} else if (atd.state == AudioThreadState::PLAYING) {
		// ensure volume is smoothly cut-off before pausing
		StateTransition state_transition = {
			.next_state = AudioThreadState::PAUSED,
			.transition_condition = [](const AudioThreadData& data) { return data.amplitude_interpolator.is_target_reached(); }
		};
		atd.state_transition = std::move(state_transition);

		atd.amplitude_interpolator.set_values(atd.amplitude_interpolator.get_current_val(), dsp::SAMPLE_SILENCE);
	}

	return true;
}

bool process_volume_message(AudioThreadData& atd) {
	// toggle the mute status of the audio stream
	atd.is_muted = !atd.is_muted;

	const dsp::amplitude_t target_amplitude = (atd.is_muted) ? 0.0 : atd.amplitude_scalar;

	atd.amplitude_interpolator.set_values(atd.amplitude_interpolator.get_current_val(), target_amplitude);

	return true;
}

bool process_stop_message(AudioThreadData& atd) {
	if (atd.state == AudioThreadState::PLAYING) {
		StateTransition state_transition = {
			.next_state = AudioThreadState::IDLE,
			.transition_condition = [](const AudioThreadData& data) { return data.amplitude_interpolator.is_target_reached(); }
		};
		atd.state_transition = std::move(state_transition);

		atd.amplitude_interpolator.set_values(atd.amplitude_interpolator.get_current_val(), dsp::SAMPLE_SILENCE);
	} else {
		atd.state = AudioThreadState::IDLE;
	}

	return true;
}

bool process_toggle_oscillator_track(AudioThreadData& atd, const dsp::frequency_hz_t tone_frequency) {
	atd.oscillator_track.is_enabled = !atd.oscillator_track.is_enabled;
	atd.oscillator_track.data.set_fundamental_frequency(tone_frequency);

	return true;
}

bool process_toggle_signal_track(AudioThreadData& atd) {
	atd.signal_track.is_enabled = !atd.signal_track.is_enabled;

	return true;
}

bool process_record_debug_samples(AudioThreadData& atd) {
	atd.record_debug_samples = true;

	return true;
}

enum class UserChoices : uint8_t {
	PLAY_SIGNAL_FROM_BEGINNING = 1,
	PAUSE_OR_RESUME_AUDIO     = 2,
	TOGGLE_MUTE               = 3,
	STOP_PLAYBACK             = 4,
	TOGGLE_NOTE_TRACK         = 5,
	TOGGLE_SIGNAL_TRACK       = 6,
	RECORD_DEBUG_SAMPLES      = 7
};

void display_options() {
	std::cout << "Choose one of the following options:\n"
		<< static_cast<int32_t>(UserChoices::PLAY_SIGNAL_FROM_BEGINNING) << ". Play Signal From Beginning\n"
		<< static_cast<int32_t>(UserChoices::PAUSE_OR_RESUME_AUDIO)      << ". Pause/Resume Audio\n"
		<< static_cast<int32_t>(UserChoices::TOGGLE_MUTE)                << ". Toggle Mute\n"
		<< static_cast<int32_t>(UserChoices::STOP_PLAYBACK)              << ". Stop\n"
		<< static_cast<int32_t>(UserChoices::TOGGLE_NOTE_TRACK)          << ". Toggle Note Track\n"
		<< static_cast<int32_t>(UserChoices::TOGGLE_SIGNAL_TRACK)        << ". Toggle Signal Track\n"
		<< static_cast<int32_t>(UserChoices::RECORD_DEBUG_SAMPLES)       << ". Record Debug Samples\n"
		<< "Selected option: ";
}

stac::lfmq::MessageType process_user_input() {
	std::string user_input;
	std::cin >> user_input;

	uint8_t option{};
	std::from_chars_result result = std::from_chars(user_input.data(),
		user_input.data() + user_input.size(), option);

	// error while parsing the input
	if (result.ec != std::errc()) {
		return stac::lfmq::MessageType::UNKNOWN;
	}

	stac::lfmq::Message msg;
	stac::lfmq::MessageMetadata msg_metadata(stac::lfmq::MessageType::UNKNOWN);

	switch (static_cast<UserChoices>(option)) {
	case UserChoices::PLAY_SIGNAL_FROM_BEGINNING:
		msg_metadata.type = stac::lfmq::MessageType::PLAY_AT;
		// the cast is necessary so the Message is able to correctly deduce the type
		msg.set_payload(static_cast<dsp::time_ms_discrete_t>(0));
		break;
	case UserChoices::PAUSE_OR_RESUME_AUDIO:
		msg_metadata.type = stac::lfmq::MessageType::PAUSE;
		break;
	case UserChoices::TOGGLE_MUTE:
		msg_metadata.type = stac::lfmq::MessageType::VOLUME;
		break;
	case UserChoices::STOP_PLAYBACK:
		msg_metadata.type = stac::lfmq::MessageType::STOP;
		break;
	case UserChoices::TOGGLE_NOTE_TRACK:
	{
		static constexpr stac::Tone tone = { .note = stac::Note::A, .octave = stac::Octave::TWO };

		msg_metadata.type = stac::lfmq::MessageType::TOGGLE_OSCILLATOR_TRACK;
		msg.set_payload(tone.frequency());
		break;
	}
	case UserChoices::TOGGLE_SIGNAL_TRACK:
		msg_metadata.type = stac::lfmq::MessageType::TOGGLE_SIGNAL_TRACK;
		break;
	case UserChoices::RECORD_DEBUG_SAMPLES:
		msg_metadata.type = stac::lfmq::MessageType::RECORD_DEBUG_SAMPLES;
		break;
	default:
		msg_metadata.type = stac::lfmq::MessageType::UNKNOWN;
		break;
	}

	if (msg_metadata.type != stac::lfmq::MessageType::UNKNOWN) {
		msg.metadata = msg_metadata;

		g_message_queue.push(msg);
	}

	return msg_metadata.type;
}
