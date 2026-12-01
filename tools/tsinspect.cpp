// SPDX-License-Identifier: GPL-2.0-or-later
#include <LibISDB/LibISDB.hpp>
#include <LibISDB/TS/TSPacket.hpp>
#include <LibISDB/Base/FileStream.hpp>
#include <array>
#include <iostream>

// Development diagnostic for aligned 188-byte TS files, not a playback engine.
int main(int argc, char **argv)
{
	if (argc != 2) {
		std::cerr << "Usage: tvtest-tsinspect FILE.ts (188-byte aligned TS)\n";
		return 2;
	}
	LibISDB::FileStream input;
	if (!input.Open(argv[1], LibISDB::FileStream::OpenFlag::Read)) {
		std::cerr << "Cannot open input file\n";
		return 2;
	}
	// Keep file input buffered while bounding memory independently of file size.
	constexpr std::size_t PacketsPerRead = 256;
	std::array<std::uint8_t, LibISDB::TS_PACKET_SIZE * PacketsPerRead> bytes{};
	std::array<std::uint8_t, LibISDB::PID_MAX + 1> continuity;
	continuity.fill(0x10); // LibISDB's sentinel for an unknown continuity counter.
	LibISDB::TSPacket packet;
	std::uint64_t packets = 0, errors = 0;
	for (;;) {
		std::size_t size = 0;
		while (size < bytes.size()) {
			const auto read = input.Read(bytes.data() + size, bytes.size() - size);
			if (input.GetLastErrorCode()) {
				std::cerr << "Input read failed: " << input.GetLastErrorCode().message() << '\n';
				return 2;
			}
			if (read == 0)
				break;
			size += read;
		}
		if (size == 0)
			break;
		if (size % LibISDB::TS_PACKET_SIZE != 0) {
			std::cerr << "Truncated TS packet at end of file\n";
			return 1;
		}
		for (std::size_t offset = 0; offset < size; offset += LibISDB::TS_PACKET_SIZE) {
			packet.SetData(bytes.data() + offset, LibISDB::TS_PACKET_SIZE);
			if (packet.ParsePacket(continuity.data()) != LibISDB::TSPacket::ParseResult::OK)
				++errors;
			++packets;
		}
	}
	if (packets == 0) {
		std::cerr << "No TS packets in input\n";
		return 1;
	}
	std::cout << "packets=" << packets << " errors=" << errors << '\n';
	return errors == 0 ? 0 : 1;
}
