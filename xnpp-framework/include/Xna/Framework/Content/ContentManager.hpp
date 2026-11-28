#pragma once

#include <algorithm>
#include <any>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>
#include <Xna/CSharp/Exception.hpp>
#include <Xna/CSharp/IO.hpp>
#include <Xna/CSharp/Type.hpp>
#include <Xna/Framework/Color.hpp>
#include <Xna/Framework/Game/GameServiceContainer.hpp>
#include <Xna/Framework/MathTypes.hpp>
#include <Xna/Macros/Api.hpp>
#include <Xna/Macros/CoreAssert.hpp>

namespace Xna {
	class ContentReader;
	class ContentTypeReader;
	class ContentTypeReaderManager;

	//////////////////////////////////////////////////////////////////
	// TYPE TRAITS & SMART POINTER HELPERS                          //
	//////////////////////////////////////////////////////////////////

	template <typename T> struct is_shared_ptr : std::false_type {};
	template <typename T> struct is_shared_ptr<std::shared_ptr<T>> : std::true_type {};
	template <typename T> struct is_weak_ptr : std::false_type {};
	template <typename T> struct is_weak_ptr<std::weak_ptr<T>> : std::true_type {};
	template <typename T> struct is_unique_ptr : std::false_type {};
	template <typename T> struct is_unique_ptr<std::unique_ptr<T>> : std::true_type {};

	template <typename T>
	static constexpr bool IsSmartPointer() noexcept {
		return is_shared_ptr<T>::value || is_unique_ptr<T>::value || is_weak_ptr<T>::value;
	}

	// Extrai o tipo base caso T seja std::shared_ptr<U> (usado para registrar CSharp::Typeof<U>())
	template <typename T>
	struct UnwrapSmartPtr {
		using type = T;
	};

	template <typename T>
	struct UnwrapSmartPtr<std::shared_ptr<T>> {
		using type = T;
	};

	// Define se o asset deve ser retornado como std::shared_ptr<T> e armazenado em cache.
	// Por padrão, classes abstratas (ex: SoundEffect) viram std::shared_ptr<T>.
	// Para migrar classes concretas no futuro (ex: Texture2D), basta especializar esta struct:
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
		if constexpr (IsSmartPointer<T>() || std::is_pointer_v<T>)
			return static_cast<T>(nullptr);
		else if constexpr (std::is_default_constructible_v<T>)
			return T();
		else if constexpr (std::is_constructible_v<T, std::nullptr_t>)
			return T(nullptr);
	}

	//////////////////////////////////////////////////////////////////
	// CONTENT MANAGER                                              //
	//////////////////////////////////////////////////////////////////

	class XNPP_API ContentManager {
	public:
		ContentManager(GameServiceContainer* serviceProvider, std::filesystem::path const& rootDirectory = "");
		virtual ~ContentManager() = default;

		GameServiceContainer* ServiceProvider() const;

		const std::filesystem::path& RootDirectory() const noexcept { return rootDirectory; }
		void RootDirectory(std::filesystem::path const& value);

		// Libera todas as referências em cache gerenciadas por este ContentManager
		virtual void Unload() {
			loadedAssets.clear();
		}

		// Carrega um asset processado pelo Content Pipeline com suporte a cache e tipos polimórficos
		template <typename T>
		AssetReturn_t<T> Load(std::filesystem::path const& assetName, bool addCache = true, bool reloadFile = false) {
			XNPP_CORE_ASSERT(!assetName.empty(), "Asset name is empty.");

			using ReturnT = AssetReturn_t<T>;
			constexpr bool isCachedType = AssetTraits<T>::IsReferenceAsset || is_shared_ptr<T>::value;

			if constexpr (isCachedType) {
				if (!reloadFile) {
					if (auto it = loadedAssets.find(assetName); it != loadedAssets.end()) {
						return std::static_pointer_cast<typename UnwrapSmartPtr<ReturnT>::type>(it->second);
					}
				}
			}

			ReturnT asset = ReadAsset<ReturnT>(assetName);

			if constexpr (isCachedType) {
				if (addCache && asset) {
					loadedAssets[assetName] = asset;
				}
			}

			return asset;
		}

		[[nodiscard]] ContentTypeReaderManager* GetTypeReaderManager() const noexcept { return readerManager.get(); }

	protected:
		template <typename T>
		T ReadAsset(std::filesystem::path const& assetName);

		XNPP_API std::unique_ptr<Stream> OpenStream(std::filesystem::path const& assetName);

	public:
		std::filesystem::path rootDirectory;
		std::filesystem::path fullRootDirectory;
		bool isRootDirectoryAbsolute{ false };
		GameServiceContainer* serviceProvider{ nullptr };
		std::vector<uint8_t> byteBuffer;
		std::unique_ptr<ContentTypeReaderManager> readerManager;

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
			return referenceName.empty() ? ReturnDefaultOrNull<AssetReturn_t<T>>() : contentManager->Load<T>(referenceName);
		}

		[[nodiscard]] Vector2 ReadVector2();
		[[nodiscard]] Vector3 ReadVector3();
		[[nodiscard]] Vector4 ReadVector4();
		[[nodiscard]] Matrix ReadMatrix();
		[[nodiscard]] Quaternion ReadQuaternion();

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

		//
		// Funções internas
		//

		[[nodiscard]] static ContentReader Create(Xna::ContentManager* contentManager, std::unique_ptr<Stream> input, std::filesystem::path const& assetName);

		template <typename T>
		[[nodiscard]] T ReadAsset() {
			const auto sharedResourceCount = ReadHeader();
			(void)sharedResourceCount;
			return ReadObject<T>();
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

	public:
		[[nodiscard]] std::filesystem::path GetPathToReference(std::filesystem::path const& referenceName) const;
		[[nodiscard]] std::filesystem::path GetAbsolutePathToReference(std::filesystem::path const& referenceName) const;

	private:
		Xna::ContentManager* contentManager{ nullptr };
		std::filesystem::path assetName;
		std::vector<ContentTypeReader*> typeReaders;
	};

	//////////////////////////////////////////////////////////////////
	// CONTENT TYPE READER                                          //
	//////////////////////////////////////////////////////////////////

	class ContentTypeReader {
	protected:
		ContentTypeReader(CSharp::Type const& type)
			: targetType(type), TargetIsValueType(type.IsValueType()) {}

		virtual void Initialize(ContentTypeReaderManager& manager) {}
		virtual std::any Read(ContentReader& input, std::any& existingInstance) = 0;

		const bool TargetIsValueType{ true };

	public:
		CSharp::Type TargetType() const { return targetType; }
		virtual int32_t TypeVersion() const { return 0; }
		virtual bool CanDeserializeIntoExistingObject() const { return false; }

		virtual CSharp::Type GetType() const {
			return CSharp::Typeof<ContentTypeReader>();
		}

		virtual ~ContentTypeReader() = default;

	private:
		const CSharp::Type targetType;

		friend class ContentReader;
		friend class ContentTypeReaderManager;
	};

	template <typename T>
	class ContentTypeReaderT : public ContentTypeReader {
	protected:
		// Desembrulha std::shared_ptr<U> para registrar o CSharp::Type de U no manifesto XNB
		ContentTypeReaderT()
			: ContentTypeReader(CSharp::Typeof<typename UnwrapSmartPtr<T>::type>()) {}

		~ContentTypeReaderT() override = default;

		virtual std::any Read(ContentReader& input, std::any& existingInstance) override {
			T instance = ReturnDefaultOrNull<T>();

			if (existingInstance.has_value()) {
				if (existingInstance.type() != typeid(T)) {
					throw CSharp::InvalidOperationException("BadXnbWrongType");
				}
				instance = std::any_cast<T>(existingInstance);
			}

			return Read(input, instance);
		}

		virtual T Read(ContentReader& input, T& existingInstance) = 0;

		virtual CSharp::Type GetType() const override {
			return CSharp::Typeof<ContentTypeReaderT<T>>();
		}

		friend class ContentReader;
		friend class ContentTypeReaderManager;
	};

	//////////////////////////////////////////////////////////////////
	// CONTENT TYPE READER MANAGER                                  //
	//////////////////////////////////////////////////////////////////

	struct CacheData {
		CSharp::Type targetType;
		CSharp::Type readerType;
		std::string name;
		ContentTypeReader* value{ nullptr };
	};

	class XNPP_API ContentTypeReaderManager {
	public:
		ContentTypeReaderManager() = default;

		void SetContentReader(ContentReader* reader) { _contentReader = reader; }

		ContentTypeReader* GetTypeReader(CSharp::Type const& targetType) {
			return GetTypeReader(targetType, _contentReader);
		}

		std::vector<ContentTypeReader*> ReadTypeManifest(size_t typeCount, ContentReader* contentReader);

	private:
		ContentTypeReaderManager(ContentReader* reader) : _contentReader(reader) {}

		ContentTypeReader* GetTypeReader(
			std::string_view readerTypeName,
			ContentReader* contentReader,
			std::vector<ContentTypeReader*>& newTypeReaders);

		ContentTypeReader* GetTypeReader(CSharp::Type const& targetType, ContentReader* contentReader);

		bool InstantiateTypeReader(std::string_view readerTypeName, ContentReader* contentReader,
			ContentTypeReader** reader);

		void AddTypeReader(std::string_view readerTypeName, ContentReader* contentReader,
			ContentTypeReader* reader);

		bool ContainsTypeReader(CSharp::Type const& targetType);

		template <typename Predicate>
		CacheData* FindCache(Predicate pred) {
			auto it = std::find_if(typeReadersCache.begin(), typeReadersCache.end(), pred);
			return it != typeReadersCache.end() ? &*it : nullptr;
		}

	private:
		std::vector<CacheData> typeReadersCache;
		ContentReader* _contentReader{ nullptr };
	};

	//////////////////////////////////////////////////////////////////
	// TEMPLATE IMPLEMENTATIONS                                     //
	//////////////////////////////////////////////////////////////////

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
			throw CSharp::InvalidOperationException("Bad Xnb");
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

	template <typename T>
	AssetReturn_t<T> ContentReader::ReadRawObject() {
		auto* readerManager = contentManager->GetTypeReaderManager();
		auto* typeReader = readerManager->GetTypeReader(CSharp::Typeof<T>());
		return InvokeReader<AssetReturn_t<T>>(*typeReader, nullptr);
	}

	template <typename T>
	AssetReturn_t<T> ContentReader::ReadRawObject(AssetReturn_t<T>& existingInstance) {
		auto* readerManager = contentManager->GetTypeReaderManager();
		auto* typeReader = readerManager->GetTypeReader(CSharp::Typeof<T>());
		return InvokeReader<AssetReturn_t<T>>(*typeReader, &existingInstance);
	}
}