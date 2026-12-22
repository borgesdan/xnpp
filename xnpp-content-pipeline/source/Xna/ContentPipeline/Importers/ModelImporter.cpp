#include "Xna/ContentPipeline/Importers/ModelImporter.hpp"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <stdexcept>
#include <unordered_set>

namespace Xna::Pipeline {
	namespace {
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

		std::shared_ptr<BasicMaterialContent> ConvertMaterial(
			const aiMaterial* aiMat,
			const std::filesystem::path& modelDir,
			const ContentIdentity& identity) {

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
			if (aiMat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS && texPath.length > 0) {
				std::filesystem::path relTex(texPath.C_Str());
				std::filesystem::path resolved = relTex.is_absolute() ? relTex : (modelDir / relTex);
				mat->Texture(ExternalReference<TextureContent>(resolved.lexically_normal()));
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
					ConvertNode(aiNodePtr->mChildren[c], scene, materials, boneNames, identity, node.get())
				);
			}

			return node;
		}
	}

	std::shared_ptr<NodeContent> ModelImporter::ImportT(std::filesystem::path const& filename, ContentImporterContext& /*context*/) {
		Assimp::Importer importer;

		// XNA utiliza UV com origem no topo-esquerdo (FlipUVs) e triângulos CCW.
		constexpr unsigned int flags =
			aiProcess_Triangulate |
			aiProcess_JoinIdenticalVertices |
			aiProcess_GenSmoothNormals |
			aiProcess_FlipUVs |
			aiProcess_ImproveCacheLocality;

		const aiScene* scene = importer.ReadFile(filename.string(), flags);
		if (!scene || !scene->mRootNode || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE)) {
			throw std::runtime_error(std::string("Assimp failed to load model: ") + importer.GetErrorString());
		}

		const ContentIdentity identity(filename, "ModelImporter");
		const std::filesystem::path modelDir = filename.parent_path();

		std::vector<std::shared_ptr<BasicMaterialContent>> materials;
		materials.reserve(scene->mNumMaterials);
		for (unsigned int i = 0; i < scene->mNumMaterials; ++i) {
			materials.push_back(ConvertMaterial(scene->mMaterials[i], modelDir, identity));
		}

		std::unordered_set<std::string> boneNames;
		CollectBoneNames(scene, boneNames);

		return ConvertNode(scene->mRootNode, scene, materials, boneNames, identity, nullptr);
	}
}