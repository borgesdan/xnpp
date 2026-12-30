#pragma once

#include <functional>
#include <algorithm>
#include <any>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>
#include <Xna/CSharp/IO.hpp>
#include <Xna/CSharp/Type.hpp>
#include <Xna/Framework/Framework.hpp>
#include <Xna/Framework/Game/Game.hpp>
#include <Xna/Macros/Api.hpp>
#include <Xna/Macros/CoreAssert.hpp>

namespace Xna {
	class ContentReader;
	class ContentTypeReader;
	class ContentTypeReaderManager;

	// Normalizes path separators ('\' -> '/') for cross-platform (Linux/Windows) compatibility
	// and resolves redundant segments like '.' or '..' lexically.
	inline std::filesystem::path NormalizeAssetPath(std::filesystem::path const& path) {
		std::string s = path.string();
		std::replace(s.begin(), s.end(), '\\', '/');
		return std::filesystem::path(s).lexically_normal();
	}

	// Defines whether the asset should be returned as an std::shared_ptr<T> and cached.
	// By default, abstract classes (e.g., SoundEffect) are treated as std::shared_ptr<T>.
	// To migrate concrete classes in the future (e.g., Texture2D), simply specialize this struct:
	// template <> struct AssetTraits<Texture2D> { static constexpr bool IsReferenceAsset = true; using ReturnType = std::shared_ptr<Texture2D>; };
	template <typename T>
	struct AssetTraits {
		static constexpr bool IsReferenceAsset = std::is_abstract_v<T>;
		using ReturnType = std::conditional_t<IsReferenceAsset, std::shared_ptr<T>, T>;
	};

	template <typename T>
	using AssetReturn_t = typename AssetTraits<T>::ReturnType;

	template <typename T>
	static inline auto ReturnDefaultOrNull() {
		if constexpr (is_smart_pointer_v<T> || std::is_pointer_v<T>)
			return static_cast<T>(nullptr);
		else if constexpr (std::is_default_constructible_v<T>)
			return T();
		else if constexpr (std::is_constructible_v<T, std::nullptr_t>)
			return T(nullptr);
	}
}

//////////////////////////////////////////////////////////////////
// CONTENT MANAGER                                              //
//////////////////////////////////////////////////////////////////
namespace Xna {
	class XNPP_API ContentManager {
	public:
		ContentManager() = default;

		ContentManager(GameServiceContainer* serviceProvider, std::filesystem::path const& rootDirectory = "");
		virtual ~ContentManager() = default;

		GameServiceContainer* ServiceProvider() const;

		const std::filesystem::path& RootDirectory() const noexcept { return rootDirectory; }
		void RootDirectory(std::filesystem::path const& value);

		virtual void Unload() {
			loadedAssets.clear();
		}

		template <typename T>
		AssetReturn_t<T> Load(std::filesystem::path const& assetName, bool addCache = true, bool reloadFile = false) {
			XNPP_CORE_ASSERT(!assetName.empty(), "Asset name is empty.");
			XNPP_ENGINE_TRACE("Content Manager: Load asset '{0}'", assetName.string());

			const auto normalizedAssetName = NormalizeAssetPath(assetName);

			using ReturnT = AssetReturn_t<T>;
			constexpr bool isCachedType = AssetTraits<T>::IsReferenceAsset || is_shared_ptr<T>::value;

			if constexpr (isCachedType) {
				if (!reloadFile) {
					if (auto it = loadedAssets.find(normalizedAssetName); it != loadedAssets.end()) {
						return std::static_pointer_cast<typename UnwrapSmartPtr<ReturnT>::type>(it->second);
					}
				}
			}

			ReturnT asset = ReadAsset<ReturnT>(normalizedAssetName);

			if constexpr (isCachedType) {
				if (addCache && asset) {
					loadedAssets[normalizedAssetName] = asset;
				}
			}

			return asset;
		}

		[[nodiscard]] ContentTypeReaderManager* GetTypeReaderManager() noexcept { return readerManager.get(); }

	protected:
		template <typename T>
		T ReadAsset(std::filesystem::path const& assetName);

		std::unique_ptr<Stream> OpenStream(std::filesystem::path const& assetName);

	public:
		std::filesystem::path rootDirectory;
		std::filesystem::path fullRootDirectory;
		bool isRootDirectoryAbsolute{ false };
		GameServiceContainer* serviceProvider{ nullptr };
		std::vector<uint8_t> byteBuffer;
		std::shared_ptr<ContentTypeReaderManager> readerManager;

	private:
		std::unordered_map<std::filesystem::path, std::shared_ptr<void>> loadedAssets;
	};

	//////////////////////////////////////////////////////////////////
	// CONTENT READER                                               //
	//////////////////////////////////////////////////////////////////

	class XNPP_API ContentReader : public BinaryReader {
	public:
		[[nodiscard]] Xna::ContentManager* ContentManager() const noexcept { return contentManager; }
		[[nodiscard]] const std::filesystem::path& AssetName() const noexcept { return assetName; }

		template <typename T>
		[[nodiscard]] AssetReturn_t<T> ReadObject() {
			return ReadObjectInternal<AssetReturn_t<T>>(nullptr);
		}

		template <typename T>
		[[nodiscard]] AssetReturn_t<T> ReadObject(AssetReturn_t<T>& existingInstance) {
			return ReadObjectInternal<AssetReturn_t<T>>(&existingInstance);
		}

		template <typename T>
		[[nodiscard]] AssetReturn_t<T> ReadObject(ContentTypeReader& reader) {
			return ReadObjectInternal<AssetReturn_t<T>>(reader, nullptr);
		}

		template <typename T>
		[[nodiscard]] AssetReturn_t<T> ReadObject(ContentTypeReader& reader, AssetReturn_t<T>& existingInstance) {
			return ReadObjectInternal<AssetReturn_t<T>>(reader, &existingInstance);
		}

		template <typename T>
		[[nodiscard]] AssetReturn_t<T> ReadRawObject();

		template <typename T>
		[[nodiscard]] AssetReturn_t<T> ReadRawObject(AssetReturn_t<T>& existingInstance);

		template <typename T>
		[[nodiscard]] AssetReturn_t<T> ReadRawObject(ContentTypeReader& typeReader) {
			return InvokeReader<AssetReturn_t<T>>(typeReader, nullptr);
		}

		template <typename T>
		[[nodiscard]] AssetReturn_t<T> ReadRawObject(ContentTypeReader& typeReader, AssetReturn_t<T>& existingInstance) {
			return InvokeReader<AssetReturn_t<T>>(typeReader, &existingInstance);
		}

		template <typename T>
		[[nodiscard]] AssetReturn_t<T> ReadExternalReference() {
			const auto referenceName = ReadString();
			if (referenceName.empty()) {
				return ReturnDefaultOrNull<AssetReturn_t<T>>();
			}

			return contentManager->Load<T>(referenceName);
		}

		[[nodiscard]] Vector2 ReadVector2();
		[[nodiscard]] Vector3 ReadVector3();
		[[nodiscard]] Vector4 ReadVector4();
		[[nodiscard]] Matrix ReadMatrix();
		[[nodiscard]] Quaternion ReadQuaternion();
		[[nodiscard]] BoundingSphere ReadBoundingSphere();

		[[nodiscard]] Color ReadColor() {
			const auto value = ReadUInt32();
			return Color(value);
		}

		[[nodiscard]] float ReadSingle() {
			const auto int32 = ReadUInt32();
			return std::bit_cast<float>(int32);
		}

		[[nodiscard]] double ReadDouble() {
			const auto int64 = ReadUInt64();
			return std::bit_cast<double>(int64);
		}

		const std::vector<uint8_t>& ReadByteBuffer(size_t size);

		[[nodiscard]] static ContentReader Create(Xna::ContentManager* contentManager, std::unique_ptr<Stream> input, std::filesystem::path const& assetName);

		template <typename T>
		[[nodiscard]] T ReadAsset() {
			const auto sharedResourceCount = ReadHeader();
			T asset = ReadObject<T>();
			ReadSharedResources(sharedResourceCount);
			return asset;
		}

		template <typename T, typename FixupFunc>
		void ReadSharedResource(FixupFunc&& fixup) {
			const auto index = Read7BitEncodedInt();
			if (index == 0) {
				return;
			}

			const auto resourceIndex = static_cast<size_t>(index - 1);
			if (resourceIndex >= sharedResourceFixups.size()) {
				sharedResourceFixups.resize(resourceIndex + 1);
			}

			sharedResourceFixups[resourceIndex].emplace_back(
				[fn = std::forward<FixupFunc>(fixup)](std::any const& resource) {
					if (resource.has_value()) {
						fn(std::any_cast<AssetReturn_t<T>>(resource));
					}
				}
			);
		}

	private:
		ContentReader(Xna::ContentManager* contentManager, std::unique_ptr<Stream> input, std::filesystem::path const& assetName);
		static void PrepareStream(Stream* input, std::filesystem::path const& assetName);
		[[nodiscard]] int32_t ReadHeader();

		template <typename T>
		[[nodiscard]] T ReadObjectInternal(T* existingInstance);

		template <typename T>
		[[nodiscard]] T ReadObjectInternal(ContentTypeReader& typeReader, T* existingInstance);

		template <typename T>
		[[nodiscard]] T InvokeReader(ContentTypeReader& reader, T* existingInstance);

		void ReadSharedResources(int32_t sharedResourceCount);

	public:
		[[nodiscard]] std::filesystem::path GetPathToReference(std::filesystem::path const& referenceName) const;
		[[nodiscard]] std::filesystem::path GetAbsolutePathToReference(std::filesystem::path const& referenceName) const;

	private:
		Xna::ContentManager* contentManager{ nullptr };
		std::filesystem::path assetName;
		std::vector<ContentTypeReader*> typeReaders;
		std::vector<std::vector<std::function<void(std::any const&)>>> sharedResourceFixups;
		std::vector<std::any> sharedResources;
	};

}
//////////////////////////////////////////////////////////////////
// CONTENT TYPE READER                                          //
//////////////////////////////////////////////////////////////////
namespace Xna {

	class ContentTypeReader {
	public:
		virtual ~ContentTypeReader() = default;

		const Type& TargetType() const noexcept { return targetType; }

		virtual int32_t TypeVersion() const { return 0; }

		virtual bool CanDeserializeIntoExistingObject() const { return false; }

		virtual Type GetType() const {
			return Typeof<ContentTypeReader>();
		}

	protected:
		ContentTypeReader(Type const& type)
			: targetType(type), TargetIsValueType(type.IsValueType()) {}

		virtual void Initialize(ContentTypeReaderManager& manager) {}
		virtual std::any Read(ContentReader& input, std::any& existingInstance) = 0;

		const bool TargetIsValueType{ true };

	private:
		const Type targetType;

		friend class ContentReader;
		friend class ContentTypeReaderManager;
	};

	template <typename T>
	class ContentTypeReaderT : public ContentTypeReader {
	protected:
		// Unwraps std::shared_ptr<U> to register the Type of U in the XNB manifest
		ContentTypeReaderT()
			: ContentTypeReader(Typeof<typename UnwrapSmartPtr<T>::type>()) {}

		~ContentTypeReaderT() override = default;

		virtual std::any Read(ContentReader& input, std::any& existingInstance) override {
			T instance = ReturnDefaultOrNull<T>();

			if (existingInstance.has_value()) {
				XNPP_CORE_ASSERT(existingInstance.type() == typeid(T), "Wrong xnb type.");
				instance = std::any_cast<T>(existingInstance);
			}

			return Read(input, instance);
		}

		virtual T Read(ContentReader& input, T& existingInstance) = 0;

		virtual Type GetType() const override {
			return Typeof<ContentTypeReaderT<T>>();
		}

		friend class ContentReader;
		friend class ContentTypeReaderManager;
	};
}

//////////////////////////////////////////////////////////////////
// CONTENT TYPE READER MANAGER                                  //
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct CacheData {
		Type targetType;
		Type readerType;
		std::string name;
		ContentTypeReader* value{ nullptr };
	};

	class XNPP_API ContentTypeReaderManager {
	public:
		ContentTypeReaderManager() = default;

		void SetContentReader(ContentReader* reader) { _contentReader = reader; }

		ContentTypeReader* GetTypeReader(Type const& targetType) {
			return GetTypeReader(targetType, _contentReader);
		}

		std::vector<ContentTypeReader*> ReadTypeManifest(size_t typeCount, ContentReader* contentReader);

	private:
		ContentTypeReaderManager(ContentReader* reader) : _contentReader(reader) {}

		ContentTypeReader* GetTypeReader(
			std::string_view readerTypeName,
			ContentReader* contentReader,
			std::vector<ContentTypeReader*>& newTypeReaders);

		ContentTypeReader* GetTypeReader(Type const& targetType, ContentReader* contentReader);

		bool InstantiateTypeReader(std::string_view readerTypeName, ContentReader* contentReader,
			ContentTypeReader** reader);

		void AddTypeReader(std::string_view readerTypeName, ContentReader* contentReader,
			ContentTypeReader* reader);

		bool ContainsTypeReader(Type const& targetType);

		template <typename Predicate>
		CacheData* FindCache(Predicate pred) {
			auto it = std::find_if(typeReadersCache.begin(), typeReadersCache.end(), pred);
			return it != typeReadersCache.end() ? &*it : nullptr;
		}

	private:
		std::vector<CacheData> typeReadersCache;
		ContentReader* _contentReader{ nullptr };
	};
}

//////////////////////////////////////////////////////////////////
// TEMPLATE IMPLEMENTATIONS                                     //
//////////////////////////////////////////////////////////////////
namespace Xna {
	template <typename T>
	T ContentManager::ReadAsset(std::filesystem::path const& assetName) {
		auto input = OpenStream(assetName);
		auto contentReader = ContentReader::Create(this, std::move(input), assetName);
		return contentReader.ReadAsset<T>();
	}

	template <typename T>
	T ContentReader::ReadObjectInternal(T* existingInstance) {
		const auto num = Read7BitEncodedInt();

		if (num == 0) {
			return ReturnDefaultOrNull<T>();
		}

		const auto index = static_cast<size_t>(num - 1);
		if (index >= typeReaders.size()) {
			throw std::runtime_error("Bad Xnb");
		}

		auto* reader = typeReaders[index];
		return InvokeReader<T>(*reader, existingInstance);
	}

	template <typename T>
	T ContentReader::ReadObjectInternal(ContentTypeReader& typeReader, T* existingInstance) {
		return typeReader.TargetIsValueType
			? InvokeReader<T>(typeReader, existingInstance)
			: ReadObjectInternal<T>(existingInstance);
	}

	template <typename T>
	T ContentReader::InvokeReader(ContentTypeReader& reader, T* existingInstance) {
		if constexpr (std::is_same_v<T, std::any>) {
			std::any anyInstance = (existingInstance != nullptr) ? *existingInstance : std::any{};
			return reader.Read(*this, anyInstance);
		}
		else {
			auto* contentTypeReader = dynamic_cast<ContentTypeReaderT<T>*>(&reader);

			if (contentTypeReader != nullptr) {
				T instance = (existingInstance == nullptr) ? ReturnDefaultOrNull<T>() : *existingInstance;
				return contentTypeReader->Read(*this, instance);
			}
			else {
				auto anyInstance = (existingInstance != nullptr) ? std::any(*existingInstance) : std::any{};
				auto obj = reader.Read(*this, anyInstance);
				return std::any_cast<T>(obj);
			}
		}
	}

	template <typename T>
	AssetReturn_t<T> ContentReader::ReadRawObject() {
		auto* readerManager = contentManager->GetTypeReaderManager();
		auto* typeReader = readerManager->GetTypeReader(Typeof<T>());
		return InvokeReader<AssetReturn_t<T>>(*typeReader, nullptr);
	}

	template <typename T>
	AssetReturn_t<T> ContentReader::ReadRawObject(AssetReturn_t<T>& existingInstance) {
		auto* readerManager = contentManager->GetTypeReaderManager();
		auto* typeReader = readerManager->GetTypeReader(Typeof<T>());
		return InvokeReader<AssetReturn_t<T>>(*typeReader, &existingInstance);
	}
}

//////////////////////////////////////////////////////////////////
// TEMPLATE READERS                                             //
//////////////////////////////////////////////////////////////////
namespace Xna {
	template <typename T>
	struct ArrayReader : public ContentTypeReaderT<std::vector<T>> {
	protected:
		void Initialize(ContentTypeReaderManager& manager) override {
			elementReader = manager.GetTypeReader(Typeof<T>());
		}

		std::vector<T> Read(ContentReader& input, std::vector<T>& existingInstance) override {
			const auto length = input.ReadInt32();
			std::vector<T> objArray(static_cast<size_t>(length));

			for (size_t index = 0; index < static_cast<size_t>(length); ++index)
				objArray[index] = input.ReadObject<T>(*elementReader);

			return objArray;
		}

	private:
		ContentTypeReader* elementReader{ nullptr };
	};

	template <typename Key, typename Value>
	struct DictionaryReader : public ContentTypeReaderT<std::unordered_map<Key, Value>> {
	protected:
		void Initialize(ContentTypeReaderManager& manager) override {
			keyReader = manager.GetTypeReader(Typeof<Key>());
			valueReader = manager.GetTypeReader(Typeof<Value>());
		}

		inline std::unordered_map<Key, Value> Read(ContentReader& input, std::unordered_map<Key, Value>& existingInstance) override {
			auto capacity = input.ReadInt32();
			auto& dictionary = existingInstance;

			while (capacity-- > 0)
			{
				const auto key = input.ReadObject<Key>(*keyReader);
				const auto obj = input.ReadObject<Value>(*valueReader);
				dictionary.emplace(key, obj);
			}
			return dictionary;
		}

	private:
		ContentTypeReader* keyReader{ nullptr };
		ContentTypeReader* valueReader{ nullptr };
	};

	template <typename T>
	struct ListReader : public ContentTypeReaderT<std::vector<T>> {
	protected:
		void Initialize(ContentTypeReaderManager& manager) override {
			elementReader = manager.GetTypeReader(Typeof<T>());
		}

		std::vector<T> Read(ContentReader& input, std::vector<T>& existingInstance) override {
			auto num = input.ReadInt32();
			auto& objList = existingInstance;

			while (num-- > 0)
				objList.push_back(input.ReadObject<T>(*elementReader));

			return objList;
		}

	private:
		ContentTypeReader* elementReader{ nullptr };

	public:
		bool CanDeserializeIntoExistingObject() const override { return true; }
	};

	template <typename T>
	struct NullableReader : public ContentTypeReaderT<std::optional<T>> {
	protected:
		void Initialize(ContentTypeReaderManager& manager) override {
			underlyingTypeReader = manager.GetTypeReader(Typeof<T>());
		}

		std::optional<T> Read(ContentReader& input, std::optional<T>& existingInstance) override {
			if (!input.ReadBoolean())
				return std::nullopt;

			return input.ReadRawObject<T>(*underlyingTypeReader);
		}

	private:
		ContentTypeReader* underlyingTypeReader{ nullptr };
	};
}
