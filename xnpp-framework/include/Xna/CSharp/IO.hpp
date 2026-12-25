#pragma once

#include <cstdint>
#include <vector>
#include <fstream>
#include <span>
#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <memory>
#include <Xna/Macros/Api.hpp>
#include <Xna/Macros/CoreAssert.hpp>

//////////////////////////////////////////////////////////////////
// STREAM														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	// Provides seek reference points. To seek to the end of a stream, call stream.Seek(0, SeekOrigin::End).
	enum class SeekOrigin
	{
		// These constants match Win32's FILE_BEGIN, FILE_CURRENT, and FILE_END
		Begin = 0,
		Current = 1,
		End = 2,
	};

	struct XNPP_API Stream {
		virtual ~Stream() = default;

		virtual void Close() {}
		virtual void Flush() = 0;
		[[nodiscard]] virtual bool CanRead() const = 0;
		[[nodiscard]] virtual bool CanWrite() const = 0;
		[[nodiscard]] virtual bool CanSeek() const = 0;
		[[nodiscard]] virtual int64_t Length() const = 0;
		virtual void SetLength(int64_t value) = 0;
		[[nodiscard]] virtual int64_t Position() const = 0;
		virtual void Position(int64_t value) = 0;
		virtual int64_t Seek(int64_t offset, SeekOrigin origin) = 0;
		int64_t Read(std::span<uint8_t> buffer) { return Read(buffer, 0, static_cast<int64_t>(buffer.size())); }
		virtual int64_t Read(std::span<uint8_t> buffer, int64_t offset, int64_t count) = 0;
		virtual int64_t ReadByte();

		int64_t ReadExactly(std::span<uint8_t> buffer) {
			return ReadAtLeastCore(buffer, static_cast<int64_t>(buffer.size()));
		}

		int64_t ReadAtLeast(std::span<uint8_t> buffer, int64_t minimumBytes) {
			return ReadAtLeastCore(buffer, minimumBytes);
		}

		void Write(std::span<const uint8_t> buffer) { Write(buffer, 0, static_cast<int64_t>(buffer.size())); }
		virtual void Write(std::span<const uint8_t> buffer, int64_t offset, int64_t count) = 0;
		virtual void WriteByte(uint8_t value) = 0;

		int64_t ReadAtLeastCore(std::span<uint8_t> buffer, int64_t minimumBytes);
	};
}

//////////////////////////////////////////////////////////////////
// MEMORY STREAM												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class XNPP_API MemoryStream final : public Stream {
	public:
		~MemoryStream() override = default;

		MemoryStream() noexcept : MemoryStream(0) {}

		explicit MemoryStream(int64_t capacity);

		explicit MemoryStream(std::vector<uint8_t> buffer) noexcept
			: _buffer(std::move(buffer)), _origin(0), _position(0),
			_length(static_cast<int64_t>(_buffer.size())),
			_capacity(static_cast<int64_t>(_buffer.size())), _isOpen(true) {}

		constexpr void Flush() noexcept override {}

		void Close() noexcept override {
			_isOpen = false;
			_buffer.clear();
			_origin = 0;
			_position = 0;
			_length = 0;
			_capacity = 0;
		}

		[[nodiscard]] constexpr bool CanRead() const noexcept override { return _isOpen; }
		[[nodiscard]] constexpr bool CanSeek() const noexcept override { return _isOpen; }
		[[nodiscard]] constexpr bool CanWrite() const noexcept override { return _isOpen; }
		[[nodiscard]] constexpr int64_t Length() const noexcept override { return _length - _origin; }
		[[nodiscard]] constexpr int64_t Position() const noexcept override { return _position - _origin; }

		[[nodiscard]] std::vector<uint8_t>& GetBuffer() noexcept { return _buffer; }
		[[nodiscard]] constexpr int64_t Capacity() const noexcept { return _capacity - _origin; }

		void Position(int64_t value) noexcept override;
		void Capacity(int64_t value);
		int64_t Read(std::span<uint8_t> buffer, int64_t offset, int64_t count) override;
		int64_t ReadByte() override;
		int64_t Seek(int64_t offset, SeekOrigin loc) noexcept override;
		void SetLength(int64_t value) override;
		void Write(std::span<const uint8_t> buffer, int64_t offset, int64_t count) override;
		void WriteByte(uint8_t value) override;
		[[nodiscard]] std::vector<uint8_t> CloseAndMove();

	private:
		[[nodiscard]] bool EnsureCapacity(int64_t value);
		[[nodiscard]] int64_t SeekCore(int64_t offset, int64_t loc);

	public:
		std::vector<uint8_t> _buffer;
		int64_t _origin{ 0 };
		int64_t _position{ 0 };
		int64_t _length{ 0 };
		int64_t _capacity{ 0 };
		bool _isOpen{ false };
	};
}

//////////////////////////////////////////////////////////////////
// FILE STREAM													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	enum class FileMode
	{
		// Creates a new file. An exception is raised if the file already exists.
		CreateNew = 1,
		// Creates a new file. If the file already exists, it is overwritten.
		Create = 2,
		// Opens an existing file. An exception is raised if the file does not exist.
		Open = 3,
		// Opens the file if it exists. Otherwise, creates a new file.
		OpenOrCreate = 4,
		// Opens an existing file. Once opened, the file is truncated so that its
		// size is zero bytes. The calling process must open the file with at least
		// WRITE access. An exception is raised if the file does not exist.
		Truncate = 5,
		// Opens the file if it exists and seeks to the end. Otherwise,
		// creates a new file.
		Append = 6,
	};

	enum class FileAccess
	{
		Read = 1,
		Write = 2,
		ReadWrite = 3,
	};

	class XNPP_API FileStream final : public Stream {
	public:
		~FileStream() override = default;

		FileStream(std::filesystem::path const& path, FileMode mode);
		FileStream(std::filesystem::path const& path, FileMode mode, FileAccess access);

		void Flush() override { if (_stream.is_open()) _stream.flush(); }
		void Close() override { if (_stream.is_open()) _stream.close(); }

		[[nodiscard]] bool CanRead() const noexcept override;
		[[nodiscard]] bool CanWrite() const noexcept override;
		[[nodiscard]] bool CanSeek() const noexcept override;

		[[nodiscard]] int64_t Length() const override;
		[[nodiscard]] int64_t Position() const override;
		void Position(int64_t value) override;
		int64_t Seek(int64_t offset, SeekOrigin origin) override;

		void SetLength(int64_t value) override;
		int64_t Read(std::span<uint8_t> buffer, int64_t offset, int64_t count) override;
		int64_t ReadByte() override;

		void Write(std::span<const uint8_t> buffer, int64_t offset, int64_t count) override;
		void WriteByte(uint8_t value) override;

	private:
		mutable std::fstream _stream;
		std::filesystem::path _path;
		bool _canRead{ false };
		bool _canWrite{ false };
		bool _canSeek{ false };
	};

	//////////////////////////////////////////////////////////////////
	// BINARY READER												//
	//////////////////////////////////////////////////////////////////

	class XNPP_API BinaryReader {
	public:
		BinaryReader() = default;
				
		BinaryReader(const BinaryReader&) = delete;
		BinaryReader& operator=(const BinaryReader&) = delete;		
		BinaryReader(BinaryReader&&) noexcept = default;
		BinaryReader& operator=(BinaryReader&&) noexcept = default;

		// Observer constructor: Accepts a raw pointer.
		// The BinaryReader only reads. It does not close the stream and does not delete the pointer.
		explicit BinaryReader(Stream* stream) : _stream(stream) {}

		// Owning constructor: Requires transfer of ownership via std::move.
		// The BinaryReader takes ownership. It closes and deletes the stream upon destruction.
		explicit BinaryReader(std::unique_ptr<Stream> stream) : _ownedStream(std::move(stream)) {
			_stream = _ownedStream.get();
		}

		virtual ~BinaryReader();

		Stream* BaseStream() const { return GetStream(); }

		void BaseStream(std::unique_ptr<Stream> stream) {
			_ownedStream = std::move(stream);
			_stream = _ownedStream.get();
		}

		void BaseStream(Stream* stream) {
			_ownedStream = nullptr;
			_stream = stream;
		}

		virtual void Close();
		virtual int32_t PeekChar();
		virtual int32_t Read(bool twoBytesPerChar = false);
		virtual uint8_t ReadByte() { return InternalReadByte(); }
		virtual int8_t ReadSByte();
		virtual bool ReadBoolean() { return InternalReadByte() != 0; }
		virtual char ReadChar(bool twoBytesPerChar = false);
		virtual int16_t ReadInt16() { return static_cast<int16_t>(ReadUInt16()); }
		virtual uint16_t ReadUInt16();
		virtual int32_t ReadInt32() { return static_cast<int32_t>(ReadUInt32()); }
		virtual uint32_t ReadUInt32();
		virtual int64_t ReadInt64() { return static_cast<int64_t>(ReadUInt64()); }
		virtual uint64_t ReadUInt64();
		virtual float ReadSingle();
		virtual double ReadDouble();
		virtual std::string ReadString();
		virtual int32_t Read(char* buffer, int32_t bufferLength, int32_t index, int32_t count);
		virtual int32_t Read(char* buffer, int32_t bufferLength);
		virtual std::vector<char> ReadChars(int32_t count);
		virtual int32_t Read(std::span<uint8_t> buffer);
		virtual std::vector<uint8_t> ReadBytes(int32_t count);
		virtual void ReadExactly(std::span<uint8_t> buffer) { auto _ = GetStream()->ReadExactly(buffer); (void)_; }
		int32_t Read7BitEncodedInt();
		int64_t Read7BitEncodedInt64();
		virtual void FillBuffer(size_t numBytes);

	protected:
		virtual Stream* GetStream() const {
			if (_stream)
				return _stream;

			return _ownedStream.get();
		}
		uint8_t InternalReadByte();
		void InternalRead(std::span<std::uint8_t> buffer) { auto _ = GetStream()->ReadExactly(buffer); (void)_; }
		int32_t InternalReadChars(char* buffer, int32_t bufferLength);

	protected:
		size_t minBufferSize{ 16 };
		std::vector<uint8_t> _auxBuffer;
		static constexpr int MaxCharBytesSize = 128;

	private:
		Stream* _stream{ nullptr };	
		std::unique_ptr<Stream> _ownedStream{ nullptr };
	};

	//////////////////////////////////////////////////////////////////
	// BINARY WRITER												//
	//////////////////////////////////////////////////////////////////

	class XNPP_API BinaryWriter {
	public:
		BinaryWriter() = default;

		BinaryWriter(const BinaryWriter&) = delete;
		BinaryWriter& operator=(const BinaryWriter&) = delete;
		BinaryWriter(BinaryWriter&&) noexcept = default;
		BinaryWriter& operator=(BinaryWriter&&) noexcept = default;

		// Observer constructor: Does not take ownership of the stream
		explicit BinaryWriter(Stream* stream) : _outStream(stream) {}
		// Owning Constructor: Takes ownership and automatically closes the stream
		explicit BinaryWriter(std::unique_ptr<Stream> stream) : _ownedStream(std::move(stream)) {
			_outStream = _ownedStream.get();
		}

		virtual ~BinaryWriter();

		virtual void Close();
		virtual void Flush() { if (OutStream()) OutStream()->Flush(); }
		virtual int64_t Seek(int32_t offset, SeekOrigin origin) { return OutStream()->Seek(offset, origin); }

		virtual void Write(std::span<const uint8_t> buffer);
		virtual void Write(char ch);
		virtual void Write(std::span<const char> chars);
		virtual void Write(bool value);
		virtual void Write(uint8_t value);
		virtual void Write(int8_t value);
		virtual void Write(int16_t value);
		virtual void Write(uint16_t value);
		virtual void Write(int32_t value);
		virtual void Write(uint32_t value);
		virtual void Write(int64_t value);
		virtual void Write(uint64_t value);
		virtual void Write(float value);
		virtual void Write(double value);
		virtual void Write(std::string_view value);
		virtual void Write7BitEncodedInt(int32_t value);
		virtual void Write7BitEncodedInt(int64_t value);

		Stream* OutStream() const { return _outStream; }

		void OutStream(std::unique_ptr<Stream> outStream)
		{
			_ownedStream = std::move(outStream);
			_outStream = _ownedStream.get();
		}

		void OutStream(Stream* outStream)
		{
			_ownedStream = nullptr;
			_outStream = outStream;
		}

	private:
		Stream* _outStream{ nullptr };
		std::unique_ptr<Stream> _ownedStream{ nullptr };
	};
}
