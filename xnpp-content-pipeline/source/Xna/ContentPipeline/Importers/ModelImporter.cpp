#include "Xna/ContentPipeline/Graphics/AnimationContent.hpp"
#include "Xna/ContentPipeline/Graphics/MeshHelper.hpp"
#include "Xna/ContentPipeline/Importers/ModelImporter.hpp"
#include <algorithm>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <fstream>
#include <set>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace Xna::Pipeline {
	namespace {
		Quaternion ToXnaQuaternion(const aiQuaternion& q) noexcept {
			return Quaternion(q.x, q.y, q.z, q.w);
		}

		// Assimp usa matrizes column-major; XNA usa matrizes row-major (transposta).
		Matrix ToXnaMatrix(const aiMatrix4x4& m) noexcept {
			return Matrix(
				m.a1, m.b1, m.c1, m.d1,
				m.a2, m.b2, m.c2, m.d2,
				m.a3, m.b3, m.c3, m.d3,
				m.a4, m.b4, m.c4, m.d4
			);
		}

		Vector3 ToXnaVector3(const aiVector3D& v) noexcept {
			return Vector3(v.x, v.y, v.z);
		}

		Vector3 ToXnaColor3(const aiColor3D& c) noexcept {
			return Vector3(c.r, c.g, c.b);
		}

		// Constrói o mapa nome -> índice seguindo a mesma pré-ordem de MeshHelper::FlattenSkeleton
		void BuildBoneIndexMap(
			const aiNode* node,
			const std::unordered_set<std::string>& boneNames,
			bool insideSkeleton,
			std::unordered_map<std::string, uint8_t>& outMap) {

			const std::string name = node->mName.C_Str();
			const bool isBone = boneNames.contains(name);

			if (isBone) {
				if (!outMap.contains(name) && outMap.size() < 255) {
					outMap[name] = static_cast<uint8_t>(outMap.size());
				}
				insideSkeleton = true;
			}

			for (unsigned int i = 0; i < node->mNumChildren; ++i) {
				BuildBoneIndexMap(node->mChildren[i], boneNames, insideSkeleton, outMap);
			}
		}

		void AddBoneWeight(VertexContent::BoneWeightData& data, uint8_t boneIndex, float weight) {
			if (weight <= 0.0f) {
				return;
			}

			// Procura slot vazio primeiro
			for (int i = 0; i < 4; ++i) {
				if (data.Weights[i] == 0.0f) {
					data.Indices[i] = boneIndex;
					data.Weights[i] = weight;
					return;
				}
			}

			// Se os 4 slots já estiverem cheios, substitui o menor peso
			int minIdx = 0;
			for (int i = 1; i < 4; ++i) {
				if (data.Weights[i] < data.Weights[minIdx]) {
					minIdx = i;
				}
			}
			if (weight > data.Weights[minIdx]) {
				data.Indices[minIdx] = boneIndex;
				data.Weights[minIdx] = weight;
			}
		}

		void NormalizeBoneWeights(std::vector<VertexContent::BoneWeightData>& weights) {
			for (auto& bw : weights) {
				const float sum = bw.Weights[0] + bw.Weights[1] + bw.Weights[2] + bw.Weights[3];
				if (sum > 0.0f) {
					const float inv = 1.0f / sum;
					for (int i = 0; i < 4; ++i) {
						bw.Weights[i] *= inv;
					}
				}
				else {
					bw.Indices[0] = 0;
					bw.Weights[0] = 1.0f;
				}
			}
		}

		Vector3 SampleVectorKey(const aiVectorKey* keys, unsigned int count, double time) {
			if (count == 0) return Vector3::Zero();
			if (count == 1 || time <= keys[0].mTime) return ToXnaVector3(keys[0].mValue);
			if (time >= keys[count - 1].mTime) return ToXnaVector3(keys[count - 1].mValue);

			for (unsigned int i = 0; i + 1 < count; ++i) {
				if (time < keys[i + 1].mTime) {
					const double span = keys[i + 1].mTime - keys[i].mTime;
					const float t = (span > 0.0) ? static_cast<float>((time - keys[i].mTime) / span) : 0.0f;
					return Vector3::Lerp(ToXnaVector3(keys[i].mValue), ToXnaVector3(keys[i + 1].mValue), t);
				}
			}
			return ToXnaVector3(keys[count - 1].mValue);
		}

		Quaternion SampleQuatKey(const aiQuatKey* keys, unsigned int count, double time) {
			if (count == 0) return Quaternion::Identity();
			if (count == 1 || time <= keys[0].mTime) return ToXnaQuaternion(keys[0].mValue);
			if (time >= keys[count - 1].mTime) return ToXnaQuaternion(keys[count - 1].mValue);

			for (unsigned int i = 0; i + 1 < count; ++i) {
				if (time < keys[i + 1].mTime) {
					const double span = keys[i + 1].mTime - keys[i].mTime;
					const float t = (span > 0.0) ? static_cast<float>((time - keys[i].mTime) / span) : 0.0f;
					return Quaternion::Slerp(ToXnaQuaternion(keys[i].mValue), ToXnaQuaternion(keys[i + 1].mValue), t);
				}
			}
			return ToXnaQuaternion(keys[count - 1].mValue);
		}

		AnimationContentDictionary ExtractAnimations(const aiScene* scene) {
			AnimationContentDictionary result;
			constexpr double XnaTicksPerSecond = 10'000'000.0;

			for (unsigned int a = 0; a < scene->mNumAnimations; ++a) {
				const aiAnimation* srcAnim = scene->mAnimations[a];
				const double ticksPerSecond = (srcAnim->mTicksPerSecond != 0.0) ? srcAnim->mTicksPerSecond : 25.0;

				auto anim = std::make_shared<AnimationContent>();
				anim->Name = srcAnim->mName.length > 0
					? srcAnim->mName.C_Str()
					: ("Take_" + std::to_string(a));
				anim->DurationTicks = static_cast<int64_t>((srcAnim->mDuration / ticksPerSecond) * XnaTicksPerSecond);

				for (unsigned int c = 0; c < srcAnim->mNumChannels; ++c) {
					const aiNodeAnim* channel = srcAnim->mChannels[c];
					const std::string boneName = channel->mNodeName.C_Str();

					// Reúne todos os instantes únicos de posição, rotação e escala
					std::set<double> keyTimes;
					for (unsigned int i = 0; i < channel->mNumPositionKeys; ++i) keyTimes.insert(channel->mPositionKeys[i].mTime);
					for (unsigned int i = 0; i < channel->mNumRotationKeys; ++i) keyTimes.insert(channel->mRotationKeys[i].mTime);
					for (unsigned int i = 0; i < channel->mNumScalingKeys; ++i) keyTimes.insert(channel->mScalingKeys[i].mTime);

					AnimationChannel outChannel;
					outChannel.reserve(keyTimes.size());

					for (double t : keyTimes) {
						const Vector3 pos = SampleVectorKey(channel->mPositionKeys, channel->mNumPositionKeys, t);
						const Quaternion rot = SampleQuatKey(channel->mRotationKeys, channel->mNumRotationKeys, t);
						const Vector3 scale = SampleVectorKey(channel->mScalingKeys, channel->mNumScalingKeys, t);

						const Matrix transform =
							Matrix::CreateScale(scale) *
							Matrix::CreateFromQuaternion(rot) *
							Matrix::CreateTranslation(pos);

						const int64_t timeTicks = static_cast<int64_t>((t / ticksPerSecond) * XnaTicksPerSecond);
						outChannel.emplace_back(timeTicks, transform);
					}

					anim->Channels[boneName] = std::move(outChannel);
				}

				result[anim->Name] = std::move(anim);
			}

			return result;
		}		

		std::filesystem::path ExtractEmbeddedTexture(
			const aiTexture* embedded,
			const std::string& baseName,
			const std::filesystem::path& outputDir) {

			std::filesystem::create_directories(outputDir);

			// Caso 1: imagem comprimida (PNG, JPG, etc.)
			if (embedded->mHeight == 0) {
				std::string ext = embedded->achFormatHint[0] != '\0'
					? std::string(".") + embedded->achFormatHint
					: ".png";

				std::filesystem::path outPath = outputDir / (baseName + ext);
				std::ofstream out(outPath, std::ios::binary);
				if (!out.is_open()) {
					throw std::runtime_error("Failed to create embedded texture file: " + outPath.string());
				}

				out.write(
					reinterpret_cast<const char*>(embedded->pcData),
					static_cast<std::streamsize>(embedded->mWidth)
				);

				return outPath.lexically_normal();
			}

			// Caso 2: pixels brutos (BGRA), salvos como TGA 32-bit sem compressão
			std::filesystem::path outPath = outputDir / (baseName + ".tga");
			std::ofstream out(outPath, std::ios::binary);
			if (!out.is_open()) {
				throw std::runtime_error("Failed to create embedded texture file: " + outPath.string());
			}

			const uint16_t width = static_cast<uint16_t>(embedded->mWidth);
			const uint16_t height = static_cast<uint16_t>(embedded->mHeight);

			uint8_t header[18] = {};
			header[2] = 2; // Uncompressed true-color
			header[12] = static_cast<uint8_t>(width & 0xFF);
			header[13] = static_cast<uint8_t>((width >> 8) & 0xFF);
			header[14] = static_cast<uint8_t>(height & 0xFF);
			header[15] = static_cast<uint8_t>((height >> 8) & 0xFF);
			header[16] = 32;   // 32 bpp (BGRA)
			header[17] = 0x28; // Top-left origin + 8-bit alpha

			out.write(reinterpret_cast<const char*>(header), sizeof(header));
			out.write(
				reinterpret_cast<const char*>(embedded->pcData),
				static_cast<std::streamsize>(embedded->mWidth) * embedded->mHeight * sizeof(aiTexel)
			);

			return outPath.lexically_normal();
		}

		const aiTexture* FindEmbeddedTexture(const aiScene* scene, const char* texPathStr) {
			if (!scene || !texPathStr || texPathStr[0] == '\0') {
				return nullptr;
			}

			// 1. Tenta a busca nativa do Assimp (resolve "*0" e caminhos exatos)
			if (const aiTexture* tex = scene->GetEmbeddedTexture(texPathStr)) {
				return tex;
			}

			// 2. Fallback: compara apenas o nome do arquivo (ignora o "../../../../home/app/...")
			const std::string targetName = std::filesystem::path(texPathStr).filename().string();
			if (targetName.empty()) {
				return nullptr;
			}

			for (unsigned int i = 0; i < scene->mNumTextures; ++i) {
				const aiTexture* tex = scene->mTextures[i];
				const std::string embeddedName = std::filesystem::path(tex->mFilename.C_Str()).filename().string();
				if (embeddedName == targetName) {
					return tex;
				}
			}

			return nullptr;
		}


		std::shared_ptr<BasicMaterialContent> ConvertMaterial(
			const aiScene* scene,
			const aiMaterial* aiMat,
			const std::filesystem::path& modelDir,
			const std::filesystem::path& modelStem,
			const std::filesystem::path& embeddedDir,
			const ContentIdentity& identity,
			std::unordered_map<const aiTexture*, std::filesystem::path>& extractedCache) {

			auto mat = std::make_shared<BasicMaterialContent>();
			mat->Identity = identity;

			aiString matName;
			if (aiMat->Get(AI_MATKEY_NAME, matName) == AI_SUCCESS) {
				mat->Name = matName.C_Str();
			}

			aiColor3D diffuse(1.0f, 1.0f, 1.0f);
			if (aiMat->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse) == AI_SUCCESS) {
				mat->DiffuseColor = ToXnaColor3(diffuse);
			}

			aiColor3D emissive(0.0f, 0.0f, 0.0f);
			if (aiMat->Get(AI_MATKEY_COLOR_EMISSIVE, emissive) == AI_SUCCESS) {
				mat->EmissiveColor = ToXnaColor3(emissive);
			}

			aiColor3D specular(0.0f, 0.0f, 0.0f);
			if (aiMat->Get(AI_MATKEY_COLOR_SPECULAR, specular) == AI_SUCCESS) {
				mat->SpecularColor = ToXnaColor3(specular);
			}

			float shininess = 16.0f;
			if (aiMat->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS && shininess > 0.0f) {
				mat->SpecularPower = shininess;
			}

			float opacity = 1.0f;
			if (aiMat->Get(AI_MATKEY_OPACITY, opacity) == AI_SUCCESS) {
				mat->Alpha = opacity;
			}

			aiString texPath;
			const bool hasTex =
				aiMat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS ||
				aiMat->GetTexture(aiTextureType_BASE_COLOR, 0, &texPath) == AI_SUCCESS;

			if (hasTex && texPath.length > 0) {
				std::filesystem::path resolved;

				if (const aiTexture* embedded = FindEmbeddedTexture(scene, texPath.C_Str())) {
					if (auto it = extractedCache.find(embedded); it != extractedCache.end()) {
						resolved = it->second;
					}
					else {
						const std::string baseName =
							modelStem.string() + "_tex" + std::to_string(extractedCache.size());
						resolved = ExtractEmbeddedTexture(embedded, baseName, embeddedDir);
						extractedCache.emplace(embedded, resolved);
					}
				}
				else {
					std::filesystem::path relTex(texPath.C_Str());
					resolved = relTex.is_absolute() ? relTex : (modelDir / relTex);

					if (!std::filesystem::exists(resolved)) {
						const std::filesystem::path byName = modelDir / relTex.filename();
						if (std::filesystem::exists(byName)) {
							resolved = byName;
						}
					}

					resolved = resolved.lexically_normal();
				}

				if (!resolved.empty()) {
					mat->Texture(ExternalReference<TextureContent>(resolved));
				}
			}

			return mat;
		}

		void CollectBoneNames(const aiScene* scene, std::unordered_set<std::string>& boneNames) {
			for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
				const aiMesh* mesh = scene->mMeshes[m];
				for (unsigned int b = 0; b < mesh->mNumBones; ++b) {
					boneNames.insert(mesh->mBones[b]->mName.C_Str());
				}
			}
		}

		std::shared_ptr<NodeContent> ConvertNode(
			const aiNode* aiNodePtr,
			const aiScene* scene,
			const std::vector<std::shared_ptr<BasicMaterialContent>>& materials,
			const std::unordered_set<std::string>& boneNames,
			const std::unordered_map<std::string, uint8_t>& boneIndexMap,
			const ContentIdentity& identity,
			NodeContent* parent) {

			const std::string nodeName = aiNodePtr->mName.C_Str();
			std::shared_ptr<NodeContent> node;

			if (aiNodePtr->mNumMeshes > 0) {
				auto meshNode = std::make_shared<MeshContent>();

				for (unsigned int i = 0; i < aiNodePtr->mNumMeshes; ++i) {
					const aiMesh* srcMesh = scene->mMeshes[aiNodePtr->mMeshes[i]];
					auto geom = std::make_shared<GeometryContent>();
					geom->Parent = meshNode.get();
					geom->Identity = identity;
					geom->Name = srcMesh->mName.C_Str();

					if (srcMesh->mMaterialIndex < materials.size()) {
						geom->Material = materials[srcMesh->mMaterialIndex];
						if (srcMesh->HasVertexColors(0)) {
							materials[srcMesh->mMaterialIndex]->VertexColorEnabled = true;
						}
					}

					const int32_t basePosOffset = static_cast<int32_t>(meshNode->Positions.size());
					meshNode->Positions.reserve(meshNode->Positions.size() + srcMesh->mNumVertices);

					geom->Vertices.Positions.reserve(srcMesh->mNumVertices);
					geom->Vertices.PositionIndices.reserve(srcMesh->mNumVertices);

					if (srcMesh->HasNormals()) {
						geom->Vertices.Normals.reserve(srcMesh->mNumVertices);
					}
					if (srcMesh->HasTextureCoords(0)) {
						geom->Vertices.TextureCoordinates.reserve(srcMesh->mNumVertices);
					}
					if (srcMesh->HasVertexColors(0)) {
						geom->Vertices.Colors.reserve(srcMesh->mNumVertices);
					}

					for (unsigned int v = 0; v < srcMesh->mNumVertices; ++v) {
						const Vector3 pos = ToXnaVector3(srcMesh->mVertices[v]);
						meshNode->Positions.push_back(pos);
						geom->Vertices.Positions.push_back(pos);
						geom->Vertices.PositionIndices.push_back(basePosOffset + static_cast<int32_t>(v));

						if (srcMesh->HasNormals()) {
							geom->Vertices.Normals.push_back(ToXnaVector3(srcMesh->mNormals[v]));
						}
						if (srcMesh->HasTextureCoords(0)) {
							geom->Vertices.TextureCoordinates.emplace_back(
								srcMesh->mTextureCoords[0][v].x,
								srcMesh->mTextureCoords[0][v].y
							);
						}
						if (srcMesh->HasVertexColors(0)) {
							const aiColor4D& c = srcMesh->mColors[0][v];
							geom->Vertices.Colors.emplace_back(c.r, c.g, c.b, c.a);
						}
					}

					geom->Indices.reserve(static_cast<size_t>(srcMesh->mNumFaces) * 3);
					for (unsigned int f = 0; f < srcMesh->mNumFaces; ++f) {
						const aiFace& face = srcMesh->mFaces[f];
						if (face.mNumIndices == 3) {
							geom->Indices.push_back(static_cast<int32_t>(face.mIndices[0]));
							geom->Indices.push_back(static_cast<int32_t>(face.mIndices[1]));
							geom->Indices.push_back(static_cast<int32_t>(face.mIndices[2]));
						}
					}

					if (srcMesh->HasBones()) {
						geom->Vertices.BoneWeights.resize(srcMesh->mNumVertices);

						for (unsigned int b = 0; b < srcMesh->mNumBones; ++b) {
							const aiBone* bone = srcMesh->mBones[b];
							auto it = boneIndexMap.find(bone->mName.C_Str());
							if (it == boneIndexMap.end()) {
								continue;
							}

							const uint8_t boneIndex = it->second;
							for (unsigned int w = 0; w < bone->mNumWeights; ++w) {
								const aiVertexWeight& vw = bone->mWeights[w];
								if (vw.mVertexId < geom->Vertices.BoneWeights.size()) {
									AddBoneWeight(geom->Vertices.BoneWeights[vw.mVertexId], boneIndex, vw.mWeight);
								}
							}
						}

						NormalizeBoneWeights(geom->Vertices.BoneWeights);
					}

					meshNode->Geometry.push_back(std::move(geom));
				}

				node = std::move(meshNode);
			}
			else if (boneNames.contains(nodeName)) {
				node = std::make_shared<BoneContent>();
			}
			else {
				node = std::make_shared<NodeContent>();
			}

			node->Name = nodeName;
			node->Identity = identity;
			node->Transform = ToXnaMatrix(aiNodePtr->mTransformation);
			node->Parent = parent;

			node->Children.reserve(aiNodePtr->mNumChildren);
			for (unsigned int c = 0; c < aiNodePtr->mNumChildren; ++c) {
				node->Children.push_back(
					ConvertNode(aiNodePtr->mChildren[c], scene, materials, boneNames, boneIndexMap, identity, node.get())
				);
			}

			return node;
		}
	}	

	std::shared_ptr<NodeContent> ModelImporter::ImportT(std::filesystem::path const& filename, ContentImporterContext& context) {
		Assimp::Importer importer;

		// XNA utiliza UV com origem no topo-esquerdo (FlipUVs) e triângulos CCW.
		constexpr unsigned int flags =
			aiProcess_Triangulate |
			aiProcess_JoinIdenticalVertices |
			aiProcess_GenSmoothNormals |
			aiProcess_FlipUVs |
			aiProcess_ImproveCacheLocality |
			aiProcess_LimitBoneWeights;
		
		importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);

		const aiScene* scene = importer.ReadFile(filename.string(), flags);
		if (!scene || !scene->mRootNode || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE)) {
			throw std::runtime_error(std::string("Assimp failed to load model: ") + importer.GetErrorString());
		}

		const ContentIdentity identity(filename, "ModelImporter");
		const std::filesystem::path modelDir = filename.parent_path();
		const std::filesystem::path modelStem = filename.stem();

		const std::filesystem::path embeddedDir = context.IntermediateDirectory() / modelDir / "embedded_textures";

		std::unordered_map<const aiTexture*, std::filesystem::path> extractedCache;

		std::vector<std::shared_ptr<BasicMaterialContent>> materials;
		materials.reserve(scene->mNumMaterials);
		for (unsigned int i = 0; i < scene->mNumMaterials; ++i) {
			materials.push_back(
				ConvertMaterial(scene, scene->mMaterials[i], modelDir, modelStem, embeddedDir, identity, extractedCache)
			);
		}

		std::unordered_set<std::string> boneNames;
		CollectBoneNames(scene, boneNames);

		std::unordered_map<std::string, uint8_t> boneIndexMap;
		BuildBoneIndexMap(scene->mRootNode, boneNames, false, boneIndexMap);

		auto root = ConvertNode(scene->mRootNode, scene, materials, boneNames, boneIndexMap, identity, nullptr);

		if (scene->mNumAnimations > 0) {
			if (auto skeleton = MeshHelper::FindSkeleton(root)) {
				skeleton->Animations = ExtractAnimations(scene);
			}
		}

		return root;
	}
}