// SPDX-License-Identifier: GPL-2.0-or-later
#include <LibISDB/LibISDB.hpp>
#include <LibISDB/Base/FileStream.hpp>
#include <LibISDB/TS/TSPacket.hpp>
#include <array>
#include <filesystem>
#include <iostream>
#include <unistd.h>

namespace {
bool Check(bool condition, const char *message)
{
	if (!condition)
		std::cerr << message << '\n';
	return condition;
}
}

int main()
{
#if defined(__APPLE__) && !defined(LIBISDB_MACOS)
#error Apple Silicon must select the macOS implementation
#endif
	bool ok = true;
	LibISDB::TSPacket packet;
	std::array<std::uint8_t, LibISDB::TS_PACKET_SIZE> bytes;
	bytes.fill(0xff);
	bytes[0] = 0x47;
	bytes[1] = 0x01;
	bytes[2] = 0x00;
	bytes[3] = 0x10;
	std::array<std::uint8_t, LibISDB::PID_MAX + 1> counters;
	counters.fill(0x10);
	packet.SetData(bytes.data(), bytes.size());
	using Result = LibISDB::TSPacket::ParseResult;
	ok &= Check(packet.ParsePacket(counters.data()) == Result::OK, "Valid TS rejected");
	ok &= Check(packet.GetPID() == 0x100 && packet.GetPayloadSize() == 184, "TS header differs");
	bytes[3] = 0x12;
	packet.SetData(bytes.data(), bytes.size());
	ok &= Check(packet.ParsePacket(counters.data()) == Result::ContinuityError, "Drop not detected");
	bytes[0] = 0;
	packet.SetData(bytes.data(), bytes.size());
	ok &= Check(packet.ParsePacket() == Result::FormatError, "Invalid sync accepted");
	bytes[0] = 0x47;
	bytes[3] = 0x30;
	bytes[4] = 183;
	packet.SetData(bytes.data(), bytes.size());
	ok &= Check(packet.ParsePacket() == Result::FormatError, "Invalid adaptation length accepted");

	// A sparse file validates 64-bit Darwin offsets without writing 4 GiB of data.
	auto pattern = (std::filesystem::temp_directory_path() / "tvtest-port-XXXXXX").string();
	const int descriptor = ::mkstemp(pattern.data());
	if (descriptor < 0)
		return 1;
	::close(descriptor);
	struct RemoveFile {
		std::string path;
		~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); }
	} cleanup{pattern};
	LibISDB::FileStream file;
	using Flag = LibISDB::FileStream::OpenFlag;
	if (!Check(file.Open(pattern, Flag::Read | Flag::Write), "POSIX file open failed"))
		return 1;
	constexpr LibISDB::Stream::OffsetType offset = 0x100000000LL + 17;
	ok &= Check(file.SetPos(offset, LibISDB::Stream::SetPosType::Begin), "64-bit seek failed");
	const char marker = 'T';
	ok &= Check(file.Write(&marker, 1) == 1, "File write failed");
	ok &= Check(file.GetPos() == offset + 1, "64-bit position truncated");
	ok &= Check(file.GetSize() == static_cast<LibISDB::Stream::SizeType>(offset + 1), "File size truncated");
	ok &= Check(file.SetPos(offset, LibISDB::Stream::SetPosType::Begin), "File rewind failed");
	char result = 0;
	ok &= Check(file.Read(&result, 1) == 1 && result == marker, "File read differs");
	ok &= Check(file.Read(&result, 1) == 0 && file.IsEnd(), "EOF not detected");
	ok &= Check(!file.SetPos(-1, LibISDB::Stream::SetPosType::Begin), "Negative seek accepted");
	ok &= Check(file.IsEnd(), "Failed seek discarded EOF state");
	ok &= Check(file.SetPos(0, LibISDB::Stream::SetPosType::Begin) && !file.IsEnd(), "Seek did not clear EOF");
	ok &= Check(file.Close(), "File close failed");
	ok &= Check(!file.Open(pattern + "/missing", Flag::Read), "Missing file accepted");
	return ok ? 0 : 1;
}
