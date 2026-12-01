// SPDX-License-Identifier: GPL-2.0-or-later
#include <LibISDB/LibISDB.hpp>
#include <LibISDB/TS/TSPacket.hpp>
#include <array>
#include <fstream>
#include <iostream>

// Development diagnostic for aligned 188-byte TS files, not a playback engine.
int main(int argc, char **argv)
{
	if (argc != 2) {
		std::cerr << "Usage: tvtest-tsinspect FILE.ts (188-byte aligned TS)\n";
		return 2;
	}
	std::ifstream input(argv[1], std::ios::binary);
	if (!input) {
		std::cerr << "Cannot open input file\n";
		return 2;
	}
	std::array<std::uint8_t, LibISDB::TS_PACKET_SIZE> bytes{};
	std::array<std::uint8_t, LibISDB::PID_MAX + 1> continuity;
	continuity.fill(0x10); // LibISDB's sentinel for an unknown continuity counter.
	LibISDB::TSPacket packet;
	std::uint64_t packets = 0, errors = 0;
	while (input.read(reinterpret_cast<char *>(bytes.data()), bytes.size())) {
		packet.SetData(bytes.data(), bytes.size());
		if (packet.ParsePacket(continuity.data()) != LibISDB::TSPacket::ParseResult::OK)
			++errors;
		++packets;
	}
	if (input.bad() || !input.eof()) {
		std::cerr << "Input read failed\n";
		return 2;
	}
	if (input.gcount() != 0) {
		std::cerr << "Truncated TS packet at end of file\n";
		return 1;
	}
	if (packets == 0) {
		std::cerr << "No TS packets in input\n";
		return 1;
	}
	std::cout << "packets=" << packets << " errors=" << errors << '\n';
	return errors == 0 ? 0 : 1;
}
