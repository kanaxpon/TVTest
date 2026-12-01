// SPDX-License-Identifier: GPL-2.0-or-later
#include <LibISDB/LibISDB.hpp>
#include <LibISDB/Filters/TSPacketParserFilter.hpp>
#include <LibISDB/Filters/AnalyzerFilter.hpp>
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>

namespace {
using Bytes = std::vector<std::uint8_t>;

bool Check(bool condition, const char *message)
{
	if (!condition)
		std::cerr << message << '\n';
	return condition;
}

// Independent bitwise CRC fixture generator; checked against CRC-32/MPEG-2's
// "123456789" check value. Production section assembly/CRC remain in LibISDB.
std::uint32_t FixtureCRC(const Bytes &bytes)
{
	std::uint32_t crc = 0xffffffff;
	for (auto byte : bytes) {
		crc ^= static_cast<std::uint32_t>(byte) << 24;
		for (int bit = 0; bit < 8; ++bit)
			crc = (crc << 1) ^ ((crc & 0x80000000) ? 0x04c11db7 : 0);
	}
	return crc;
}

Bytes Section(std::uint8_t table, std::uint16_t extension, const Bytes &payload, unsigned version = 0)
{
	const auto length = payload.size() + 9;
	Bytes section{table, static_cast<std::uint8_t>((table >= 0x40 ? 0xf0 : 0xb0) | (length >> 8)),
		static_cast<std::uint8_t>(length), static_cast<std::uint8_t>(extension >> 8),
		static_cast<std::uint8_t>(extension), static_cast<std::uint8_t>(0xc1 | (version << 1)), 0, 0};
	section.insert(section.end(), payload.begin(), payload.end());
	const auto crc = FixtureCRC(section);
	for (int shift = 24; shift >= 0; shift -= 8)
		section.push_back(static_cast<std::uint8_t>(crc >> shift));
	return section;
}

Bytes PAT(std::uint16_t stream = 1, std::uint16_t service = 100, unsigned version = 0)
{
	return Section(0, stream, {static_cast<std::uint8_t>(service >> 8),
		static_cast<std::uint8_t>(service), 0xe1, 0x00}, version);
}

Bytes PMT()
{
	// PCR/video PID 0x101, MPEG-2 video; audio PID 0x102, AAC.
	return Section(2, 100, {0xe1, 0x01, 0xf0, 0x00,
		0x02, 0xe1, 0x01, 0xf0, 0x00, 0x0f, 0xe1, 0x02, 0xf0, 0x00});
}

Bytes SDT()
{
	// ARIB hiragana invocation, then the upstream test's "テレビショッピング".
	const Bytes name{0x1b, 0x7c, 0xc6, 0xec, 0xd3, 0xb7, 0xe7, 0xc3, 0xd4, 0xf3, 0xb0};
	Bytes descriptor{0x48, static_cast<std::uint8_t>(3 + name.size()), 0x01, 0,
		static_cast<std::uint8_t>(name.size())};
	descriptor.insert(descriptor.end(), name.begin(), name.end());
	Bytes payload{0, 2, 0xff, 0, 100, 0xfc, 0x80, static_cast<std::uint8_t>(descriptor.size())};
	payload.insert(payload.end(), descriptor.begin(), descriptor.end());
	return Section(0x42, 1, payload);
}

Bytes EIT()
{
	const Bytes name{0x1b, 0x7c, 0xc6, 0xec, 0xd3, 0xb7, 0xe7, 0xc3, 0xd4, 0xf3, 0xb0};
	Bytes descriptor{0x4d, static_cast<std::uint8_t>(5 + name.size()), 'j', 'p', 'n',
		static_cast<std::uint8_t>(name.size())};
	descriptor.insert(descriptor.end(), name.begin(), name.end());
	descriptor.push_back(0); // Empty event text.
	// Present event 0x1234, MJD 51544 = 2000-01-01, 12:34:56, 30 minutes.
	Bytes payload{0, 1, 0, 2, 0, 0x4e, 0x12, 0x34, 0xc9, 0x58, 0x12, 0x34, 0x56,
		0, 0x30, 0, 0x80, static_cast<std::uint8_t>(descriptor.size())};
	payload.insert(payload.end(), descriptor.begin(), descriptor.end());
	return Section(0x4e, 100, payload);
}

Bytes TOT()
{
	Bytes section{0x73, 0x70, 11, 0xc9, 0x58, 0x12, 0x34, 0x56, 0xf0, 0};
	const auto crc = FixtureCRC(section);
	for (int shift = 24; shift >= 0; shift -= 8)
		section.push_back(static_cast<std::uint8_t>(crc >> shift));
	return section;
}

// Adaptation-field padding makes the exact PSI split explicit, including splits
// inside the section header. The input chunks below then split TS headers too.
Bytes Packets(const Bytes &section, std::uint16_t pid, std::uint8_t &counter, std::size_t firstSize = 183)
{
	Bytes result;
	for (std::size_t pos = 0; pos < section.size();) {
		const bool first = pos == 0;
		const auto count = std::min(section.size() - pos, first ? firstSize : std::size_t{184});
		const auto payloadSize = count + (first ? 1 : 0);
		std::array<std::uint8_t, 188> packet;
		packet.fill(0xff);
		packet[0] = 0x47;
		packet[1] = static_cast<std::uint8_t>((pid >> 8) | (first ? 0x40 : 0));
		packet[2] = static_cast<std::uint8_t>(pid);
		packet[3] = (payloadSize < 184 ? 0x30 : 0x10) | (counter++ & 0x0f);
		if (payloadSize < 184) {
			packet[4] = static_cast<std::uint8_t>(183 - payloadSize);
			if (packet[4] > 0)
				packet[5] = 0;
		}
		auto offset = packet.size() - payloadSize;
		if (first)
			packet[offset++] = 0; // pointer_field
		std::copy_n(section.data() + pos, count, packet.data() + offset);
		result.insert(result.end(), packet.begin(), packet.end());
		pos += count;
	}
	return result;
}

void Append(Bytes &destination, const Bytes &source)
{
	destination.insert(destination.end(), source.begin(), source.end());
}

bool Feed(LibISDB::TSPacketParserFilter &parser, const Bytes &bytes, std::size_t chunk)
{
	for (std::size_t pos = 0; pos < bytes.size(); pos += chunk) {
		LibISDB::DataBuffer buffer;
		buffer.SetData(bytes.data() + pos, std::min(chunk, bytes.size() - pos));
		LibISDB::SingleDataStream<LibISDB::DataBuffer> stream(&buffer);
		if (!parser.ReceiveData(&stream))
			return false;
	}
	return true;
}
}

int main()
{
	bool ok = Check(FixtureCRC({'1','2','3','4','5','6','7','8','9'}) == 0x0376e6e7, "Fixture CRC check failed");
	// Stack lifetime exceeds the connection; no owning graph or raw new needed.
	LibISDB::AnalyzerFilter analyzer;
	LibISDB::TSPacketParserFilter parser;
	ok &= Check(parser.SetOutputFilter(&analyzer, analyzer.GetInputSink()), "Cannot connect filters");
	parser.SetGenerate1SegPAT(false);
	ok &= Check(parser.StartStreaming(), "Cannot start filters");
	for (auto split : {std::size_t{1}, std::size_t{5}, std::size_t{8}, std::size_t{183}}) {
		for (auto chunk : {std::size_t{1}, std::size_t{7}, std::size_t{187}, std::size_t{188}, std::size_t{4096}}) {
			parser.ResetGraph();
			std::uint8_t patCounter = 0, pmtCounter = 0, sdtCounter = 0, eitCounter = 0, totCounter = 0;
			Bytes bytes = Packets(PAT(), 0, patCounter, split);
			Append(bytes, Packets(PMT(), 0x100, pmtCounter, split));
			Append(bytes, Packets(SDT(), 0x11, sdtCounter, split));
			Append(bytes, Packets(EIT(), 0x12, eitCounter, split));
			Append(bytes, Packets(TOT(), 0x14, totCounter, split));
			ok &= Check(Feed(parser, bytes, chunk), "Feed failed");
			LibISDB::AnalyzerFilter::ServiceInfo service{};
			ok &= Check(analyzer.GetServiceCount() == 1 && analyzer.GetServiceInfo(0, &service), "PAT service not acquired");
			ok &= Check(service.ServiceID == 100 && service.PMTPID == 0x100 && service.IsPMTAcquired,
				"PAT/PMT service mapping differs");
			ok &= Check(service.PCRPID == 0x101 && service.VideoESList.size() == 1
				&& service.AudioESList.size() == 1, "PMT stream classification differs");
			ok &= Check(!service.VideoESList.empty() && service.VideoESList[0].PID == 0x101
				&& !service.AudioESList.empty() && service.AudioESList[0].PID == 0x102, "PMT ES PID differs");
			ok &= Check(service.ServiceName == "テレビショッピング" && analyzer.GetNetworkID() == 2,
				"SDT/ARIB name differs");
			LibISDB::String eventName;
			LibISDB::DateTime time;
			ok &= Check(analyzer.GetEventID(0) == 0x1234 && analyzer.GetEventName(0, &eventName)
				&& eventName == "テレビショッピング" && analyzer.GetEventDuration(0) == 1800,
				"EIT event metadata differs");
			ok &= Check(analyzer.GetTOTTime(&time) && time.Year == 2000 && time.Month == 1
				&& time.Day == 1 && time.Hour == 12 && time.Minute == 34 && time.Second == 56,
				"TOT time differs");
			ok &= Check(parser.GetPacketCount().ContinuityError == 0, "Fixture continuity error");
		}
	}

	parser.ResetGraph();
	std::uint8_t counter = 0;
	auto corrupt = PAT();
	corrupt.back() ^= 1;
	ok &= Check(Feed(parser, Packets(corrupt, 0, counter), 7)
		&& analyzer.GetServiceCount() == 0, "CRC-invalid PAT accepted");
	ok &= Check(Feed(parser, Packets(PAT(), 0, counter), 7)
		&& analyzer.GetServiceCount() == 1, "Valid PAT after CRC error not acquired");
	counter = 0;
	corrupt = PMT();
	corrupt.back() ^= 1;
	ok &= Check(Feed(parser, Packets(corrupt, 0x100, counter), 7)
		&& !analyzer.IsServicePMTAcquired(0), "CRC-invalid PMT accepted");
	ok &= Check(Feed(parser, Packets(PMT(), 0x100, counter), 7)
		&& analyzer.IsServicePMTAcquired(0), "Valid PMT recovery failed");
	counter = 0;
	corrupt = SDT();
	corrupt.back() ^= 1;
	LibISDB::String name;
	ok &= Check(Feed(parser, Packets(corrupt, 0x11, counter), 7)
		&& !analyzer.IsSDTUpdated(), "CRC-invalid SDT accepted");
	ok &= Check(Feed(parser, Packets(SDT(), 0x11, counter), 7)
		&& analyzer.GetServiceName(0, &name) && name == "テレビショッピング", "SDT recovery failed");

	counter = 0;
	corrupt = EIT();
	corrupt.back() ^= 1;
	ok &= Check(Feed(parser, Packets(corrupt, 0x12, counter), 7)
		&& !analyzer.IsEITUpdated(), "CRC-invalid EIT accepted");
	ok &= Check(Feed(parser, Packets(EIT(), 0x12, counter), 7)
		&& analyzer.GetEventName(0, &name) && name == "テレビショッピング", "EIT recovery failed");
	counter = 0;
	corrupt = TOT();
	corrupt.back() ^= 1;
	LibISDB::DateTime time;
	ok &= Check(Feed(parser, Packets(corrupt, 0x14, counter), 7)
		&& !analyzer.GetTOTTime(&time), "CRC-invalid TOT accepted");
	ok &= Check(Feed(parser, Packets(TOT(), 0x14, counter), 7)
		&& analyzer.GetTOTTime(&time) && time.Year == 2000, "TOT recovery failed");

	// Reset also discards a partial PSI header and old PMT/name state.
	parser.ResetGraph();
	counter = 0;
	auto partial = Packets(PAT(), 0, counter, 1);
	partial.resize(188);
	ok &= Check(Feed(parser, partial, 7) && analyzer.GetServiceCount() == 0, "Incomplete PAT accepted");
	parser.ResetGraph();
	counter = 0;
	ok &= Check(Feed(parser, Packets(PAT(3, 200), 0, counter), 7)
		&& analyzer.GetTransportStreamID() == 3 && analyzer.GetServiceID(0) == 200
		&& !analyzer.IsServicePMTAcquired(0), "Reset retained old service state");
	LibISDB::String oldName;
	LibISDB::DateTime oldTime;
	ok &= Check(!analyzer.GetEventName(0, &oldName) && !analyzer.GetTOTTime(&oldTime),
		"Reset retained old event/time state");
	parser.StopStreaming();
	parser.ResetOutputFilters();
	return ok ? 0 : 1;
}
