// SPDX-License-Identifier: GPL-2.0-or-later
#include <LibISDB/LibISDB.hpp>
#include <LibISDB/Base/FileStreamPOSIX.hpp>
#include <array>
#include <filesystem>
#include <iostream>
#include <limits>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

namespace {
using File = LibISDB::FileStreamPOSIX;
using Flag = File::OpenFlag;

bool Check(bool condition, const char *message)
{
	if (!condition)
		std::cerr << message << '\n';
	return condition;
}

// Attach test-owned pipe descriptors without changing the production API.
class PipeStream : public File {
public:
	explicit PipeStream(int descriptor) { m_File = descriptor; }
};

struct TemporaryDirectory {
	std::string path;
	~TemporaryDirectory() { std::error_code error; std::filesystem::remove_all(path, error); }
};
}

int main()
{
	auto pattern = (std::filesystem::temp_directory_path() / "tvtest-io-XXXXXX").string();
	if (::mkdtemp(pattern.data()) == nullptr)
		return 1;
	TemporaryDirectory cleanup{pattern};
	const auto path = pattern + "/録画 test.ts";
	bool ok = true;
	char byte = 'T';
	File file;
	ok &= Check(file.Read(&byte, 1) == 0 && file.GetLastErrorCode() == std::errc::bad_file_descriptor,
		"Closed read did not retain EBADF");
	ok &= Check(!file.Flush() && file.GetLastErrorCode() == std::errc::bad_file_descriptor,
		"Closed flush did not retain EBADF");
	ok &= Check(file.GetSize() == 0 && file.GetLastErrorCode() == std::errc::bad_file_descriptor,
		"Closed size did not retain EBADF");
	ok &= Check(file.GetPos() == 0 && file.GetLastErrorCode() == std::errc::bad_file_descriptor,
		"Closed position did not retain EBADF");
	ok &= Check(!file.SetPos(0, File::SetPosType::Begin)
		&& file.GetLastErrorCode() == std::errc::bad_file_descriptor, "Closed seek lost EBADF");
	ok &= Check(!file.Open(path, Flag::Write | Flag::Truncate), "Truncate created a missing file without Create");
	file.Close();
	// Remove any file created by an unpatched implementation before testing Create.
	std::filesystem::remove(path);
	if (!Check(file.Open(path, Flag::Read | Flag::Write | Flag::Create), "Create did not create the file"))
		return 1;
	struct stat info{};
	ok &= Check(::stat(path.c_str(), &info) == 0 && (info.st_mode & 0077) == 0,
		"Created file grants group/other access");
	ok &= Check(file.Write(&byte, 1) == 1 && !file.GetLastErrorCode(), "Write failed");
	ok &= Check(file.Flush() && !file.GetLastErrorCode(), "Flush failed");
	ok &= Check(file.Read(nullptr, 1) == 0 && file.GetLastErrorCode() == std::errc::invalid_argument,
		"Null read not rejected");
	ok &= Check(file.Read(&byte, std::numeric_limits<std::size_t>::max()) == 0
		&& file.GetLastErrorCode() == std::errc::invalid_argument, "Oversized read not rejected");
	ok &= Check(file.Write(&byte, std::numeric_limits<std::size_t>::max()) == 0
		&& file.GetLastErrorCode() == std::errc::invalid_argument, "Oversized write not rejected");
	ok &= Check(file.Read(nullptr, 0) == 0 && !file.GetLastErrorCode(), "Zero read is not a successful no-op");
	ok &= Check(file.SetPos(0, File::SetPosType::Begin) && !file.GetLastErrorCode(), "Successful seek retained error");
	file.Close();
	ok &= Check(file.Open(path, Flag::Write | Flag::Create), "Reopen existing file failed");
	ok &= Check(file.GetSize() == 1, "Create unexpectedly truncated file");
	ok &= Check(file.Read(&byte, 1) == 0 && file.GetLastErrorCode() == std::errc::bad_file_descriptor
		&& !file.IsEnd(), "Read error confused with EOF");
	ok &= Check(file.Write(&byte, 1) == 1 && !file.GetLastErrorCode(), "Successful write retained error");
	file.Close();
	ok &= Check(!file.Open(path, Flag::Write | Flag::New)
		&& file.GetLastErrorCode() == std::errc::file_exists, "New overwrote existing file");
	ok &= Check(file.Open(path, Flag::Read), "Read-only open failed");
	ok &= Check(file.Write(&byte, 1) == 0 && file.GetLastErrorCode() == std::errc::bad_file_descriptor,
		"Write error not retained");
	ok &= Check(file.Read(&byte, 1) == 1 && !file.GetLastErrorCode(), "Read did not clear stale write error");
	ok &= Check(file.Read(&byte, 1) == 0 && file.IsEnd() && !file.GetLastErrorCode(), "EOF reported as an error");
	file.Close();
	ok &= Check(file.Open(path, Flag::Write | Flag::Append | Flag::Create), "Append open failed");
	ok &= Check(file.Write(&byte, 1) == 1 && file.GetSize() == 2, "Append overwrote content");
	file.Close();
	ok &= Check(file.Open(path, Flag::Write | Flag::Truncate) && file.GetSize() == 0, "Truncate failed");
	file.Close();

	int descriptors[2];
	if (::pipe(descriptors) != 0)
		return 1;
	PipeStream reader(descriptors[0]), writer(descriptors[1]);
	ok &= Check(::fcntl(descriptors[0], F_SETFL, O_NONBLOCK) == 0, "Nonblocking pipe setup failed");
	ok &= Check(writer.Write(&byte, 1) == 1, "Pipe write failed");
	std::array<char, 16> buffer{};
	ok &= Check(reader.Read(buffer.data(), buffer.size()) == 1 && !reader.IsEnd(), "Short read incorrectly set EOF");
	ok &= Check(reader.Read(buffer.data(), buffer.size()) == 0
		&& reader.GetLastErrorCode() == std::errc::resource_unavailable_try_again && !reader.IsEnd(),
		"EAGAIN confused with EOF");
	ok &= Check(!writer.Flush() && writer.GetLastErrorCode(), "Pipe fsync error lost");
	ok &= Check(reader.GetPos() == 0 && reader.GetLastErrorCode() == std::errc::invalid_seek, "Pipe tell error lost");
	writer.Close();
	ok &= Check(reader.Read(buffer.data(), buffer.size()) == 0 && reader.IsEnd()
		&& !reader.GetLastErrorCode(), "Pipe EOF did not clear earlier error");
	return ok ? 0 : 1;
}
