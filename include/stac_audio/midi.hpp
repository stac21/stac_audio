#pragma once

#include <cstdint>
#include <optional>

namespace stac::midi {
using message_t = uint8_t;

enum class MessageType : bool {
	data   = static_cast<bool>(0),
	status = static_cast<bool>(1)
};

enum class StatusType : uint8_t {
	note_off              = 0x8,
	note_on               = 0x9,
	polyphonic_aftertouch = 0xA,
	control_change        = 0xB,
	program_change        = 0xC,
	channel_aftertouch    = 0xD,
	pitch_bend_change     = 0xE,
	system_message        = 0xF
};

/**
 * @brief Parse the message type of the message (status or data)
 * @return The message type of the message (status or data)
 */
MessageType parse_message_type(message_t message) noexcept;
/**
 * @brief Parse the status type of the message
 * @return The status type of the message. nullopt if the message is not a status byte or the status bits are not a valid status type
 */
std::optional<StatusType> parse_status_type(message_t message) noexcept;
/**
 * @brief Parse the channel number of the status byte.
 * @return The channel number of the status byte. nullopt if the message is not a status byte
 */
std::optional<uint8_t> parse_channel_number(message_t message) noexcept;
/**
 * @brief Parse the data of the data byte
 * @return The data of the data byte. nullopt if the message is not a data byte
 */
std::optional<uint8_t> parse_data(message_t message) noexcept;

static_assert(false, "Come up with a data structure to use to handle real-time midi playing for waves/instruments.");
static_assert(false, "A vector with NUM_SEMITONES capacity is probably fine. Then the audio thread can just loop through that");
struct Event {
	uint8_t channel_num = 0;
	uint8_t data1 = 0;
	uint8_t data2 = 0;
	StatusType type = StatusType::note_off;
};
}
