#pragma once

#include <any>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <Xna/Framework/Framework.hpp>
#include <Xna/Framework/Graphics/Graphics.hpp>
#include "Xna/ContentPipeline/Graphics/MaterialContent.hpp"
#include "Xna/ContentPipeline/Graphics/NodeContent.hpp"

namespace Xna::Pipeline {
	struct VertexDeclarationContent {
		uint32_t VertexStride{ 0 };
		std::vector<VertexElement> VertexElements;
	};

	struct VertexBufferContent {
		VertexDeclarationContent VertexDeclaration;
		uint32_t VertexCount{ 0 };
		std::vector<uint8_t> VertexData;
	};

	struct IndexBufferContent {
		bool Is16Bit{ true };
		std::vector<uint8_t> IndexData;
	};

	struct ModelBoneContent {
		std::string Name;
		int32_t Index{ 0 };
		Matrix Transform{ Matrix::Identity() };
		ModelBoneContent* Parent{ nullptr };
		std::vector<ModelBoneContent*> Children;
		std::shared_ptr<NodeContent> SourceNode;
	};

	struct ModelMeshPartContent {
		int32_t VertexOffset{ 0 };
		int32_t NumVertices{ 0 };
		int32_t StartIndex{ 0 };
		int32_t PrimitiveCount{ 0 };
		std::shared_ptr<VertexBufferContent> VertexBuffer;
		std::shared_ptr<IndexBufferContent> IndexBuffer;
		std::shared_ptr<MaterialContent> Material;
		std::any Tag;
	};

	struct ModelMeshContent {
		std::string Name;
		ModelBoneContent* ParentBone{ nullptr };
		Xna::BoundingSphere BoundingSphere{};
		std::vector<ModelMeshPartContent> MeshParts;
		std::any Tag;
	};

	struct ModelContent {
		std::vector<std::shared_ptr<ModelBoneContent>> Bones;
		ModelBoneContent* Root{ nullptr };
		std::vector<ModelMeshContent> Meshes;
		std::any Tag;
	};
}