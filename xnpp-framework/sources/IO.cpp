#include <Xna/CSharp/IO.hpp>
#include "pch.hpp"

//////////////////////////////////////////////////////////////////
// STREAM														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	int64_t Stream::ReadByte() {
		uint8_t oneByteArray = 0;
		auto span = std::span{ &oneByteArray, 1 };

		const auto r = Read(span, 0, 1);

		return r <= 0 ? -1 : static_cast<int64_t>(oneByteArray);
	}

	int64_t Stream::ReadAtLeastCore(std::span<uint8_t> buffer, int64_t minimumBytes) {
		XNPP_CORE_ASSERT(minimumBytes >= 0, "minimumBytes must be non-negative.");
		XNPP_CORE_ASSERT(static_cast<size_t>(minimumBytes) <= buffer.size(), "minimumBytes exceeds buffer size.");

		if (minimumBytes <= 0)
			return 0;

		int64_t totalRead = 0;
		while (totalRead < minimumBytes)
		{
			const auto read = Read(buffer, totalRead, minimumBytes - totalRead);
			XNPP_CORE_ASSERT(read > 0, "Unable to read beyond the end of the stream.");

			if (read <= 0)
				break;

			totalRead += read;
		}

		return totalRead;
	}
}

//////////////////////////////////////////////////////////////////
// MEMORY STREAM												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	static constexpr int64_t MemStreamMaxLength = std::numeric_limits<int64_t>::max();

	MemoryStream::MemoryStream(int64_t capacity)
		: _origin(0), _position(0), _length(0), _capacity(0), _isOpen(true)
	{
		XNPP_CORE_ASSERT(capacity >= 0, "Capacity must be non-negative.");
		if (capacity > 0) {
			_buffer.resize(static_cast<size_t>(capacity));
			_capacity = capacity;
		}
	}

	bool MemoryStream::EnsureCapacity(int64_t value) {
		XNPP_CORE_ASSERT(value >= 0, "Invalid value");

		if (value > _capacity)
		{
			auto newCapacity = std::max(value, int64_t(256));

			if (_capacity <= MemStreamMaxLength / 2) {
				const auto doubled = _capacity * 2;
				if (newCapacity < doubled)
					newCapacity = doubled;
			}
			else {
				newCapacity = std::max(value, MemStreamMaxLength);
			}

			Capacity(newCapacity);
			return true;
		}

		return false;
	}

	void MemoryStream::Capacity(int64_t value) {
		XNPP_CORE_ASSERT(value >= _length, "Capacity was less than the current size.");

		if (value != _capacity)
		{
			_buffer.resize(static_cast<size_t>(value));
			_capacity = value;
		}
	}

	void MemoryStream::Position(int64_t value) noexcept {
		XNPP_CORE_ASSERT(value >= 0 && value <= (MemStreamMaxLength - _origin), "Stream position must be non-negative and within bounds.");
		_position = _origin + value;
	}

	int64_t MemoryStream::Read(std::span<uint8_t> buffer, int64_t offset, int64_t count) {
		XNPP_CORE_ASSERT(_isOpen, "Stream is closed.");
		if (!_isOpen) return -1;

		XNPP_CORE_ASSERT(offset >= 0 && count >= 0, "Offset and count must be non-negative.");
		XNPP_CORE_ASSERT(static_cast<size_t>(offset + count) <= buffer.size(), "Offset and count exceed buffer size.");

		if (offset < 0 || count <= 0 || static_cast<size_t>(offset + count) > buffer.size())
			return 0;

		if (_position >= _length)
			return 0;

		const auto availableInStream = _length - _position;
		const auto n = std::min(count, availableInStream);

		if (n <= 0)
			return 0;

		std::copy_n(
			_buffer.begin() + static_cast<std::ptrdiff_t>(_position),
			static_cast<size_t>(n),
			buffer.begin() + static_cast<std::ptrdiff_t>(offset)
		);

		_position += n;

		return n;
	}

	int64_t MemoryStream::ReadByte() {
		XNPP_CORE_ASSERT(_isOpen, "Stream is closed.");
		if (!_isOpen || _position >= _length)
			return -1;

		return static_cast<int64_t>(_buffer[static_cast<size_t>(_position++)]);
	}

	int64_t MemoryStream::Seek(int64_t offset, SeekOrigin loc) noexcept {
		int64_t refLoc = 0;

		switch (loc)
		{
		case SeekOrigin::Begin:
			refLoc = _origin;
			break;
		case SeekOrigin::Current:
			refLoc = _position;
			break;
		case SeekOrigin::End:
			refLoc = _length;
			break;
		default:
			return -1;
		}

		return SeekCore(offset, refLoc);
	}

	int64_t MemoryStream::SeekCore(int64_t offset, int64_t loc) {
		XNPP_CORE_ASSERT(offset <= (MemStreamMaxLength - loc), "Stream position overflow.");
		const auto tempPosition = loc + offset;

		XNPP_CORE_ASSERT(tempPosition >= _origin, "An attempt was made to move the position before the beginning of the stream.");

		if (tempPosition < _origin)
			return -1;

		_position = tempPosition;

		return _position - _origin;
	}

	void MemoryStream::SetLength(int64_t value) {
		XNPP_CORE_ASSERT(_isOpen, "Stream is closed.");
		XNPP_CORE_ASSERT(value >= 0, "Length must be non-negative.");

		if (!_isOpen || value < 0)
			return;

		const auto newLength = _origin + value;
		if (newLength > _capacity) {
			EnsureCapacity(newLength);
		}
		else if (newLength > static_cast<int64_t>(_buffer.size())) {
			_buffer.resize(static_cast<size_t>(newLength));
		}

		_length = newLength;
		if (_position > _length)
			_position = _length;
	}

	void MemoryStream::Write(std::span<const uint8_t> buffer, int64_t offset, int64_t count) {
		XNPP_CORE_ASSERT(_isOpen, "Stream is closed.");
		if (!_isOpen || buffer.empty() || count <= 0) return;

		XNPP_CORE_ASSERT(offset >= 0 && static_cast<size_t>(offset + count) <= buffer.size(), "Offset and count exceed buffer size.");
		if (offset < 0 || static_cast<size_t>(offset + count) > buffer.size()) return;

		const auto endPos = _position + count;
		if (endPos > _capacity) {
			[[maybe_unused]] const auto grown = EnsureCapacity(endPos);
		}
		else if (static_cast<size_t>(endPos) > _buffer.size()) {
			_buffer.resize(static_cast<size_t>(endPos));
		}

		std::copy_n(
			buffer.begin() + static_cast<std::ptrdiff_t>(offset),
			static_cast<size_t>(count),
			_buffer.begin() + static_cast<std::ptrdiff_t>(_position)
		);

		_position = endPos;
		if (_position > _length)
			_length = _position;
	}

	void MemoryStream::WriteByte(uint8_t value) {
		XNPP_CORE_ASSERT(_isOpen, "Stream is closed.");
		if (!_isOpen) return;

		const auto endPos = _position + 1;
		if (endPos > _capacity) {
			[[maybe_unused]] const auto grown = EnsureCapacity(endPos);
		}
		else if (static_cast<size_t>(endPos) > _buffer.size()) {
			_buffer.resize(static_cast<size_t>(endPos));
		}

		_buffer[static_cast<size_t>(_position)] = value;
		_position = endPos;
		if (_position > _length)
			_length = _position;
	}

	std::vector<uint8_t> MemoryStream::CloseAndMove() {
		if (_length < static_cast<int64_t>(_buffer.size())) {
			_buffer.resize(static_cast<size_t>(_length));
		}
		auto buffer = std::move(_buffer);
		Close();
		return buffer;
	}
}

//////////////////////////////////////////////////////////////////
// FILE STREAM													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	FileStream::FileStream(std::filesystem::path const& path, FileMode mode)
		: FileStream(path, mode, mode == FileMode::Append ? FileAccess::Write : FileAccess::ReadWrite)
	{}

	FileStream::FileStream(std::filesystem::path const& path, FileMode mode, FileAccess access)
		: _path(path)
	{
		auto flags = std::ios_base::binary;
		const auto exists = std::filesystem::exists(path);

		_canRead = (access == FileAccess::Read || access == FileAccess::ReadWrite);
		_canWrite = (access == FileAccess::Write || access == FileAccess::ReadWrite);
		_canSeek = (mode != FileMode::Append);

		switch (mode)
		{
		case FileMode::Open:
			XNPP_CORE_ASSERT(exists, std::format("The file {} does not exist.", path.string()));
			if (_canRead) flags |= std::ios_base::in;
			if (_canWrite) flags |= std::ios_base::out;
			break;

		case FileMode::OpenOrCreate:
			if (!exists && _canWrite)
				flags |= std::ios_base::trunc;
			if (_canRead) flags |= std::ios_base::in;
			if (_canWrite) flags |= std::ios_base::out;
			break;

		case FileMode::Create:
			XNPP_CORE_ASSERT(_canWrite, "FileMode::Create requires Write or ReadWrite access.");
			if (_canRead) flags |= std::ios_base::in;
			flags |= std::ios_base::out | std::ios_base::trunc;
			break;

		case FileMode::CreateNew:
			XNPP_CORE_ASSERT(!exists, std::format("The file '{}' already exists.", path.string()));
			XNPP_CORE_ASSERT(_canWrite, "FileMode::CreateNew requires Write or ReadWrite access.");
			if (_canRead) flags |= std::ios_base::in;
			flags |= std::ios_base::out | std::ios_base::trunc;
			break;

		case FileMode::Append:
			flags |= std::ios_base::out | std::ios_base::app;
			_canRead = false;
			_canWrite = true;
			break;

		case FileMode::Truncate:
			XNPP_CORE_ASSERT(exists, std::format("The file {} does not exist.", path.string()));
			XNPP_CORE_ASSERT(_canWrite, "FileMode::Truncate requires Write or ReadWrite access.");
			if (_canRead) flags |= std::ios_base::in;
			flags |= std::ios_base::out | std::ios_base::trunc;
			break;

		default:
			XNPP_ENGINE_TRACE("FileMode is invalid; FileMode::Open will be used by default.");
			XNPP_CORE_ASSERT(exists, std::format("The file {} does not exist.", path.string()));
			if (_canRead) flags |= std::ios_base::in;
			if (_canWrite) flags |= std::ios_base::out;
			break;
		}

		_stream.open(path, flags);

		XNPP_CORE_ASSERT(_stream.is_open() && !_stream.fail(), std::format("Failed to open file: {}", path.string()));
	}

	bool FileStream::CanRead() const noexcept {
		return _stream.is_open() && _canRead && !_stream.bad();
	}

	bool FileStream::CanWrite() const noexcept {
		return _stream.is_open() && _canWrite && !_stream.bad();
	}

	bool FileStream::CanSeek() const noexcept {
		return _stream.is_open() && _canSeek && !_stream.bad();
	}

	int64_t FileStream::Length() const {
		XNPP_CORE_ASSERT(_stream.is_open() && !_stream.bad(), "Invalid stream");

		if (!_stream.is_open() || _stream.bad())
			return 0;

		const auto prevState = _stream.rdstate();
		_stream.clear();

		if (_canRead) {
			const auto currentPos = _stream.tellg();
			_stream.seekg(0, std::ios::end);
			const auto length = _stream.tellg();
			_stream.seekg(currentPos);
			_stream.setstate(prevState);
			return static_cast<int64_t>(length);
		}
		else {
			const auto currentPos = _stream.tellp();
			_stream.seekp(0, std::ios::end);
			const auto length = _stream.tellp();
			_stream.seekp(currentPos);
			_stream.setstate(prevState);
			return static_cast<int64_t>(length);
		}
	}

	int64_t FileStream::Position() const {
		XNPP_CORE_ASSERT(_stream.is_open() && !_stream.bad(), "Invalid stream");

		if (!_stream.is_open() || _stream.bad())
			return -1;

		const auto prevState = _stream.rdstate();
		_stream.clear();

		const auto pos = _canRead ? _stream.tellg() : _stream.tellp();
		_stream.setstate(prevState);

		return static_cast<int64_t>(pos);
	}

	void FileStream::Position(int64_t value) {
		XNPP_CORE_ASSERT(_stream.is_open() && !_stream.bad(), "Invalid stream");

		if (!_stream.is_open() || _stream.bad())
			return;

		_stream.clear();

		if (_canRead)
			_stream.seekg(static_cast<std::streamoff>(value), std::ios::beg);
		if (_canWrite)
			_stream.seekp(static_cast<std::streamoff>(value), std::ios::beg);
	}

	int64_t FileStream::Seek(int64_t offset, SeekOrigin origin) {
		XNPP_CORE_ASSERT(_stream.is_open() && !_stream.bad(), "Invalid stream");

		if (!_stream.is_open() || _stream.bad() || !_canSeek)
			return -1;

		_stream.clear();

		std::ios_base::seekdir dir = std::ios_base::beg;
		switch (origin) {
		case SeekOrigin::Begin:
			dir = std::ios_base::beg;
			break;
		case SeekOrigin::Current:
			dir = std::ios_base::cur;
			break;
		case SeekOrigin::End:
			dir = std::ios_base::end;
			break;
		default:
			return -1;
		}

		const auto cppOffset = static_cast<std::streamoff>(offset);

		if (_canRead)
			_stream.seekg(cppOffset, dir);
		if (_canWrite)
			_stream.seekp(cppOffset, dir);

		if (_stream.fail())
			return -1;

		return static_cast<int64_t>(_canRead ? _stream.tellg() : _stream.tellp());
	}

	void FileStream::SetLength(int64_t value) {
		XNPP_CORE_ASSERT(_stream.is_open() && _canWrite, "Stream is not open or not writable.");
		XNPP_CORE_ASSERT(value >= 0, "Length must be non-negative.");

		if (!_stream.is_open() || !_canWrite || value < 0)
			return;

		_stream.flush();
		std::error_code ec;
		std::filesystem::resize_file(_path, static_cast<std::uintmax_t>(value), ec);
		XNPP_CORE_ASSERT(!ec, std::format("Failed to resize file '{}': {}", _path.string(), ec.message()));

		if (Position() > value) {
			Position(value);
		}
	}

	int64_t FileStream::Read(std::span<uint8_t> buffer, int64_t offset, int64_t count) {
		XNPP_CORE_ASSERT(_stream.is_open() && _canRead && !_stream.bad(), "Invalid stream");

		if (!_stream.is_open() || !_canRead || _stream.bad())
			return -1;

		XNPP_CORE_ASSERT(offset >= 0 && count >= 0, "Offset and count must be non-negative.");
		XNPP_CORE_ASSERT(static_cast<size_t>(offset + count) <= buffer.size(), "Offset and count exceed buffer size.");

		if (buffer.empty() || count == 0 || offset < 0 || static_cast<size_t>(offset + count) > buffer.size())
			return 0;

		_stream.read(reinterpret_cast<char*>(buffer.data() + offset), static_cast<std::streamsize>(count));

		const auto bytesRead = _stream.gcount();

		if (_stream.bad())
			return -1;

		return static_cast<int64_t>(bytesRead);
	}

	int64_t FileStream::ReadByte() {
		XNPP_CORE_ASSERT(_stream.is_open() && _canRead && !_stream.bad(), "Invalid stream");

		if (!_stream.is_open() || !_canRead || _stream.bad())
			return -1;

		const int byteRead = _stream.get();

		if (byteRead == std::char_traits<char>::eof()) {
			return -1;
		}

		return static_cast<int64_t>(byteRead);
	}

	void FileStream::Write(std::span<const uint8_t> buffer, int64_t offset, int64_t count) {
		XNPP_CORE_ASSERT(_stream.is_open() && _canWrite && !_stream.bad(), "Invalid stream");

		if (!_stream.is_open() || !_canWrite || _stream.bad())
			return;

		XNPP_CORE_ASSERT(offset >= 0 && count >= 0, "Offset and count must be non-negative.");
		XNPP_CORE_ASSERT(static_cast<size_t>(offset + count) <= buffer.size(), "Offset and count exceed buffer size.");

		if (buffer.empty() || count <= 0 || offset < 0 || static_cast<size_t>(offset + count) > buffer.size())
			return;

		_stream.write(reinterpret_cast<const char*>(buffer.data() + offset), static_cast<std::streamsize>(count));
	}

	void FileStream::WriteByte(uint8_t value) {
		XNPP_CORE_ASSERT(_stream.is_open() && _canWrite && !_stream.bad(), "Invalid stream");

		if (!_stream.is_open() || !_canWrite || _stream.bad())
			return;

		_stream.put(static_cast<char>(value));
	}
}

//////////////////////////////////////////////////////////////////
// BINARY READER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BinaryReader::~BinaryReader() {
		if (_ownedStream) {
			_ownedStream->Close();
		}
		_stream = nullptr;
		_ownedStream = nullptr;
	}

	void BinaryReader::Close() {
		if (_ownedStream) {
			_ownedStream->Close();
		}

		_stream = nullptr;
		_ownedStream = nullptr;
	}

	int32_t BinaryReader::PeekChar() {
		if (!GetStream() || !GetStream()->CanSeek()) {
			return -1;
		}

		const auto origPos = GetStream()->Position();
		const auto ch = Read();

		GetStream()->Position(origPos);
		return ch;
	}

	int32_t BinaryReader::Read(bool twoBytesPerChar) {
		if (twoBytesPerChar) {
			FillBuffer(2);

			return static_cast<int32_t>(
				static_cast<uint32_t>(_auxBuffer[0]) |
				(static_cast<uint32_t>(_auxBuffer[1]) << 8)
				);
		}
		else {
			const auto b = GetStream()->ReadByte();

			XNPP_CORE_ASSERT(b != -1, "ReadByte() returned -1");

			if (b == -1) return -1;

			return static_cast<int32_t>(b);
		}
	}

	uint8_t BinaryReader::InternalReadByte() {
		const auto b = GetStream()->ReadByte();

		XNPP_CORE_ASSERT(b != -1, "ReadByte() returned -1");

		if (b == -1) return 0;

		return static_cast<uint8_t>(b);
	}

	char BinaryReader::ReadChar(bool twoBytes) {
		const auto value = Read(twoBytes);

		XNPP_CORE_ASSERT(value != -1, "Read() returned -1");

		if (value == -1) return 0;

		return static_cast<char>(value);
	}

	std::string BinaryReader::ReadString() {
		const auto stringLength = Read7BitEncodedInt();

		XNPP_CORE_ASSERT(stringLength >= 0, "Read7BitEncodedInt() returned a negative length for a string.");

		if (stringLength < 1) return {};

		std::string result(static_cast<size_t>(stringLength), '\0');

		auto bufferSpan = std::span{
			reinterpret_cast<uint8_t*>(result.data()),
			static_cast<size_t>(stringLength)
		};

		const auto bytesRead = GetStream()->ReadAtLeast(bufferSpan, stringLength);

		if (bytesRead < stringLength) {
			result.resize(static_cast<size_t>(std::max(int64_t(0), bytesRead)));
		}

		return result;
	}

	int32_t BinaryReader::Read(char* buffer, int32_t bufferLength, int32_t index, int32_t count) {
		if (index < 0) index = 0;
		if (count < 0) count = 0;

		if (bufferLength - index < count) {
			return -1;
		}

		return InternalReadChars(buffer + index, count);
	}

	int32_t BinaryReader::Read(char* buffer, int32_t bufferLength) {
		return InternalReadChars(buffer, bufferLength);
	}

	int32_t BinaryReader::InternalReadChars(char* buffer, int32_t bufferLength) {
		int32_t totalCharsRead = 0;
		std::vector<uint8_t> charBytes(MaxCharBytesSize);

		while (bufferLength > 0) {
			int32_t numBytes = std::min(bufferLength, MaxCharBytesSize);

			numBytes = static_cast<int32_t>(GetStream()->Read(std::span{ charBytes }.subspan(0, static_cast<size_t>(numBytes))));

			if (numBytes <= 0) {
				break;
			}

			const auto chars = reinterpret_cast<const char*>(charBytes.data());
			std::copy_n(chars, static_cast<size_t>(numBytes), buffer + totalCharsRead);

			bufferLength -= numBytes;
			totalCharsRead += numBytes;
		}

		return totalCharsRead;
	}

	std::vector<char> BinaryReader::ReadChars(int32_t count) {
		if (count <= 0) return {};

		std::vector<char> chars(static_cast<size_t>(count));
		const auto n = InternalReadChars(chars.data(), count);

		if (n != count) {
			chars.resize(static_cast<size_t>(std::max(0, n)));
		}

		return chars;
	}

	int32_t BinaryReader::Read(std::span<std::uint8_t> buffer) {
		return static_cast<int32_t>(GetStream()->Read(buffer));
	}

	std::vector<uint8_t> BinaryReader::ReadBytes(int32_t count) {
		if (count <= 0) return {};

		std::vector<uint8_t> result(static_cast<size_t>(count));
		const auto numRead = GetStream()->ReadAtLeast(std::span{ result }, count);

		if (static_cast<size_t>(numRead) != result.size()) {
			result.resize(static_cast<size_t>(std::max(int64_t(0), numRead)));
		}

		return result;
	}

	int32_t BinaryReader::Read7BitEncodedInt() {
		uint32_t result = 0;
		uint8_t byteReadJustNow = 0;
		constexpr int32_t MaxBytesWithoutOverflow = 4;

		for (int32_t shift = 0; shift < MaxBytesWithoutOverflow * 7; shift += 7) {
			byteReadJustNow = ReadByte();

			result |= static_cast<uint32_t>(byteReadJustNow & 0x7Fu) << shift;

			if (byteReadJustNow <= 0x7Fu) return static_cast<int32_t>(result);
		}

		byteReadJustNow = ReadByte();
		if (byteReadJustNow > 15u) return -1;

		result |= static_cast<uint32_t>(byteReadJustNow) << (MaxBytesWithoutOverflow * 7);
		return static_cast<int32_t>(result);
	}

	int64_t BinaryReader::Read7BitEncodedInt64() {
		uint64_t result = 0;
		uint8_t byteReadJustNow = 0;
		constexpr int32_t MaxBytesWithoutOverflow = 9;

		for (int32_t shift = 0; shift < MaxBytesWithoutOverflow * 7; shift += 7) {
			byteReadJustNow = ReadByte();

			result |= static_cast<uint64_t>(byteReadJustNow & 0x7Ful) << shift;

			if (byteReadJustNow <= 0x7Fu) return static_cast<int64_t>(result);
		}

		byteReadJustNow = ReadByte();

		if (byteReadJustNow > 1u) return -1;

		result |= static_cast<uint64_t>(byteReadJustNow) << (MaxBytesWithoutOverflow * 7);
		return static_cast<int64_t>(result);
	}

	void BinaryReader::FillBuffer(size_t numBytes) {
		if (numBytes == 0) return;

		_auxBuffer.resize(std::max(minBufferSize, numBytes));

		if (numBytes == 1) {
			const auto n = GetStream()->ReadByte();

			if (n == -1) return;

			_auxBuffer[0] = static_cast<uint8_t>(n);
			return;
		}

		size_t bytesRead = 0;
		do {
			const auto n = GetStream()->Read(std::span{ _auxBuffer }.subspan(bytesRead, numBytes - bytesRead));

			if (n <= 0) return;

			bytesRead += static_cast<size_t>(n);
		} while (bytesRead < numBytes);
	}

	int8_t BinaryReader::ReadSByte() {
		FillBuffer(1);

		return static_cast<int8_t>(_auxBuffer[0]);
	}

	double BinaryReader::ReadDouble() {
		const uint64_t tmpBuffer = ReadUInt64();
		return std::bit_cast<double>(tmpBuffer);
	}

	float BinaryReader::ReadSingle() {
		const uint32_t tmpBuffer = ReadUInt32();
		return std::bit_cast<float>(tmpBuffer);
	}

	uint64_t BinaryReader::ReadUInt64() {
		FillBuffer(8);

		const auto lo = static_cast<uint32_t>(
			static_cast<uint32_t>(_auxBuffer[0]) |
			(static_cast<uint32_t>(_auxBuffer[1]) << 8) |
			(static_cast<uint32_t>(_auxBuffer[2]) << 16) |
			(static_cast<uint32_t>(_auxBuffer[3]) << 24));
		const auto hi = static_cast<uint32_t>(
			static_cast<uint32_t>(_auxBuffer[4]) |
			(static_cast<uint32_t>(_auxBuffer[5]) << 8) |
			(static_cast<uint32_t>(_auxBuffer[6]) << 16) |
			(static_cast<uint32_t>(_auxBuffer[7]) << 24));

		return (static_cast<uint64_t>(hi) << 32) | lo;
	}

	uint32_t BinaryReader::ReadUInt32() {
		FillBuffer(4);

		return static_cast<uint32_t>(_auxBuffer[0]) |
			(static_cast<uint32_t>(_auxBuffer[1]) << 8) |
			(static_cast<uint32_t>(_auxBuffer[2]) << 16) |
			(static_cast<uint32_t>(_auxBuffer[3]) << 24);
	}

	uint16_t BinaryReader::ReadUInt16() {
		FillBuffer(2);

		return static_cast<uint16_t>(
			static_cast<uint32_t>(_auxBuffer[0]) |
			(static_cast<uint32_t>(_auxBuffer[1]) << 8)
			);
	}
}

//////////////////////////////////////////////////////////////////
// BINARY WRITER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BinaryWriter::~BinaryWriter() {
		if (_ownedStream) {
			_ownedStream->Flush();
			_ownedStream->Close();
		}
		_outStream = nullptr;
		_ownedStream = nullptr;
	}

	void BinaryWriter::Close() {
		if (_ownedStream) {
			_ownedStream->Flush();
			_ownedStream->Close();
		}

		_outStream = nullptr;
		_ownedStream = nullptr;
	}

	void BinaryWriter::Write(std::span<const uint8_t> buffer) {
		if (OutStream())
			OutStream()->Write(buffer);
	}

	void BinaryWriter::Write(uint8_t value) {
		Write(std::span{ &value, 1 });
	}

	void BinaryWriter::Write(char ch) {
		const auto b = static_cast<uint8_t>(ch);
		Write(std::span{ &b, 1 });
	}

	void BinaryWriter::Write(std::span<const char> chars) {
		if (chars.empty()) return;
		const auto bytes = reinterpret_cast<const uint8_t*>(chars.data());
		Write(std::span{ bytes, chars.size() });
	}

	void BinaryWriter::Write(bool value) {
		Write(static_cast<uint8_t>(value ? 1 : 0));
	}

	void BinaryWriter::Write(int8_t value) {
		Write(static_cast<uint8_t>(value));
	}

	void BinaryWriter::Write(uint16_t value) {
		uint8_t buffer[2];
		buffer[0] = static_cast<uint8_t>(value & 0xFF);
		buffer[1] = static_cast<uint8_t>((value >> 8) & 0xFF);
		Write(std::span<const uint8_t>{ buffer });
	}

	void BinaryWriter::Write(int16_t value) {
		Write(static_cast<uint16_t>(value));
	}

	void BinaryWriter::Write(uint32_t value) {
		uint8_t buffer[4];
		buffer[0] = static_cast<uint8_t>(value & 0xFF);
		buffer[1] = static_cast<uint8_t>((value >> 8) & 0xFF);
		buffer[2] = static_cast<uint8_t>((value >> 16) & 0xFF);
		buffer[3] = static_cast<uint8_t>((value >> 24) & 0xFF);
		Write(std::span<const uint8_t>{ buffer });
	}

	void BinaryWriter::Write(int32_t value) {
		Write(static_cast<uint32_t>(value));
	}

	void BinaryWriter::Write(uint64_t value) {
		uint8_t buffer[8];
		buffer[0] = static_cast<uint8_t>(value & 0xFF);
		buffer[1] = static_cast<uint8_t>((value >> 8) & 0xFF);
		buffer[2] = static_cast<uint8_t>((value >> 16) & 0xFF);
		buffer[3] = static_cast<uint8_t>((value >> 24) & 0xFF);
		buffer[4] = static_cast<uint8_t>((value >> 32) & 0xFF);
		buffer[5] = static_cast<uint8_t>((value >> 40) & 0xFF);
		buffer[6] = static_cast<uint8_t>((value >> 48) & 0xFF);
		buffer[7] = static_cast<uint8_t>((value >> 56) & 0xFF);
		Write(std::span<const uint8_t>{ buffer });
	}

	void BinaryWriter::Write(int64_t value) {
		Write(static_cast<uint64_t>(value));
	}

	void BinaryWriter::Write(float value) {
		Write(std::bit_cast<uint32_t>(value));
	}

	void BinaryWriter::Write(double value) {
		Write(std::bit_cast<uint64_t>(value));
	}

	void BinaryWriter::Write(std::string_view value) {
		Write7BitEncodedInt(static_cast<int32_t>(value.size()));

		if (!value.empty()) {
			const auto bytes = reinterpret_cast<const uint8_t*>(value.data());
			Write(std::span{ bytes, value.size() });
		}
	}

	void BinaryWriter::Write7BitEncodedInt(int32_t value) {
		auto uValue = static_cast<uint32_t>(value);
		while (uValue > 0x7Fu) {
			Write(static_cast<uint8_t>(uValue | ~0x7Fu));
			uValue >>= 7;
		}
		Write(static_cast<uint8_t>(uValue));
	}

	void BinaryWriter::Write7BitEncodedInt(int64_t value) {
		auto uValue = static_cast<uint64_t>(value);
		while (uValue > 0x7Fu) {
			Write(static_cast<uint8_t>(uValue | ~0x7Fu));
			uValue >>= 7;
		}
		Write(static_cast<uint8_t>(uValue));
	}
}
