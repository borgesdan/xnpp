#include "DefaultReaders.hpp"
#include "Graphics/BgfxGraphics.hpp"
#include "Graphics/Impls.hpp"
#include "MaAudioEngine.hpp"
#include "pch.hpp"
#include "TitleContainer.hpp"
#include "TitleLocation.hpp"
#include <Xna/Framework/Audio/Audio.hpp>
#include <Xna/Framework/Content/Content.hpp>
#include <Xna/Framework/Graphics/Graphics.hpp>
#include <Xna/Internal/App.hpp>
#include <Xna/Macros/CoreAssert.hpp>

//////////////////////////////////////////////////////////////////
// CONTENT MANAGER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	ContentManager::ContentManager(GameServiceContainer* serviceProvider, std::filesystem::path const& rootDirectory) {
		RootDirectory(rootDirectory);
		this->serviceProvider = serviceProvider;
		this->readerManager = std::make_shared<ContentTypeReaderManager>();
	}

	GameServiceContainer* ContentManager::ServiceProvider() const {
		return serviceProvider;
	}

	void ContentManager::RootDirectory(std::filesystem::path const& value) {
		rootDirectory = NormalizeAssetPath(value);
		fullRootDirectory = rootDirectory;
		isRootDirectoryAbsolute = TitleContainer::IsPathAbsolute(rootDirectory);

		// Fixed: previously the condition was inverted (!isRootDirectoryAbsolute)
		if (!isRootDirectoryAbsolute)
			return;

		fullRootDirectory = TitleLocation::Path() / rootDirectory;
	}

	std::unique_ptr<Stream> ContentManager::OpenStream(std::filesystem::path const& assetName) {
		auto asset = NormalizeAssetPath(assetName);

		// Preserve dots in asset names such as "Sprites/hero.v2" instead of overwriting with replace_extension
		if (asset.extension() != ".xnb") {
			asset += ".xnb";
		}

		auto path = fullRootDirectory / asset;
		auto cleanPath = TitleContainer::GetCleanPath(path);

		if (isRootDirectoryAbsolute)
		{
			auto stream = new FileStream(cleanPath, FileMode::Open);
			return std::unique_ptr<FileStream>(stream);
		}

		return TitleContainer::OpenStream(cleanPath);
	}
}

//////////////////////////////////////////////////////////////////
// CONTENT READER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	static constexpr uint8_t PlatformLabel = static_cast<uint8_t>('w');
	static constexpr uint16_t XnbVersion = 5;
	static constexpr uint16_t XnbCompressedVersion = 32773;
	static constexpr uint16_t XnbVersionProfileMask = 32512;
	static constexpr int32_t XnbVersionProfileShift = 8;
	static constexpr int32_t XnbPrologueSize = 10;
	static constexpr int32_t XnbCompressedPrologueSize = 14;

	ContentReader::ContentReader(Xna::ContentManager* contentManager, std::unique_ptr<Stream> input, std::filesystem::path const& assetName)
		: BinaryReader(std::move(input)),
		contentManager(contentManager),
		assetName(NormalizeAssetPath(assetName)) {}

	ContentReader ContentReader::Create(Xna::ContentManager* contentManager, std::unique_ptr<Stream> input, std::filesystem::path const& assetName) {
		PrepareStream(input.get(), assetName);

		return ContentReader(contentManager, std::move(input), assetName);
	}

	void ContentReader::PrepareStream(Stream* input, std::filesystem::path const& assetName) {
		XNPP_CORE_ASSERT(input->CanSeek(), "Invalid cannot seek.");

		auto binaryReader = BinaryReader(input);

		const auto x = binaryReader.ReadByte() == 88;
		const auto n = binaryReader.ReadByte() == 78;
		const auto b = binaryReader.ReadByte() == 66;

		XNPP_CORE_ASSERT(x && n && b, "Invalid XNB file.");

		int32_t num1 = 0;
		const auto w = binaryReader.ReadByte() == PlatformLabel;

		XNPP_CORE_ASSERT(w, "Invalid XNB file.");

		num1 = binaryReader.ReadUInt16();

		// Descartado
		auto graphicsProfile = (num1 & XnbVersionProfileMask) >> XnbVersionProfileShift;
		(void)graphicsProfile;
		bool compress = false;

		switch (num1 & -32513)
		{
		case XnbVersion:
			break;
		case XnbCompressedVersion:
			compress = true;
			break;
		default:
			XNPP_CORE_ASSERT(false, "Invalid XNB file.");
			break;
		}

		auto num2 = binaryReader.ReadInt32();

		const auto inLen = input->Length();
		const auto inPos = input->Position();

		XNPP_CORE_ASSERT(!(static_cast<int64_t>(num2 - XnbPrologueSize) > (inLen - inPos)), "Invalid XNB file.");

		if (!compress)
			return;

		auto compressedTodo = num2 - XnbCompressedPrologueSize;
		auto decompressedTodo = binaryReader.ReadInt32();
		(void)compressedTodo;
		(void)decompressedTodo;

		XNPP_CORE_ASSERT(false, "Decompress Stream is not supported.");
		// TODO:
		// stream = DecompressStream(input, compressedTodo, decompressedTodo);
	}

	int32_t ContentReader::ReadHeader() {
		const auto encodedInt = Read7BitEncodedInt();
		auto typeReaderManager = contentManager->GetTypeReaderManager();
		typeReaders = typeReaderManager->ReadTypeManifest(encodedInt, this);

		const auto length = Read7BitEncodedInt();

		if (length > 0) {
			// TODO: há algo a fazer?
		}

		return length;
	}

	const std::vector<uint8_t>& ContentReader::ReadByteBuffer(size_t size) {
		auto& buffer = contentManager->byteBuffer;

		if (buffer.size() < size)
			buffer.resize(size);

		int32_t num{ 0 };

		for (size_t index = 0; index < size; index += num)
		{
			auto span = std::span{ buffer }.subspan(index, size - index);

			num = Read(span);

			XNPP_CORE_ASSERT(num != 0, "Bad xnb file. ReadByteBuffer failed.");
		}

		return buffer;
	}

	Vector2 ContentReader::ReadVector2() {
		Vector2 vector2;
		vector2.X = ReadSingle();
		vector2.Y = ReadSingle();
		return vector2;
	}

	Vector3 ContentReader::ReadVector3() {
		Vector3 vector3;
		vector3.X = ReadSingle();
		vector3.Y = ReadSingle();
		vector3.Z = ReadSingle();
		return vector3;
	}

	Vector4 ContentReader::ReadVector4() {
		Vector4 vector4;
		vector4.X = ReadSingle();
		vector4.Y = ReadSingle();
		vector4.Z = ReadSingle();
		vector4.W = ReadSingle();
		return vector4;
	}

	Matrix ContentReader::ReadMatrix() {
		Matrix matrix;
		matrix.M11 = ReadSingle();
		matrix.M12 = ReadSingle();
		matrix.M13 = ReadSingle();
		matrix.M14 = ReadSingle();
		matrix.M21 = ReadSingle();
		matrix.M22 = ReadSingle();
		matrix.M23 = ReadSingle();
		matrix.M24 = ReadSingle();
		matrix.M31 = ReadSingle();
		matrix.M32 = ReadSingle();
		matrix.M33 = ReadSingle();
		matrix.M34 = ReadSingle();
		matrix.M41 = ReadSingle();
		matrix.M42 = ReadSingle();
		matrix.M43 = ReadSingle();
		matrix.M44 = ReadSingle();
		return matrix;
	}

	Quaternion ContentReader::ReadQuaternion() {
		Quaternion quaternion;
		quaternion.X = ReadSingle();
		quaternion.Y = ReadSingle();
		quaternion.Z = ReadSingle();
		quaternion.W = ReadSingle();
		return quaternion;
	}

	BoundingSphere ContentReader::ReadBoundingSphere() {
		BoundingSphere sphere;
		sphere.Center = ReadVector3();
		sphere.Radius = ReadSingle();

		return sphere;
	}

	std::filesystem::path ContentReader::GetPathToReference(std::filesystem::path const& referenceName) const {
		const auto pAsset = NormalizeAssetPath(assetName);
		const auto pRef = NormalizeAssetPath(referenceName);

		const auto result = pAsset.parent_path() / pRef;

		return NormalizeAssetPath(result);
	}

	std::filesystem::path ContentReader::GetAbsolutePathToReference(std::filesystem::path const& referenceName) const {
		auto reference = GetPathToReference(referenceName);

		// Note: If fullRootDirectory is already absolute (or already contains TitleLocation::Path()),
		// std::filesystem::path::operator/ discards the left operand when the right is absolute.
		// Verify if TitleLocation::Path() returns a file path (requiring remove_filename()) or a directory path.
		reference = contentManager->fullRootDirectory / reference;

		if (!TitleContainer::IsPathAbsolute(reference)) {
			auto location = TitleLocation::Path();
			location.remove_filename();
			reference = location / reference;
		}

		return TitleContainer::GetCleanPath(NormalizeAssetPath(reference));
	}

	void ContentReader::ReadSharedResources(int32_t sharedResourceCount) {
		if (sharedResourceCount <= 0) {
			return;
		}

		const auto count = static_cast<size_t>(sharedResourceCount);
		sharedResources.resize(count);

		if (sharedResourceFixups.size() < count) {
			sharedResourceFixups.resize(count);
		}

		for (size_t i = 0; i < count; ++i) {
			const auto num = Read7BitEncodedInt();
			if (num != 0) {
				const auto readerIndex = static_cast<size_t>(num - 1);
				if (readerIndex >= typeReaders.size()) {
					XNPP_ENGINE_ERROR("Bad xnb");
					return;
				}

				std::any emptyInstance;
				sharedResources[i] = typeReaders[readerIndex]->Read(*this, emptyInstance);
			}

			for (auto& fixup : sharedResourceFixups[i]) {
				if (fixup) {
					fixup(sharedResources[i]);
				}
			}
		}

		sharedResourceFixups.clear();
		sharedResources.clear();
	}
}

//////////////////////////////////////////////////////////////////
// CONTENT TYPE READER MANAGER									//
//////////////////////////////////////////////////////////////////
namespace Xna {
	std::vector<ContentTypeReader*> ContentTypeReaderManager::ReadTypeManifest(size_t typeCount, ContentReader* contentReader)
	{
		auto contentTypeReaderArray = std::vector<ContentTypeReader*>(typeCount);
		auto newTypeReader = std::vector<ContentTypeReader*>();

		for (size_t index = 0; index < typeCount; ++index) {
			const auto name = contentReader->ReadString();
			auto typeReader = GetTypeReader(name, contentReader, newTypeReader);

			const auto version = contentReader->ReadInt32();

			XNPP_CORE_ASSERT(version == typeReader->TypeVersion(), "Bad xnb type version.");

			contentTypeReaderArray[index] = typeReader;
		}

		if (!newTypeReader.empty()) {
			auto manager = ContentTypeReaderManager(contentReader);

			for (auto& contentTypeReader : newTypeReader)
				contentTypeReader->Initialize(manager);
		}

		return contentTypeReaderArray;
	}

	ContentTypeReader* ContentTypeReaderManager::GetTypeReader(
		std::string_view readerTypeName, ContentReader* contentReader,
		std::vector<ContentTypeReader*>& newTypeReaders)
	{
		auto cache = FindCache([readerTypeName](CacheData& d) {
			return d.name == readerTypeName;
			});

		if (cache)
			return cache->value;

		ContentTypeReader* reader = nullptr;

		if (!InstantiateTypeReader(readerTypeName, contentReader, &reader))
			return reader;

		AddTypeReader(readerTypeName, contentReader, reader);

		newTypeReaders.push_back(reader);

		return reader;
	}

	bool ContentTypeReaderManager::InstantiateTypeReader(
		std::string_view readerTypeName, ContentReader* contentReader,
		ContentTypeReader** reader) {

		auto type = Type::GetType(readerTypeName);

		XNPP_CORE_ASSERT(type, "TypeReader type not founded.");

		auto cache = FindCache([&](CacheData& d) {
			return d.readerType == *type;
			});

		if (cache)
		{
			cache->name = readerTypeName;
			*reader = cache->value;
			return false;
		}

		// TODO: verificar posse/liberação de memória em ContentTypeReaderActivator::CreateInstance
		*reader = App::GetContentTypeReaderActivator().CreateInstance(*type);

		XNPP_CORE_ASSERT(*reader, "ContentTypeReaderActivator::CreateInstance return a null ContentReader");

		return true;
	}

	void ContentTypeReaderManager::AddTypeReader(
		std::string_view readerTypeName,
		ContentReader* contentReader,
		ContentTypeReader* reader) {

		const auto targetType = reader->TargetType();

		if (targetType != Type::Empty()) {
			auto cache = FindCache([&](const CacheData& s) {
				return s.targetType == targetType;
				});

			// Registro duplicado
			if (cache) return;
		}

		CacheData cache;
		cache.name = readerTypeName;
		cache.targetType = targetType;
		cache.readerType = reader->GetType();
		cache.value = reader;

		typeReadersCache.push_back(std::move(cache));
	}

	ContentTypeReader* ContentTypeReaderManager::GetTypeReader(Type const& targetType, ContentReader* contentReader) {

		auto cache = FindCache([&](CacheData& d) {
			return d.targetType == targetType;
			});

		if (!cache) {
			auto& activator = App::GetContentTypeReaderActivator();
			auto& registries = activator.GetRegistries();

			for (const auto& reg : registries) {
				if (reg->TargetType() == targetType) {
					return reg.get();
				}
			}

			XNPP_CORE_ASSERT(false, "TypeReader not registered");
		}

		return cache->value;
	}

	bool ContentTypeReaderManager::ContainsTypeReader(Type const& targetType) {
		auto cache = FindCache([&](CacheData& d) {
			return d.targetType == targetType;
			});

		return cache != nullptr;
	}
}

//////////////////////////////////////////////////////////////////
// DEFAULT CONTENT READERS										//
//////////////////////////////////////////////////////////////////
namespace Xna {
	namespace {
		static GraphicsDevice* GetGraphicsDeviceFromService(ContentReader& input) {
			auto iGraphicsDevice = input.ContentManager()->ServiceProvider()->GetService<IGraphicsDeviceService>();
			auto graphicsDevice = iGraphicsDevice->GraphicsDevice();

			XNPP_CORE_ASSERT(graphicsDevice, "Graphics device is null.");

			return graphicsDevice;
		}
	}

	BoundingBox BoundingBoxReader::Read(ContentReader& input, BoundingBox& existingInstance) {
		BoundingBox boundingBox;
		boundingBox.Min = input.ReadVector3();
		boundingBox.Max = input.ReadVector3();
		return boundingBox;
	}

	BoundingSphere BoundingSphereReader::Read(ContentReader& input, BoundingSphere& existingInstance) {
		BoundingSphere boundingSphere;
		boundingSphere.Center = input.ReadVector3();
		boundingSphere.Radius = input.ReadSingle();
		return boundingSphere;
	}

	Curve CurveReader::Read(ContentReader& input, Curve& existingInstance) {
		Curve curve = existingInstance;
		curve.PreLoop = static_cast<CurveLoopType>(input.ReadInt32());
		curve.PostLoop = static_cast<CurveLoopType>(input.ReadInt32());
		const auto num1 = input.ReadInt32();

		for (size_t index = 0; index < static_cast<size_t>(num1); ++index) {
			const auto position = input.ReadSingle();
			const auto num2 = input.ReadSingle();
			const auto tangentIn = input.ReadSingle();
			const auto tangentOut = input.ReadSingle();
			CurveContinuity continuity = static_cast<CurveContinuity>(input.ReadInt32());
			curve.Keys.Add(CurveKey(position, num2, tangentIn, tangentOut, continuity));
		}
		return curve;
	}

	Plane PlaneReader::Read(ContentReader& input, Plane& existingInstance) {
		Plane plane;
		plane.Normal = input.ReadVector3();
		plane.D = input.ReadSingle();
		return plane;
	}

	Point PointReader::Read(ContentReader& input, Point& existingInstance) {
		Point point;
		point.X = input.ReadInt32();
		point.Y = input.ReadInt32();
		return point;
	}

	Ray RayReader::Read(ContentReader& input, Ray& existingInstance) {
		Ray ray;
		ray.Position = input.ReadVector3();
		ray.Direction = input.ReadVector3();
		return ray;
	}

	Rectangle RectangleReader::Read(ContentReader& input, Rectangle& existingInstance) {
		Rectangle rectangle;
		rectangle.X = input.ReadInt32();
		rectangle.Y = input.ReadInt32();
		rectangle.Width = input.ReadInt32();
		rectangle.Height = input.ReadInt32();
		return rectangle;
	}

	Song SongReader::Read(ContentReader& input, Song& existingInstance) {
		const auto referenceName = input.ReadString();
		const auto absolutePathToReference = input.GetAbsolutePathToReference(referenceName);
		const auto duration = input.ReadObject<int32_t>();

		return Song(absolutePathToReference, duration);
	}

	SoundEffect SoundEffectReader::Read(ContentReader& input, SoundEffect& existingInstance) {
		const auto count1 = input.ReadInt32();
		const auto format = input.ReadBytes(count1);
		const auto count2 = input.ReadInt32();
		const auto data = input.ReadBytes(count2);
		const auto loopStart = input.ReadInt32();
		const auto loopLength = input.ReadInt32();
		const auto num = input.ReadInt32();

		return SoundEffect(
			format,
			data,
			loopStart,
			loopLength,
			TimeSpan::FromMilliseconds(static_cast<double>(num))
		);
	}

	Texture2D Texture2DReader::Read(ContentReader& input, Texture2D& existingInstance) {
		SurfaceFormat format = static_cast<SurfaceFormat>(input.ReadInt32());
		const auto width = input.ReadInt32();
		const auto height = input.ReadInt32();
		const auto num1 = input.ReadInt32();

		auto graphicsDevice = GetGraphicsDeviceFromService(input);

		auto texture2D = Texture2D(*graphicsDevice, width, height, num1 > 1, format);

		for (size_t level = 0; level < static_cast<size_t>(num1); ++level)
		{
			const auto num2 = input.ReadInt32();
			const auto& data = input.ReadByteBuffer(num2);

			auto span = std::span{ data };

			texture2D.SetData(level, nullptr, span, 0, num2);
		}

		return texture2D;
	}

	SpriteFont SpriteFontReader::Read(ContentReader& input, SpriteFont& existingInstance) {
		auto texture = input.ReadObject<Texture2D>();
		auto glyphs = input.ReadObject<std::vector<Rectangle>>();
		auto cropping = input.ReadObject<std::vector<Rectangle>>();
		auto charMap = input.ReadObject<std::vector<uint32_t>>();
		const auto lineSpacing = input.ReadInt32();
		const auto spacing = input.ReadSingle();
		auto kerning = input.ReadObject<std::vector<Vector3>>();
		std::optional<char32_t> defaultCharacter = std::nullopt;

		if (input.ReadBoolean())
			defaultCharacter = static_cast<char32_t>(input.ReadUInt32()); // input.ReadChar

		std::vector<char32_t> chars(charMap.size());

		for (size_t i = 0; i < charMap.size(); ++i)
			chars[i] = static_cast<char32_t>(charMap[i]);

		return SpriteFont(texture, glyphs, cropping, chars, lineSpacing, spacing, kerning, defaultCharacter);
	}

	Model ModelReader::Read(ContentReader& input, Model& /*existingInstance*/) {
		auto modelImpl = std::make_shared<Model::Impl>();
		modelImpl->m_graphicsDevice = GetGraphicsDeviceFromService(input);

		// 1. Ler ossos (nomes e matrizes locais)
		const uint32_t boneCount = input.ReadUInt32();
		modelImpl->m_bones.reserve(boneCount);

		for (uint32_t i = 0; i < boneCount; ++i) {
			auto boneImpl = std::make_shared<ModelBone::Impl>();
			boneImpl->m_index = static_cast<int32_t>(i);
			boneImpl->m_name = input.ReadObject<std::string>();
			boneImpl->m_transform = input.ReadMatrix();
			modelImpl->m_bones.emplace_back(std::move(boneImpl));
		}

		// 2. Reconstruir hierarquia Parent / Children
		auto readBoneRef = [&]() -> ModelBone {
			const uint32_t index = (boneCount < 255) ? input.ReadByte() : input.ReadUInt32();
			return (index == 0) ? ModelBone{} : modelImpl->m_bones[index - 1];
			};

		for (uint32_t i = 0; i < boneCount; ++i) {
			auto boneImpl = modelImpl->m_bones[i].GetImpl();
			ModelBone parent = readBoneRef();
			if (parent.IsValid()) {
				boneImpl->m_parent = parent.GetImpl();
			}

			const uint32_t childCount = input.ReadUInt32();
			boneImpl->m_children.reserve(childCount);
			for (uint32_t c = 0; c < childCount; ++c) {
				boneImpl->m_children.push_back(readBoneRef());
			}
		}

		// 3. Ler Meshes e MeshParts
		const uint32_t meshCount = input.ReadUInt32();
		modelImpl->m_meshes.reserve(meshCount);

		for (uint32_t m = 0; m < meshCount; ++m) {
			auto meshImpl = std::make_shared<ModelMesh::Impl>();
			meshImpl->m_graphicsDevice = modelImpl->m_graphicsDevice;
			meshImpl->m_name = input.ReadObject<std::string>();
			meshImpl->m_parentBone = readBoneRef();
			meshImpl->m_boundingSphere = input.ReadBoundingSphere();
			meshImpl->m_tag = input.ReadObject<std::any>();

			const uint32_t partCount = input.ReadUInt32();
			meshImpl->m_meshParts.reserve(partCount);

			for (uint32_t p = 0; p < partCount; ++p) {
				auto partImpl = std::make_shared<ModelMeshPart::Impl>();
				partImpl->m_graphicsDevice = modelImpl->m_graphicsDevice;
				partImpl->m_vertexOffset = input.ReadInt32();
				partImpl->m_numVertices = input.ReadInt32();
				partImpl->m_startIndex = input.ReadInt32();
				partImpl->m_primitiveCount = input.ReadInt32();
				partImpl->m_tag = input.ReadObject<std::any>();

				// Recursos compartilhados lidos ao final do bloco de recursos do .xnb
				input.ReadSharedResource<VertexBuffer>([partImpl](VertexBuffer vb) {
					partImpl->m_vertexBuffer = std::move(vb);
					});
				input.ReadSharedResource<IndexBuffer>([partImpl](IndexBuffer ib) {
					partImpl->m_indexBuffer = std::move(ib);
					});
				input.ReadSharedResource<Effect>([partImpl, meshImpl](Effect eff) {
					partImpl->m_effect = std::move(eff);
					meshImpl->RebuildEffectsList();
					});

				meshImpl->m_meshParts.emplace_back(std::move(partImpl));
			}

			meshImpl->RebuildEffectsList();
			modelImpl->m_meshes.emplace_back(std::move(meshImpl));
		}

		modelImpl->m_root = readBoneRef();
		modelImpl->m_tag = input.ReadObject<std::any>();

		return Model(std::move(modelImpl));
	}

	VertexDeclaration VertexDeclarationReader::Read(ContentReader& input, VertexDeclaration& /*existingInstance*/) {
		const uint32_t vertexStride = input.ReadUInt32();
		const uint32_t elementCount = input.ReadUInt32();

		std::vector<VertexElement> elements;
		elements.reserve(elementCount);

		for (uint32_t i = 0; i < elementCount; ++i) {
			const int32_t offset = input.ReadInt32();
			const auto format = static_cast<VertexElementFormat>(input.ReadInt32());
			const auto usage = static_cast<VertexElementUsage>(input.ReadInt32());
			const int32_t usageIndex = input.ReadInt32();

			elements.emplace_back(offset, format, usage, usageIndex);
		}

		return VertexDeclaration(vertexStride, std::move(elements));
	}

	VertexBuffer VertexBufferReader::Read(ContentReader& input, VertexBuffer& /*existingInstance*/) {
		auto device = GetGraphicsDeviceFromService(input);

		const auto declaration = input.ReadRawObject<VertexDeclaration>();
		const uint32_t vertexCount = input.ReadUInt32();
		const size_t stride = declaration.VertexStride();
		const size_t byteSize = static_cast<size_t>(vertexCount) * stride;

		const auto& bytes = input.ReadByteBuffer(byteSize);

		VertexBuffer vb(*device, declaration, vertexCount, BufferUsage::WriteOnly);

		vb.SetData<uint8_t>(0, std::span<const uint8_t>(bytes.data(), byteSize), 0, vertexCount, stride);		

		return vb;
	}

	IndexBuffer IndexBufferReader::Read(ContentReader& input, IndexBuffer& /*existingInstance*/) {
		auto device = GetGraphicsDeviceFromService(input);

		const bool is16Bit = input.ReadBoolean();
		const uint32_t dataSize = input.ReadUInt32();

		const IndexElementSize elementSize = is16Bit
			? IndexElementSize::SixteenBits
			: IndexElementSize::ThirtyTwoBits;

		const size_t bytesPerIndex = is16Bit ? sizeof(uint16_t) : sizeof(uint32_t);
		const size_t indexCount = static_cast<size_t>(dataSize) / bytesPerIndex;

		const auto& bytes = input.ReadByteBuffer(dataSize);

		IndexBuffer ib(*device, elementSize, indexCount, BufferUsage::WriteOnly);

		ib.SetData<uint8_t>(0, std::span<const uint8_t>(bytes.data(), dataSize), 0, dataSize);

		return ib;
	}

	Effect BasicEffectReader::Read(ContentReader& input, Effect& /*existingInstance*/) {
		auto device = GetGraphicsDeviceFromService(input);

		// Ordem oficial de serialização do BasicEffectReader no XNA 4.0:
		Texture2D texture = input.ReadExternalReference<Texture2D>();
		const Vector3 diffuseColor = input.ReadVector3();
		const Vector3 emissiveColor = input.ReadVector3();
		const Vector3 specularColor = input.ReadVector3();
		const float specularPower = input.ReadSingle();
		const float alpha = input.ReadSingle();
		const bool vertexColorEnabled = input.ReadBoolean();

		BasicEffect effect(*device);

		if (!texture.IsDisposed()) {
			effect.TextureEnabled(true);
			effect.Texture(texture);
		}

		effect.DiffuseColor(diffuseColor);
		effect.EmissiveColor(emissiveColor);
		effect.SpecularColor(specularColor);
		effect.SpecularPower(specularPower);
		effect.Alpha(alpha);
		effect.VertexColorEnabled(vertexColorEnabled);

		return effect;
	}

	Effect EffectMaterialReader::Read(ContentReader& input, Effect& /*existingInstance*/) {
		auto device = GetGraphicsDeviceFromService(input);

		// Mesma ordem gravada pelo EffectMaterialWriter:
		const std::string effectName = input.ReadString();
		Texture2D texture = input.ReadExternalReference<Texture2D>();
		const float billboardWidth = input.ReadSingle();
		const float billboardHeight = input.ReadSingle();
		const float windAmount = input.ReadSingle();

		std::shared_ptr<EffectMaterial> effectHolder;

		if (effectName == "Billboard") {
			auto vs = GetPlatformShaderByte("engine/shaders", "vs_billboard");
			auto fs = GetPlatformShaderByte("engine/shaders", "fs_billboard");
			if (!vs.empty() && !fs.empty()) {
				effectHolder = std::make_shared<EffectMaterial>(*device, effectName, vs, fs);
			}
			else {
				effectHolder = std::make_shared<EffectMaterial>(*device, effectName);
			}
		}
		else {
			effectHolder = std::make_shared<EffectMaterial>(*device, effectName);
		}

		if (!texture.IsDisposed()) {
			effectHolder->Texture(texture);
		}
		effectHolder->BillboardWidth(billboardWidth);
		effectHolder->BillboardHeight(billboardHeight);
		effectHolder->WindAmount(windAmount);

		return *effectHolder;
	}

	Effect SkinnedEffectReader::Read(ContentReader& input, Effect& /*existingInstance*/) {
		auto device = GetGraphicsDeviceFromService(input);

		// Mesma ordem gravada pelo SkinnedMaterialWriter:
		Texture2D texture = input.ReadExternalReference<Texture2D>();
		const Vector3 diffuseColor = input.ReadVector3();
		const Vector3 emissiveColor = input.ReadVector3();
		const Vector3 specularColor = input.ReadVector3();
		const float specularPower = input.ReadSingle();
		const float alpha = input.ReadSingle();
		const int32_t weightsPerVertex = input.ReadInt32();

		SkinnedEffect effect(*device);

		if (!texture.IsDisposed()) {
			effect.Texture(texture);
		}

		effect.DiffuseColor(diffuseColor);
		effect.EmissiveColor(emissiveColor);
		effect.SpecularColor(specularColor);
		effect.SpecularPower(specularPower);
		effect.Alpha(alpha);
		effect.WeightsPerVertex(weightsPerVertex);

		return effect;
	}

	SkinningData SkinningDataReader::Read(ContentReader& input, SkinningData& /*existingInstance*/) {
		// 1. AnimationClips
		const uint32_t clipCount = input.ReadUInt32();
		std::map<std::string, AnimationClip> animationClips;

		for (uint32_t c = 0; c < clipCount; ++c) {
			std::string clipName = input.ReadObject<std::string>();
			const int64_t durationTicks = input.ReadInt64();

			const uint32_t keyframeCount = input.ReadUInt32();
			std::vector<Keyframe> keyframes;
			keyframes.reserve(keyframeCount);

			for (uint32_t k = 0; k < keyframeCount; ++k) {
				const int32_t bone = input.ReadInt32();
				const int64_t timeTicks = input.ReadInt64();
				const Matrix transform = input.ReadMatrix();
				keyframes.emplace_back(bone, timeTicks, transform);
			}

			animationClips.emplace(
				std::move(clipName),
				AnimationClip(durationTicks, std::move(keyframes)));
		}

		// 2. BindPose
		const uint32_t bindPoseCount = input.ReadUInt32();
		std::vector<Matrix> bindPose;
		bindPose.reserve(bindPoseCount);
		for (uint32_t i = 0; i < bindPoseCount; ++i) {
			bindPose.push_back(input.ReadMatrix());
		}

		// 3. InverseBindPose
		const uint32_t invBindPoseCount = input.ReadUInt32();
		std::vector<Matrix> inverseBindPose;
		inverseBindPose.reserve(invBindPoseCount);
		for (uint32_t i = 0; i < invBindPoseCount; ++i) {
			inverseBindPose.push_back(input.ReadMatrix());
		}

		// 4. SkeletonHierarchy
		const uint32_t hierarchyCount = input.ReadUInt32();
		std::vector<int32_t> skeletonHierarchy;
		skeletonHierarchy.reserve(hierarchyCount);
		for (uint32_t i = 0; i < hierarchyCount; ++i) {
			skeletonHierarchy.push_back(input.ReadInt32());
		}

		return SkinningData(
			std::move(animationClips),
			std::move(bindPose),
			std::move(inverseBindPose),
			std::move(skeletonHierarchy));
	}
}
