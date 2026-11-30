#pragma once

#include <charconv>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace MessageFrame
{
	constexpr std::size_t HeaderSize = 4;
	constexpr std::size_t MaxPayloadSize = 9999;

	inline std::vector<unsigned char> make(const std::vector<unsigned char>& payload)
	{
		if (payload.empty() || payload.size() > MaxPayloadSize)
			throw std::length_error("Invalid message size");

		// Example: a 42-byte message starts with "0042".
		const std::string header = std::format("{:04}", payload.size());

		std::vector<unsigned char> frame;
		frame.reserve(HeaderSize + payload.size());

		frame.insert(frame.end(), header.begin(), header.end());
		frame.insert(frame.end(), payload.begin(), payload.end());

		return frame;
	}

	inline std::size_t readSize(std::string_view header)
	{
		if (header.size() != HeaderSize)
			throw std::invalid_argument("Invalid header length");

		std::size_t size{};

		const auto result = std::from_chars(header.data(), header.data() + header.size(), size);

		if (result.ec != std::errc{} || result.ptr != header.data() + header.size() || size == 0 ||
		    size > MaxPayloadSize)
		{
			throw std::invalid_argument("Invalid message size");
		}

		return size;
	}
} // namespace MessageFrame